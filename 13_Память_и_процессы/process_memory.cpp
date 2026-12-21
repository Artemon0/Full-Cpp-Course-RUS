#include "process_memory.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <psapi.h>
#elif defined(__linux__)
#  include <fcntl.h>
#  include <sys/types.h>
#  include <unistd.h>
#elif defined(__APPLE__)
#  include <unistd.h>
#endif

namespace {

std::string baseName(std::string path) {
    const auto pos = path.find_last_of("\\/");
    if (pos != std::string::npos) {
        path = path.substr(pos + 1);
    }
    return path;
}

std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

#ifdef _WIN32
std::string formatWinError(unsigned long code) {
    char *buffer = nullptr;
    const unsigned long size = FormatMessageA(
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
#endif

}  // namespace

ProcessMemory::~ProcessMemory() {
    close();
}

std::uint32_t ProcessMemory::selfPid() {
#ifdef _WIN32
    return static_cast<std::uint32_t>(GetCurrentProcessId());
#elif defined(__linux__) || defined(__APPLE__)
    return static_cast<std::uint32_t>(getpid());
#else
    return 0;
#endif
}

std::string ProcessMemory::processName(std::uint32_t pid) {
#ifdef _WIN32
    HANDLE handle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
    if (!handle) {
        return {};
    }
    char buffer[4096];
    DWORD size = static_cast<DWORD>(sizeof(buffer));
    std::string result;
    if (QueryFullProcessImageNameA(handle, 0, buffer, &size)) {
        result = baseName(std::string(buffer, size));
    }
    CloseHandle(handle);
    return result;
#elif defined(__linux__)
    // Сначала пробуем получить полный путь к исполняемому файлу.
    const std::string exeLink = "/proc/" + std::to_string(pid) + "/exe";
    char buffer[4096];
    const ssize_t length = readlink(exeLink.c_str(), buffer, sizeof(buffer) - 1);
    if (length > 0) {
        buffer[length] = '\0';
        return baseName(std::string(buffer));
    }
    // Fallback: /proc/<pid>/comm (имя может быть обрезано до 15 символов).
    std::ifstream comm("/proc/" + std::to_string(pid) + "/comm");
    std::string name;
    if (std::getline(comm, name)) {
        return name;
    }
    return {};
#else
    (void)pid;
    return {};
#endif
}

bool ProcessMemory::isBlockedProcess(const std::string &name) {
    const std::string lower = toLower(baseName(name));

    // Известные многопользовательские игры и клиенты античитов.
    // Этот список — этический ограничитель учебного инструмента, а не защита:
    // он легко обходится переименованием файла. Не пытайтесь его обходить.
    static const char *const blocked[] = {
        "cs2.exe", "cs2", "csgo.exe", "csgo", "csgo_linux64", "csgo_linux",
        "dota2.exe", "dota2", "valorant.exe", "valorant-win64-shipping.exe",
        "valorant-win64-shipping", "fortniteclient-win64-shipping.exe",
        "fortniteclient-win64-shipping", "r5apex.exe", "r5apex", "overwatch.exe",
        "overwatch", "pubg.exe", "tslgame.exe", "tslgame", "rustclient.exe",
        "rustclient", "gta5.exe", "gta5_enhanced.exe", "fivem.exe", "bf2042.exe",
        "cod.exe", "mw2.exe", "destiny2.exe", "rocketleague.exe",
        "faceitclient.exe", "faceitclient"
    };

    for (const char *blockedName : blocked) {
        if (lower == blockedName) {
            return true;
        }
    }
    return false;
}

bool ProcessMemory::open(std::uint32_t pid, AccessMode mode, std::string *error) {
    close();
    pid_ = 0;
    writable_ = (mode == AccessMode::ReadWrite);

    if (pid == 0) {
        if (error) *error = "PID не может быть 0";
        return false;
    }

    const std::string name = processName(pid);
    if (isBlockedProcess(name)) {
        if (error) {
            *error = "Процесс '" + name +
                     "' входит в список многопользовательских игр. Работа с ним запрещена: "
                     "учебный материал предназначен только для одиночных игр и собственных процессов.";
        }
        return false;
    }

#ifdef _WIN32
    DWORD access = PROCESS_VM_READ | PROCESS_QUERY_INFORMATION;
    if (writable_) {
        access |= PROCESS_VM_WRITE | PROCESS_VM_OPERATION;
    }
    HANDLE handle = OpenProcess(access, FALSE, static_cast<DWORD>(pid));
    if (!handle) {
        if (error) {
            *error = "OpenProcess(" + std::to_string(pid) + ") не удалось: " +
                     formatWinError(GetLastError());
        }
        return false;
    }
    handle_ = handle;
    pid_ = pid;
    return true;

#elif defined(__linux__)
    const std::string path = "/proc/" + std::to_string(pid) + "/mem";
    const int flags = writable_ ? O_RDWR : O_RDONLY;
    const int fd = ::open(path.c_str(), flags);
    if (fd < 0) {
        if (error) {
            *error = "open(" + path + ") не удалось: " + std::strerror(errno) +
                     ". Подсказка: для чужого процесса может потребоваться "
                     "право ptrace (см. kernel.yama.ptrace_scope) или запуск от root; "
                     "учебная игра game_target разрешает ptrace сама.";
        }
        return false;
    }
    fd_ = fd;
    pid_ = pid;
    return true;

#else
    if (error) {
        *error = "Работа с памятью другого процесса не реализована на этой ОС "
                 "(поддерживаются Windows и Linux).";
    }
    return false;
#endif
}

void ProcessMemory::close() {
#ifdef _WIN32
    if (handle_) {
        CloseHandle(static_cast<HANDLE>(handle_));
        handle_ = nullptr;
    }
#elif defined(__linux__)
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
#endif
    pid_ = 0;
    writable_ = false;
}

bool ProcessMemory::isOpen() const {
#ifdef _WIN32
    return handle_ != nullptr;
#elif defined(__linux__)
    return fd_ >= 0;
#else
    return false;
#endif
}

bool ProcessMemory::read(std::uintptr_t address, void *buffer, std::size_t size,
                         std::string *error) const {
    if (!isOpen()) {
        if (error) *error = "Процесс не открыт";
        return false;
    }
    if (size == 0) {
        return true;
    }

#ifdef _WIN32
    SIZE_T bytesRead = 0;
    const BOOL ok = ReadProcessMemory(static_cast<HANDLE>(handle_),
                                      reinterpret_cast<LPCVOID>(address), buffer, size, &bytesRead);
    if (!ok || bytesRead != size) {
        if (error) {
            *error = "ReadProcessMemory(0x" + [&] {
                std::ostringstream ss;
                ss << std::hex << address;
                return ss.str();
            }() + ") не удалось: " + formatWinError(GetLastError());
        }
        return false;
    }
    return true;

#elif defined(__linux__)
    auto *out = static_cast<unsigned char *>(buffer);
    std::size_t done = 0;
    while (done < size) {
        const ssize_t n = pread(fd_, out + done, size - done,
                                static_cast<off_t>(address + done));
        if (n < 0) {
            if (errno == EINTR) continue;
            if (error) *error = std::string("pread: ") + std::strerror(errno);
            return false;
        }
        if (n == 0) {
            if (error) *error = "pread: неожиданный конец памяти";
            return false;
        }
        done += static_cast<std::size_t>(n);
    }
    return true;

#else
    (void)address;
    (void)buffer;
    (void)size;
    if (error) *error = "Не поддерживается на этой ОС";
    return false;
#endif
}

bool ProcessMemory::write(std::uintptr_t address, const void *buffer, std::size_t size,
                          std::string *error) const {
    if (!isOpen()) {
        if (error) *error = "Процесс не открыт";
        return false;
    }
    if (!writable_) {
        if (error) *error = "Процесс открыт только для чтения (AccessMode::ReadOnly)";
        return false;
    }
    if (size == 0) {
        return true;
    }

#ifdef _WIN32
    SIZE_T bytesWritten = 0;
    const BOOL ok = WriteProcessMemory(static_cast<HANDLE>(handle_),
                                       reinterpret_cast<LPVOID>(address), buffer, size,
                                       &bytesWritten);
    if (!ok || bytesWritten != size) {
        if (error) *error = "WriteProcessMemory не удалось: " + formatWinError(GetLastError());
        return false;
    }
    return true;

#elif defined(__linux__)
    const auto *in = static_cast<const unsigned char *>(buffer);
    std::size_t done = 0;
    while (done < size) {
        const ssize_t n = pwrite(fd_, in + done, size - done,
                                 static_cast<off_t>(address + done));
        if (n < 0) {
            if (errno == EINTR) continue;
            if (error) *error = std::string("pwrite: ") + std::strerror(errno);
            return false;
        }
        if (n == 0) {
            if (error) *error = "pwrite: записано 0 байт";
            return false;
        }
        done += static_cast<std::size_t>(n);
    }
    return true;

#else
    (void)address;
    (void)buffer;
    (void)size;
    if (error) *error = "Не поддерживается на этой ОС";
    return false;
#endif
}

std::vector<MemoryRegion> ProcessMemory::regions(std::string *error) const {
    std::vector<MemoryRegion> result;
    if (!isOpen()) {
        if (error) *error = "Процесс не открыт";
        return result;
    }

#ifdef _WIN32
    std::uintptr_t address = 0;
    while (true) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQueryEx(static_cast<HANDLE>(handle_), reinterpret_cast<LPCVOID>(address),
                           &mbi, sizeof(mbi)) == 0) {
            break;
        }
        const auto base = reinterpret_cast<std::uintptr_t>(mbi.BaseAddress);
        const auto size = static_cast<std::uintptr_t>(mbi.RegionSize);
        if (size == 0) {
            break;
        }

        if (mbi.State == MEM_COMMIT && (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) == 0) {
            const DWORD protect = mbi.Protect;
            MemoryRegion region;
            region.start = base;
            region.end = base + size;
            region.readable = (protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
                                          PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE |
                                          PAGE_EXECUTE_WRITECOPY)) != 0;
            region.writable = (protect & (PAGE_READWRITE | PAGE_WRITECOPY |
                                          PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
            region.executable = (protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ |
                                            PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;

            if (mbi.Type == MEM_IMAGE || mbi.Type == MEM_MAPPED) {
                char nameBuffer[MAX_PATH];
                const DWORD length = GetMappedFileNameA(
                    static_cast<HANDLE>(handle_), reinterpret_cast<LPVOID>(base),
                    nameBuffer, static_cast<DWORD>(sizeof(nameBuffer)));
                if (length > 0) {
                    region.name.assign(nameBuffer, length);
                }
            }
            if (region.readable || region.writable || region.executable) {
                result.push_back(std::move(region));
            }
        }

        const std::uintptr_t next = base + size;
        if (next <= address) {
            break;
        }
        address = next;
    }
    return result;

#elif defined(__linux__)
    std::ifstream maps("/proc/" + std::to_string(pid_) + "/maps");
    if (!maps) {
        if (error) *error = "Не удалось открыть /proc/" + std::to_string(pid_) + "/maps";
        return result;
    }

    std::string line;
    while (std::getline(maps, line)) {
        std::istringstream ss(line);
        std::string range;
        std::string perms;
        std::string offset;
        std::string device;
        std::string inode;
        if (!(ss >> range >> perms >> offset >> device >> inode)) {
            continue;
        }
        const auto dash = range.find('-');
        if (dash == std::string::npos || perms.size() < 3) {
            continue;
        }

        MemoryRegion region;
        try {
            region.start = static_cast<std::uintptr_t>(std::stoull(range.substr(0, dash), nullptr, 16));
            region.end = static_cast<std::uintptr_t>(std::stoull(range.substr(dash + 1), nullptr, 16));
        } catch (...) {
            continue;
        }
        region.readable = perms[0] == 'r';
        region.writable = perms[1] == 'w';
        region.executable = perms[2] == 'x';

        std::string name;
        std::getline(ss, name);
        const auto firstNonSpace = name.find_first_not_of(" \t");
        if (firstNonSpace != std::string::npos) {
            region.name = name.substr(firstNonSpace);
        }
        // Псевдо-регионы ядра, которые нельзя читать через /proc/pid/mem.
        if (region.name == "[vvar]" || region.name == "[vsyscall]") {
            continue;
        }
        if (region.readable || region.writable || region.executable) {
            result.push_back(std::move(region));
        }
    }
    return result;

#else
    if (error) *error = "Не поддерживается на этой ОС";
    return result;
#endif
}
