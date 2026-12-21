#include "manual_map.h"

#ifdef _WIN32

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace injection {

namespace {

std::string formatWinError(DWORD code) {
    char *buffer = nullptr;
    const DWORD size = FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<char *>(&buffer), 0, nullptr);
    std::string message;
    if (size && buffer) {
        message.assign(buffer, size);
        while (!message.empty() &&
               (message.back() == '\n' || message.back() == '\r' || message.back() == ' ')) {
            message.pop_back();
        }
    } else {
        message = "код ошибки " + std::to_string(code);
    }
    if (buffer) {
        LocalFree(buffer);
    }
    return message;
}

bool fail(std::string *error, const std::string &message) {
    if (error) *error = message;
    return false;
}

DWORD protectionForSection(DWORD characteristics) {
    const bool execute = (characteristics & IMAGE_SCN_MEM_EXECUTE) != 0;
    const bool read = (characteristics & IMAGE_SCN_MEM_READ) != 0;
    const bool write = (characteristics & IMAGE_SCN_MEM_WRITE) != 0;
    if (execute) {
        if (write) return PAGE_EXECUTE_READWRITE;
        if (read) return PAGE_EXECUTE_READ;
        return PAGE_EXECUTE;
    }
    if (write) return PAGE_READWRITE;
    if (read) return PAGE_READONLY;
    return PAGE_NOACCESS;
}

bool readFileBytes(const std::filesystem::path &path, std::vector<std::uint8_t> &out,
                   std::string *error) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        return fail(error, "не удалось открыть DLL: " + path.string());
    }
    const std::streamsize size = file.tellg();
    if (size <= 0) {
        return fail(error, "пустой DLL-файл: " + path.string());
    }
    out.resize(static_cast<std::size_t>(size));
    file.seekg(0, std::ios::beg);
    if (!file.read(reinterpret_cast<char *>(out.data()), size)) {
        return fail(error, "не удалось прочитать DLL: " + path.string());
    }
    return true;
}

bool applyRelocations(std::vector<std::uint8_t> &image, std::uintptr_t remoteBase,
                      std::uintptr_t preferredBase, std::string *error) {
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(image.data());
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(
        image.data() + static_cast<std::size_t>(dos->e_lfanew));
    const auto &dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    if (dir.VirtualAddress == 0 || dir.Size == 0) {
        return true;
    }

    const std::intptr_t delta = static_cast<std::intptr_t>(remoteBase) -
                                static_cast<std::intptr_t>(preferredBase);
    if (delta == 0) {
        return true;
    }

    std::size_t offset = 0;
    while (offset + sizeof(IMAGE_BASE_RELOCATION) <= dir.Size) {
        const auto *block = reinterpret_cast<const IMAGE_BASE_RELOCATION *>(
            image.data() + dir.VirtualAddress + offset);
        if (block->SizeOfBlock == 0) {
            break;
        }
        if (offset + block->SizeOfBlock > dir.Size) {
            return fail(error, "повреждённая таблица релокаций");
        }
        const std::size_t entryCount =
            (block->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(std::uint16_t);
        const auto *entries = reinterpret_cast<const std::uint16_t *>(block + 1);
        for (std::size_t i = 0; i < entryCount; ++i) {
            const std::uint16_t entry = entries[i];
            const std::uint16_t type = entry >> 12;
            const std::uint16_t rvaOffset = entry & 0x0FFF;
            const std::size_t target =
                static_cast<std::size_t>(block->VirtualAddress) + rvaOffset;
            if (type == IMAGE_REL_BASED_ABSOLUTE) {
                continue;
            }
            if (type == IMAGE_REL_BASED_DIR64) {
                if (target + sizeof(std::uint64_t) > image.size()) {
                    return fail(error, "релокация DIR64 за пределами образа");
                }
                std::uint64_t value = 0;
                std::memcpy(&value, image.data() + target, sizeof(value));
                value += static_cast<std::uint64_t>(delta);
                std::memcpy(image.data() + target, &value, sizeof(value));
            } else if (type == IMAGE_REL_BASED_HIGHLOW) {
                if (target + sizeof(std::uint32_t) > image.size()) {
                    return fail(error, "релокация HIGHLOW за пределами образа");
                }
                std::uint32_t value = 0;
                std::memcpy(&value, image.data() + target, sizeof(value));
                value += static_cast<std::uint32_t>(delta);
                std::memcpy(image.data() + target, &value, sizeof(value));
            } else {
                return fail(error, "неподдерживаемый тип релокации: " + std::to_string(type));
            }
        }
        offset += block->SizeOfBlock;
    }
    return true;
}

bool resolveImports(std::vector<std::uint8_t> &image, std::string *error) {
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(image.data());
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(
        image.data() + static_cast<std::size_t>(dos->e_lfanew));
    const auto &dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (dir.VirtualAddress == 0 || dir.Size == 0) {
        return true;
    }

    auto *descriptor = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR *>(
        image.data() + dir.VirtualAddress);
    while (descriptor->Name != 0) {
        const char *dllName = reinterpret_cast<const char *>(image.data() + descriptor->Name);
        HMODULE module = LoadLibraryA(dllName);
        if (!module) {
            return fail(error, std::string("LoadLibraryA(") + dllName + "): " +
                                   formatWinError(GetLastError()));
        }

        const std::uint32_t originalRva =
            descriptor->OriginalFirstThunk ? descriptor->OriginalFirstThunk
                                           : descriptor->FirstThunk;
        auto *original = reinterpret_cast<IMAGE_THUNK_DATA64 *>(image.data() + originalRva);
        auto *iat = reinterpret_cast<IMAGE_THUNK_DATA64 *>(image.data() +
                                                           descriptor->FirstThunk);
        while (original->u1.AddressOfData != 0) {
            FARPROC proc = nullptr;
            if (IMAGE_SNAP_BY_ORDINAL64(original->u1.Ordinal)) {
                const WORD ordinal = IMAGE_ORDINAL64(original->u1.Ordinal);
                proc = GetProcAddress(module, MAKEINTRESOURCEA(ordinal));
            } else {
                const auto *importByName = reinterpret_cast<const IMAGE_IMPORT_BY_NAME *>(
                    image.data() + original->u1.AddressOfData);
                proc = GetProcAddress(module,
                                      reinterpret_cast<const char *>(importByName->Name));
            }
            if (!proc) {
                return fail(error, std::string("не найден импорт из ") + dllName);
            }
            iat->u1.Function = reinterpret_cast<ULONGLONG>(proc);
            ++original;
            ++iat;
        }
        ++descriptor;
    }
    return true;
}

// Код-заглушка для вызова точки входа DLL с полноценными аргументами
// (HINSTANCE, DLL_PROCESS_ATTACH, nullptr): CreateRemoteThread передаёт
// только один параметр в RCX, а DllMainCRTStartup ждёт три.
std::vector<std::uint8_t> buildEntryStub(std::uintptr_t entryPoint,
                                         std::uintptr_t moduleBase) {
    std::vector<std::uint8_t> code;
    auto emitMovRegImm64 = [&code](std::uint8_t rex, std::uint8_t modrm, std::uint64_t value) {
        code.push_back(rex);
        code.push_back(modrm);
        for (int i = 0; i < 8; ++i) {
            code.push_back(static_cast<std::uint8_t>((value >> (8 * i)) & 0xFF));
        }
    };

    emitMovRegImm64(0x48, 0xB9, moduleBase);   // mov rcx, moduleBase
    // mov edx, 1 (DLL_PROCESS_ATTACH)   BA 01 00 00 00
    code.insert(code.end(), {0xBA, 0x01, 0x00, 0x00, 0x00});
    // xor r8d, r8d                     45 31 C0
    code.insert(code.end(), {0x45, 0x31, 0xC0});
    // sub rsp, 0x28                    48 83 EC 28
    code.insert(code.end(), {0x48, 0x83, 0xEC, 0x28});
    emitMovRegImm64(0x48, 0xB8, entryPoint);   // mov rax, entryPoint
    // call rax                          FF D0
    code.insert(code.end(), {0xFF, 0xD0});
    // add rsp, 0x28                    48 83 C4 28
    code.insert(code.end(), {0x48, 0x83, 0xC4, 0x28});
    // ret                              C3
    code.push_back(0xC3);
    return code;
}

}  // namespace

bool manualMapDll(HANDLE process, const std::filesystem::path &dllPath,
                  ManualMapResult *result, std::string *error) {
    std::vector<std::uint8_t> file;
    if (!readFileBytes(dllPath, file, error)) {
        return false;
    }
    if (file.size() < sizeof(IMAGE_DOS_HEADER)) {
        return fail(error, "файл слишком мал для PE");
    }

    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(file.data());
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        return fail(error, "нет сигнатуры MZ");
    }
    if (dos->e_lfanew <= 0 ||
        static_cast<std::size_t>(dos->e_lfanew) + sizeof(IMAGE_NT_HEADERS64) > file.size()) {
        return fail(error, "некорректный e_lfanew");
    }
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(file.data() + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) {
        return fail(error, "нет сигнатуры PE");
    }
    if (nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        return fail(error, "manual map в этом примере поддерживает только x64 PE");
    }
    if (nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64) {
        return fail(error, "DLL собрана не под x64");
    }

    const std::size_t imageSize = nt->OptionalHeader.SizeOfImage;
    const std::size_t headersSize =
        std::min<std::size_t>(nt->OptionalHeader.SizeOfHeaders, file.size());
    if (imageSize == 0 || headersSize == 0) {
        return fail(error, "нулевой SizeOfImage/SizeOfHeaders");
    }

    // Локальная копия образа: заголовки + секции по их VirtualAddress.
    std::vector<std::uint8_t> image(imageSize, 0);
    std::memcpy(image.data(), file.data(), headersSize);

    const auto *section = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
        if (section->SizeOfRawData == 0 || section->PointerToRawData == 0) {
            continue;
        }
        if (section->PointerToRawData >= file.size()) {
            continue;
        }
        const std::size_t available = file.size() - section->PointerToRawData;
        const std::size_t copySize =
            std::min<std::size_t>(section->SizeOfRawData, available);
        if (section->VirtualAddress >= imageSize) {
            continue;
        }
        const std::size_t maxCopy = imageSize - section->VirtualAddress;
        std::memcpy(image.data() + section->VirtualAddress,
                    file.data() + section->PointerToRawData, std::min(copySize, maxCopy));
    }

    // 1. Резервируем память в цели (по возможности по предпочтительной базе).
    const std::uintptr_t preferredBase =
        static_cast<std::uintptr_t>(nt->OptionalHeader.ImageBase);
    void *remoteBase = nullptr;
    if (preferredBase != 0) {
        remoteBase = VirtualAllocEx(process, reinterpret_cast<LPVOID>(preferredBase), imageSize,
                                    MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    }
    if (!remoteBase) {
        remoteBase = VirtualAllocEx(process, nullptr, imageSize, MEM_COMMIT | MEM_RESERVE,
                                    PAGE_READWRITE);
    }
    if (!remoteBase) {
        return fail(error, "VirtualAllocEx: " + formatWinError(GetLastError()));
    }
    const std::uintptr_t remoteAddress = reinterpret_cast<std::uintptr_t>(remoteBase);

    const auto cleanup = [&]() {
        if (remoteBase) {
            VirtualFreeEx(process, remoteBase, 0, MEM_RELEASE);
            remoteBase = nullptr;
        }
    };

    // 2. Релокации и импорты в локальной копии.
    if (!applyRelocations(image, remoteAddress, preferredBase, error)) {
        cleanup();
        return false;
    }
    if (!resolveImports(image, error)) {
        cleanup();
        return false;
    }

    // 3. Записываем готовый образ в цель.
    SIZE_T written = 0;
    if (!WriteProcessMemory(process, remoteBase, image.data(), image.size(), &written) ||
        written != image.size()) {
        const DWORD code = GetLastError();
        cleanup();
        return fail(error, "WriteProcessMemory: " + formatWinError(code));
    }

    // 4. Выставляем права секций (и READONLY для заголовков).
    DWORD oldProtect = 0;
    VirtualProtectEx(process, remoteBase, headersSize, PAGE_READONLY, &oldProtect);
    section = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
        const std::size_t size = std::max<std::size_t>(section->Misc.VirtualSize,
                                                       section->SizeOfRawData);
        if (size == 0 || section->VirtualAddress >= imageSize) {
            continue;
        }
        const std::size_t protectSize = std::min(size, imageSize - section->VirtualAddress);
        VirtualProtectEx(process,
                         reinterpret_cast<LPVOID>(remoteAddress + section->VirtualAddress),
                         protectSize, protectionForSection(section->Characteristics),
                         &oldProtect);
    }

    // 5. Вызываем точку входа через небольшой shellcode-стаб.
    const std::uintptr_t entryPoint =
        remoteAddress + nt->OptionalHeader.AddressOfEntryPoint;
    const std::vector<std::uint8_t> stub = buildEntryStub(entryPoint, remoteAddress);
    void *remoteStub = VirtualAllocEx(process, nullptr, stub.size(),
                                      MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!remoteStub) {
        const DWORD code = GetLastError();
        cleanup();
        return fail(error, "VirtualAllocEx(stub): " + formatWinError(code));
    }
    if (!WriteProcessMemory(process, remoteStub, stub.data(), stub.size(), &written) ||
        written != stub.size()) {
        const DWORD code = GetLastError();
        VirtualFreeEx(process, remoteStub, 0, MEM_RELEASE);
        cleanup();
        return fail(error, "WriteProcessMemory(stub): " + formatWinError(code));
    }

    HANDLE thread = CreateRemoteThread(
        process, nullptr, 0,
        reinterpret_cast<LPTHREAD_START_ROUTINE>(remoteStub), nullptr, 0, nullptr);
    if (!thread) {
        const DWORD code = GetLastError();
        VirtualFreeEx(process, remoteStub, 0, MEM_RELEASE);
        cleanup();
        return fail(error, "CreateRemoteThread(entry): " + formatWinError(code));
    }

    const DWORD wait = WaitForSingleObject(thread, 5000);
    DWORD exitCode = 0;
    if (wait == WAIT_OBJECT_0) {
        GetExitCodeThread(thread, &exitCode);
    }
    CloseHandle(thread);
    VirtualFreeEx(process, remoteStub, 0, MEM_RELEASE);

    if (wait != WAIT_OBJECT_0) {
        cleanup();
        return fail(error, "точка входа DLL не завершилась за 5 секунд");
    }
    if (exitCode == 0) {
        cleanup();
        return fail(error, "точка входа DLL вернула FALSE (DllMain не принял DLL_PROCESS_ATTACH)");
    }

    if (result) {
        result->remoteBase = remoteBase;
        result->entryExitCode = exitCode;
    }
    if (error) error->clear();
    return true;
}

}  // namespace injection

#endif  // _WIN32
