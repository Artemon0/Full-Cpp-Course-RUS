/*
 * ============================================================================
 * Раздел 14: инжектор учебной лаборатории (несколько способов внедрения)
 * ============================================================================
 * По умолчанию инжектор запускает подконтрольную цель lab_target рядом с
 * собой и внедряет lab_plugin — это воспроизводимо и безопасно.
 * Дополнительно можно указать --pid / --process и --dll, чтобы применить
 * выбранный способ к уже запущенному процессу (например, к своему
 * тестовому приложению).
 *
 * Способы (--method):
 *   loadlibrary       CreateRemoteThread(LoadLibraryW)      — классика
 *   ntcreatethreadex  NtCreateThreadEx(LoadLibraryW)        — нативный вызов
 *   apc               QueueUserAPC(LoadLibraryW)            — APC в alertable-поток
 *   earlybird         CreateProcess(SUSPENDED)+APC+Resume   — инъекция до старта
 *   threadhijack      SuspendThread+SetThreadContext+RIP    — перехват потока
 *   manualmap         ручное отображение PE в память цели   — без LoadLibrary
 *   ld_preload        POSIX: LD_PRELOAD/DYLD_INSERT_LIBRARIES
 *
 * Запуск (Windows):
 *   lab_injector
 *   lab_injector --method manualmap
 *   lab_injector --method threadhijack --seconds 8
 *   lab_injector --method loadlibrary --pid 1234 --dll C:\path\my.dll
 * ============================================================================
 */

#include "injection_methods.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <tlhelp32.h>
#  include "manual_map.h"
#else
#  include <signal.h>
#  include <stdlib.h>
#  include <sys/wait.h>
#  include <unistd.h>
#  ifdef __APPLE__
#    include <mach-o/dyld.h>
#  endif
#endif

#ifndef LAB_TARGET_FILENAME
#  ifdef _WIN32
#    define LAB_TARGET_FILENAME "lab_target.exe"
#  else
#    define LAB_TARGET_FILENAME "lab_target"
#  endif
#endif

#ifndef LAB_PLUGIN_FILENAME
#  ifdef _WIN32
#    define LAB_PLUGIN_FILENAME "lab_plugin.dll"
#  elif defined(__APPLE__)
#    define LAB_PLUGIN_FILENAME "liblab_plugin.dylib"
#  else
#    define LAB_PLUGIN_FILENAME "liblab_plugin.so"
#  endif
#endif

namespace fs = std::filesystem;

namespace {

struct Options {
    injection::Method method = injection::Method::LoadLibraryRemote;
    bool methodSpecified = false;
    std::uint32_t pid = 0;
    std::wstring processName;
    fs::path dllPath;
    int seconds = 8;
    bool listMethods = false;
    bool showHelp = false;
};

void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

unsigned long selfPid() {
#ifdef _WIN32
    return static_cast<unsigned long>(GetCurrentProcessId());
#else
    return static_cast<unsigned long>(getpid());
#endif
}

fs::path executableDir(const char *argv0) {
#ifdef _WIN32
    char buffer[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    if (length > 0) {
        return fs::path(std::string(buffer, length)).parent_path();
    }
#elif defined(__linux__)
    {
        std::error_code ec;
        const fs::path exe = fs::canonical("/proc/self/exe", ec);
        if (!ec) {
            return exe.parent_path();
        }
    }
#elif defined(__APPLE__)
    {
        char buffer[4096];
        uint32_t size = sizeof(buffer);
        if (_NSGetExecutablePath(buffer, &size) == 0) {
            std::error_code ec;
            const fs::path exe = fs::canonical(buffer, ec);
            if (!ec) {
                return exe.parent_path();
            }
        }
    }
#endif
    std::error_code fallbackError;
    return fs::absolute(argv0, fallbackError).parent_path();
}

void sleepMs(int milliseconds) {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

bool waitForMarker(const fs::path &markerPath, std::string &content, int timeoutMs) {
    for (int waited = 0; waited <= timeoutMs; waited += 50) {
        std::error_code ec;
        if (fs::exists(markerPath, ec)) {
            std::ifstream file(markerPath);
            std::ostringstream ss;
            ss << file.rdbuf();
            content = ss.str();
            while (!content.empty() && (content.back() == '\n' || content.back() == '\r')) {
                content.pop_back();
            }
            return true;
        }
        sleepMs(50);
    }
    return false;
}

void toLowerInPlace(std::string &text) {
    for (char &c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
}

void printUsage(const char *argv0) {
    std::cout
        << "Использование: " << argv0 << " [опции]\n\n"
        << "  --method <name>   способ внедрения (см. --list-methods)\n"
        << "  --pid <pid>       внедрить в уже запущенный процесс\n"
        << "  --process <exe>   найти процесс по имени (например, game.exe)\n"
        << "  --dll <path>      какую DLL внедрять (по умолчанию lab_plugin рядом)\n"
        << "  --seconds <n>     сколько секунд живёт lab_target (по умолчанию 8)\n"
        << "  --list-methods    показать все способы\n"
        << "  --help            эта справка\n\n"
        << "Без --pid/--process инжектор сам запускает подконтрольный lab_target.\n";
}

void printMethods() {
    std::cout << "Доступные способы (--method):\n";
    const injection::Method methods[] = {
        injection::Method::LoadLibraryRemote,
        injection::Method::NtCreateThreadEx,
        injection::Method::QueueUserApc,
        injection::Method::EarlyBird,
        injection::Method::ThreadHijack,
        injection::Method::ManualMap,
        injection::Method::LdPreload,
    };
    for (injection::Method method : methods) {
        std::cout << "  " << injection::methodName(method) << " — "
                  << injection::methodDescription(method) << "\n";
    }
}

bool parseOptions(int argc, char *argv[], Options &options, std::string &error) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto needValue = [&](const char *name) -> const char * {
            if (i + 1 >= argc) {
                error = std::string("для ") + name + " нужно значение";
                return nullptr;
            }
            return argv[++i];
        };

        if (arg == "--help" || arg == "-h") {
            options.showHelp = true;
        } else if (arg == "--list-methods") {
            options.listMethods = true;
        } else if (arg == "--method") {
            const char *value = needValue("--method");
            if (!value) return false;
            std::string name = value;
            toLowerInPlace(name);
            if (!injection::parseMethod(name, options.method)) {
                error = "неизвестный метод: " + name +
                        " (см. --list-methods)";
                return false;
            }
            options.methodSpecified = true;
        } else if (arg == "--pid") {
            const char *value = needValue("--pid");
            if (!value) return false;
            try {
                options.pid = static_cast<std::uint32_t>(std::stoul(value));
            } catch (...) {
                error = "некорректный --pid";
                return false;
            }
        } else if (arg == "--process") {
            const char *value = needValue("--process");
            if (!value) return false;
            std::string name = value;
            options.processName.assign(name.begin(), name.end());
        } else if (arg == "--dll") {
            const char *value = needValue("--dll");
            if (!value) return false;
            options.dllPath = fs::path(value);
        } else if (arg == "--seconds") {
            const char *value = needValue("--seconds");
            if (!value) return false;
            options.seconds = std::atoi(value);
            if (options.seconds < 1) options.seconds = 1;
        } else {
            error = "неизвестный аргумент: " + arg;
            return false;
        }
    }
    if (options.pid != 0 && !options.processName.empty()) {
        error = "укажите что-то одно: --pid или --process";
        return false;
    }
    return true;
}

#ifdef _WIN32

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
    if (buffer) LocalFree(buffer);
    return message;
}

bool fail(std::string *error, const std::string &message) {
    if (error) *error = message;
    return false;
}

std::wstring toWide(const fs::path &path) {
    return fs::absolute(path).wstring();
}

std::uint32_t findProcessIdByName(const std::wstring &exeName) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    std::uint32_t found = 0;
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, exeName.c_str()) == 0) {
                found = static_cast<std::uint32_t>(entry.th32ProcessID);
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return found;
}

std::vector<DWORD> enumerateThreads(DWORD pid);

std::wstring threadDescription(HANDLE thread) {
    using GetThreadDescriptionFn = HRESULT(WINAPI *)(HANDLE, PWSTR *);
    static auto getThreadDescription = [] {
        HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
        return kernel32 ? reinterpret_cast<GetThreadDescriptionFn>(reinterpret_cast<void *>(
                              GetProcAddress(kernel32, "GetThreadDescription")))
                        : nullptr;
    }();
    std::wstring result;
    if (!getThreadDescription) {
        return result;
    }
    PWSTR description = nullptr;
    if (SUCCEEDED(getThreadDescription(thread, &description)) && description) {
        result = description;
        LocalFree(description);
    }
    return result;
}

// Ищет поток с заданным именем (lab_target называет свои alertable-потоки
// "lab_alertable_worker"). Возвращает 0, если не найден.
DWORD findNamedThread(DWORD pid, const wchar_t *wanted) {
    for (DWORD tid : enumerateThreads(pid)) {
        HANDLE thread = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, tid);
        if (!thread) {
            continue;
        }
        const std::wstring description = threadDescription(thread);
        CloseHandle(thread);
        if (description == wanted) {
            return tid;
        }
    }
    return 0;
}

std::vector<DWORD> enumerateThreads(DWORD pid) {
    std::vector<DWORD> threads;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return threads;
    }
    THREADENTRY32 entry{};
    entry.dwSize = sizeof(entry);
    if (Thread32First(snapshot, &entry)) {
        do {
            if (entry.th32OwnerProcessID == pid) {
                threads.push_back(entry.th32ThreadID);
            }
        } while (Thread32Next(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return threads;
}

bool isModuleLoaded(DWORD pid, const std::wstring &moduleName) {
    HANDLE snapshot = CreateToolhelp32Snapshot(
        TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return false;
    }
    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    bool found = false;
    if (Module32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szModule, moduleName.c_str()) == 0) {
                found = true;
                break;
            }
        } while (Module32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return found;
}

bool waitForModule(DWORD pid, const std::wstring &moduleName, int timeoutMs) {
    for (int waited = 0; waited <= timeoutMs; waited += 50) {
        if (isModuleLoaded(pid, moduleName)) {
            return true;
        }
        sleepMs(50);
    }
    return false;
}

void *allocRemote(HANDLE process, SIZE_T size, DWORD protection = PAGE_READWRITE) {
    return VirtualAllocEx(process, nullptr, size, MEM_COMMIT | MEM_RESERVE, protection);
}

bool writeRemoteWString(HANDLE process, const std::wstring &text, void **remoteOut,
                        std::string *error) {
    const SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
    void *remote = allocRemote(process, bytes, PAGE_READWRITE);
    if (!remote) {
        return fail(error, "VirtualAllocEx: " + formatWinError(GetLastError()));
    }
    SIZE_T written = 0;
    if (!WriteProcessMemory(process, remote, text.c_str(), bytes, &written) ||
        written != bytes) {
        const DWORD code = GetLastError();
        VirtualFreeEx(process, remote, 0, MEM_RELEASE);
        return fail(error, "WriteProcessMemory: " + formatWinError(code));
    }
    *remoteOut = remote;
    return true;
}

LPTHREAD_START_ROUTINE getLoadLibraryW() {
    HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
    if (!kernel32) {
        return nullptr;
    }
    return reinterpret_cast<LPTHREAD_START_ROUTINE>(
        reinterpret_cast<void *>(GetProcAddress(kernel32, "LoadLibraryW")));
}

bool waitThreadExit(HANDLE thread, DWORD timeoutMs, DWORD &exitCode, std::string *error) {
    const DWORD wait = WaitForSingleObject(thread, timeoutMs);
    if (wait != WAIT_OBJECT_0) {
        return fail(error, "поток не завершился за отведённое время");
    }
    exitCode = 0;
    if (!GetExitCodeThread(thread, &exitCode)) {
        return fail(error, "GetExitCodeThread: " + formatWinError(GetLastError()));
    }
    return true;
}

// ---------------------------------------------------------------------------
// 1. CreateRemoteThread + LoadLibraryW
// ---------------------------------------------------------------------------
bool injectLoadLibrary(HANDLE process, const std::wstring &wideDll, std::string *error) {
    LPTHREAD_START_ROUTINE loadLibrary = getLoadLibraryW();
    if (!loadLibrary) {
        return fail(error, "не найден LoadLibraryW");
    }
    void *remotePath = nullptr;
    if (!writeRemoteWString(process, wideDll, &remotePath, error)) {
        return false;
    }
    HANDLE thread = CreateRemoteThread(process, nullptr, 0, loadLibrary, remotePath, 0, nullptr);
    if (!thread) {
        const DWORD code = GetLastError();
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        return fail(error, "CreateRemoteThread: " + formatWinError(code));
    }
    DWORD exitCode = 0;
    const bool ok = waitThreadExit(thread, 5000, exitCode, error);
    CloseHandle(thread);
    VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
    if (!ok) {
        return false;
    }
    if (exitCode == 0) {
        return fail(error, "LoadLibraryW вернул 0 (DLL не загрузилась)");
    }
    return true;
}

// ---------------------------------------------------------------------------
// 2. NtCreateThreadEx + LoadLibraryW
// ---------------------------------------------------------------------------
bool injectNtCreateThreadEx(HANDLE process, const std::wstring &wideDll, std::string *error) {
    LPTHREAD_START_ROUTINE loadLibrary = getLoadLibraryW();
    if (!loadLibrary) {
        return fail(error, "не найден LoadLibraryW");
    }
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) {
        return fail(error, "не найдена ntdll.dll");
    }
    using NtCreateThreadExFn = LONG(NTAPI *)(PHANDLE, ACCESS_MASK, PVOID, HANDLE, PVOID, PVOID,
                                             ULONG, SIZE_T, SIZE_T, SIZE_T, PVOID);
    auto ntCreateThreadEx = reinterpret_cast<NtCreateThreadExFn>(
        reinterpret_cast<void *>(GetProcAddress(ntdll, "NtCreateThreadEx")));
    if (!ntCreateThreadEx) {
        return fail(error, "не найден NtCreateThreadEx");
    }

    void *remotePath = nullptr;
    if (!writeRemoteWString(process, wideDll, &remotePath, error)) {
        return false;
    }

    HANDLE thread = nullptr;
    const LONG status = ntCreateThreadEx(
        &thread, THREAD_ALL_ACCESS, nullptr, process,
        reinterpret_cast<PVOID>(loadLibrary), remotePath, 0, 0, 0, 0, nullptr);
    if (status < 0 || !thread) {
        const DWORD code = GetLastError();
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        std::ostringstream ss;
        ss << "NtCreateThreadEx: статус 0x" << std::hex << static_cast<unsigned long>(status)
           << " (" << formatWinError(code) << ")";
        return fail(error, ss.str());
    }

    DWORD exitCode = 0;
    const bool ok = waitThreadExit(thread, 5000, exitCode, error);
    CloseHandle(thread);
    VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
    if (!ok) {
        return false;
    }
    if (exitCode == 0) {
        return fail(error, "LoadLibraryW вернул 0");
    }
    return true;
}

// Возвращает true, если DLL реально появилась в процессе (по списку модулей).
// Для manual map модуль не регистрируется, поэтому там проверяется marker/код входа.
bool verifyLoaded(HANDLE process, DWORD pid, const fs::path &dllPath,
                  const fs::path &markerPath, bool verifyMarker, std::string *markerContent,
                  std::string *error) {
    const std::wstring moduleName = dllPath.filename().wstring();
    if (verifyMarker) {
        if (!waitForMarker(markerPath, *markerContent, 3000)) {
            return fail(error, "DLL не отметилась marker-файлом (не выполнилась?)");
        }
        return true;
    }
    if (waitForModule(pid, moduleName, 3000)) {
        return true;
    }
    // На случай, если DLL уже была загружена до нас.
    if (isModuleLoaded(pid, moduleName)) {
        return true;
    }
    (void)process;
    return fail(error, "DLL не появилась в списке модулей процесса");
}

// ---------------------------------------------------------------------------
// 3. QueueUserAPC + LoadLibraryW
// ---------------------------------------------------------------------------
bool injectQueueUserApc(HANDLE process, DWORD pid, const std::wstring &wideDll,
                        void **remotePathOut, std::string *error) {
    LPTHREAD_START_ROUTINE loadLibrary = getLoadLibraryW();
    if (!loadLibrary) {
        return fail(error, "не найден LoadLibraryW");
    }
    void *remotePath = nullptr;
    if (!writeRemoteWString(process, wideDll, &remotePath, error)) {
        return false;
    }

    const std::vector<DWORD> threads = enumerateThreads(pid);
    if (threads.empty()) {
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        return fail(error, "не найдено ни одного потока процесса");
    }

    int queued = 0;
    for (DWORD tid : threads) {
        HANDLE thread = OpenThread(THREAD_SET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, tid);
        if (!thread) {
            continue;
        }
        if (QueueUserAPC(reinterpret_cast<PAPCFUNC>(loadLibrary), thread,
                         reinterpret_cast<ULONG_PTR>(remotePath))) {
            ++queued;
        }
        CloseHandle(thread);
    }
    if (queued == 0) {
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        return fail(error, "QueueUserAPC не удалось ни для одного потока");
    }
    // Память с путём нельзя освобождать до того, как APC выполнится, —
    // вызывающий код освободит её после проверки загрузки DLL.
    *remotePathOut = remotePath;
    return true;
}

// ---------------------------------------------------------------------------
// 4. Early Bird: CreateProcess(CREATE_SUSPENDED) + QueueUserAPC + ResumeThread
// ---------------------------------------------------------------------------
bool injectEarlyBird(HANDLE process, HANDLE mainThread, const std::wstring &wideDll,
                     void **remotePathOut, std::string *error) {
    LPTHREAD_START_ROUTINE loadLibrary = getLoadLibraryW();
    if (!loadLibrary) {
        return fail(error, "не найден LoadLibraryW");
    }
    void *remotePath = nullptr;
    if (!writeRemoteWString(process, wideDll, &remotePath, error)) {
        return false;
    }
    if (!QueueUserAPC(reinterpret_cast<PAPCFUNC>(loadLibrary), mainThread,
                      reinterpret_cast<ULONG_PTR>(remotePath))) {
        const DWORD code = GetLastError();
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        return fail(error, "QueueUserAPC: " + formatWinError(code));
    }
    if (ResumeThread(mainThread) == static_cast<DWORD>(-1)) {
        const DWORD code = GetLastError();
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        return fail(error, "ResumeThread: " + formatWinError(code));
    }
    *remotePathOut = remotePath;
    return true;
}

// ---------------------------------------------------------------------------
// 5. Thread hijacking: SuspendThread + SetThreadContext(RIP) + ResumeThread
// ---------------------------------------------------------------------------
struct SavedThreadContext {
    HANDLE thread = nullptr;
    CONTEXT context{};
};

bool hijackThread(HANDLE process, DWORD pid, const std::wstring &wideDll,
                  SavedThreadContext &saved, void **remotePathOut, void **remoteCodeOut,
                  std::string *error) {
    LPTHREAD_START_ROUTINE loadLibrary = getLoadLibraryW();
    if (!loadLibrary) {
        return fail(error, "не найден LoadLibraryW");
    }

    void *remotePath = nullptr;
    if (!writeRemoteWString(process, wideDll, &remotePath, error)) {
        return false;
    }

    // x64 shellcode:
    //   mov rcx, remotePath
    //   mov rax, LoadLibraryW
    //   and rsp, -16
    //   sub rsp, 0x20
    //   call rax
    //   jmp $
    std::vector<std::uint8_t> code;
    auto movRegImm64 = [&code](std::uint8_t opcode, std::uint64_t value) {
        code.push_back(0x48);
        code.push_back(opcode);
        for (int i = 0; i < 8; ++i) {
            code.push_back(static_cast<std::uint8_t>((value >> (8 * i)) & 0xFF));
        }
    };
    movRegImm64(0xB9, reinterpret_cast<std::uint64_t>(remotePath));  // mov rcx, path
    movRegImm64(0xB8, reinterpret_cast<std::uint64_t>(loadLibrary)); // mov rax, LoadLibraryW
    code.insert(code.end(), {0x48, 0x83, 0xE4, 0xF0});               // and rsp, -16
    code.insert(code.end(), {0x48, 0x83, 0xEC, 0x20});               // sub rsp, 0x20
    code.insert(code.end(), {0xFF, 0xD0});                           // call rax
    code.insert(code.end(), {0xEB, 0xFE});                           // jmp $

    void *remoteCode = allocRemote(process, code.size(), PAGE_EXECUTE_READWRITE);
    if (!remoteCode) {
        const DWORD codeError = GetLastError();
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        return fail(error, "VirtualAllocEx(code): " + formatWinError(codeError));
    }
    SIZE_T written = 0;
    if (!WriteProcessMemory(process, remoteCode, code.data(), code.size(), &written) ||
        written != code.size()) {
        const DWORD codeError = GetLastError();
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        VirtualFreeEx(process, remoteCode, 0, MEM_RELEASE);
        return fail(error, "WriteProcessMemory(code): " + formatWinError(codeError));
    }

    std::vector<DWORD> threads = enumerateThreads(pid);
    if (threads.empty()) {
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        VirtualFreeEx(process, remoteCode, 0, MEM_RELEASE);
        return fail(error, "не найдено потоков процесса");
    }
    // Предпочитаем поток lab_target с именем "lab_alertable_worker".
    // Если имени нет (произвольная цель) — берём поток с наибольшим TID:
    // у lab_target это рабочий поток, а не системный поток пула.
    DWORD targetTid = findNamedThread(pid, L"lab_alertable_worker");
    if (targetTid == 0) {
        targetTid = *std::max_element(threads.begin(), threads.end());
    }

    HANDLE thread = OpenThread(
        THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_QUERY_INFORMATION,
        FALSE, targetTid);
    if (!thread) {
        const DWORD codeError = GetLastError();
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        VirtualFreeEx(process, remoteCode, 0, MEM_RELEASE);
        return fail(error, "OpenThread: " + formatWinError(codeError));
    }

    if (SuspendThread(thread) == static_cast<DWORD>(-1)) {
        const DWORD codeError = GetLastError();
        CloseHandle(thread);
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        VirtualFreeEx(process, remoteCode, 0, MEM_RELEASE);
        return fail(error, "SuspendThread: " + formatWinError(codeError));
    }

    saved.thread = thread;
    saved.context.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
    if (!GetThreadContext(thread, &saved.context)) {
        const DWORD codeError = GetLastError();
        ResumeThread(thread);
        CloseHandle(thread);
        saved.thread = nullptr;
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        VirtualFreeEx(process, remoteCode, 0, MEM_RELEASE);
        return fail(error, "GetThreadContext: " + formatWinError(codeError));
    }

    CONTEXT patched = saved.context;
    patched.Rip = reinterpret_cast<DWORD64>(remoteCode);
    if (!SetThreadContext(thread, &patched)) {
        const DWORD codeError = GetLastError();
        SetThreadContext(thread, &saved.context);
        ResumeThread(thread);
        CloseHandle(thread);
        saved.thread = nullptr;
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        VirtualFreeEx(process, remoteCode, 0, MEM_RELEASE);
        return fail(error, "SetThreadContext: " + formatWinError(codeError));
    }

    if (ResumeThread(thread) == static_cast<DWORD>(-1)) {
        const DWORD codeError = GetLastError();
        CloseHandle(thread);
        saved.thread = nullptr;
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        VirtualFreeEx(process, remoteCode, 0, MEM_RELEASE);
        return fail(error, "ResumeThread: " + formatWinError(codeError));
    }

    *remotePathOut = remotePath;
    *remoteCodeOut = remoteCode;
    return true;
}

void restoreHijackedThread(SavedThreadContext &saved) {
    if (saved.thread) {
        SuspendThread(saved.thread);
        SetThreadContext(saved.thread, &saved.context);
        ResumeThread(saved.thread);
        CloseHandle(saved.thread);
        saved.thread = nullptr;
    }
}

struct LaunchResult {
    PROCESS_INFORMATION pi{};
    bool created = false;
    bool suspended = false;
};

bool launchTarget(const fs::path &targetPath, int seconds, const fs::path &markerPath,
                  bool suspended, LaunchResult &launch, std::string *error) {
    SetEnvironmentVariableA("LAB_PLUGIN_MARKER", markerPath.string().c_str());

    const std::wstring wideTarget = toWide(targetPath);
    std::wstring commandLine = L"\"" + wideTarget + L"\" --seconds " +
                               std::to_wstring(seconds);
    std::vector<wchar_t> commandBuffer(commandLine.begin(), commandLine.end());
    commandBuffer.push_back(L'\0');

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    const DWORD flags = suspended ? CREATE_SUSPENDED : 0;
    if (!CreateProcessW(wideTarget.c_str(), commandBuffer.data(), nullptr, nullptr, FALSE,
                        flags, nullptr, nullptr, &startup, &launch.pi)) {
        return fail(error, "CreateProcessW: " + formatWinError(GetLastError()));
    }
    launch.created = true;
    launch.suspended = suspended;
    return true;
}

int runWindowsLab(const Options &options, const fs::path &exeDir) {
    const fs::path targetPath = exeDir / LAB_TARGET_FILENAME;
    const fs::path pluginPath =
        options.dllPath.empty() ? exeDir / LAB_PLUGIN_FILENAME : options.dllPath;

    std::error_code ec;
    const bool externalTarget = options.pid != 0 || !options.processName.empty();
    if (!externalTarget && !fs::exists(targetPath, ec)) {
        std::cerr << "Не найден lab_target рядом с инжектором: " << targetPath.string() << "\n";
        return 1;
    }
    if (!fs::exists(pluginPath, ec)) {
        std::cerr << "Не найдена DLL для внедрения: " << pluginPath.string() << "\n";
        return 1;
    }

    const fs::path markerPath =
        exeDir / ("lab_plugin_marker_" + std::to_string(selfPid()) + ".txt");
    if (!externalTarget) {
        fs::remove(markerPath, ec);
    }

    std::cout << "Способ: " << injection::methodName(options.method) << " — "
              << injection::methodDescription(options.method) << "\n";
    if (!externalTarget) {
        std::cout << "Цель (запускается инжектором): " << targetPath.string() << "\n";
    }
    std::cout << "DLL: " << pluginPath.string() << "\n\n";

    if (options.method == injection::Method::LdPreload) {
        std::cerr << "LD_PRELOAD доступен только на Linux/macOS (запуск дочернего процесса).\n";
        return 1;
    }

    const std::wstring wideDll = toWide(pluginPath);
    const bool verifyMarker = !externalTarget;
    const bool earlyBird = options.method == injection::Method::EarlyBird;

    LaunchResult launch;
    HANDLE process = nullptr;
    DWORD pid = 0;
    DWORD mainThreadId = 0;
    int result = 1;

    if (externalTarget) {
        if (options.pid != 0) {
            pid = options.pid;
        } else {
            pid = findProcessIdByName(options.processName);
            if (pid == 0) {
                std::cerr << "Процесс не найден\n";
                return 1;
            }
        }
        process = OpenProcess(
            PROCESS_CREATE_THREAD | PROCESS_VM_OPERATION | PROCESS_VM_WRITE |
                PROCESS_VM_READ | PROCESS_QUERY_INFORMATION | PROCESS_SUSPEND_RESUME |
                SYNCHRONIZE,
            FALSE, pid);
        if (!process) {
            std::cerr << "OpenProcess(" << pid << "): " << formatWinError(GetLastError()) << "\n";
            return 1;
        }
        std::cout << "Внедрение в существующий процесс PID=" << pid << "\n";
    } else {
        std::string launchError;
        if (!launchTarget(targetPath, options.seconds, markerPath, earlyBird, launch,
                          &launchError)) {
            std::cerr << launchError << "\n";
            return 1;
        }
        process = launch.pi.hProcess;
        pid = launch.pi.dwProcessId;
        mainThreadId = launch.pi.dwThreadId;
        std::cout << "Цель запущена. PID=" << pid;
        if (earlyBird) {
            std::cout << " (suspended, главный поток " << mainThreadId << ")";
        }
        std::cout << "\n";
        if (!earlyBird) {
            // Ждём, пока цель доинициализируется: у lab_target должны
            // появиться alertable-рабочие потоки с именем lab_alertable_worker.
            // Перехват потока во время загрузки DLL/CRT (или потока пула) может
            // зацепить поток в неподходящем состоянии.
            for (int waited = 0; waited < 3000; waited += 50) {
                if (WaitForSingleObject(process, 0) != WAIT_TIMEOUT) {
                    break;
                }
                if (findNamedThread(pid, L"lab_alertable_worker") != 0) {
                    break;
                }
                sleepMs(50);
            }
            sleepMs(100);
            if (WaitForSingleObject(process, 0) != WAIT_TIMEOUT) {
                std::cerr << "Цель завершилась слишком рано\n";
                if (launch.created) {
                    CloseHandle(launch.pi.hThread);
                    CloseHandle(launch.pi.hProcess);
                }
                return 1;
            }
        }
    }

    std::string error;
    bool injected = false;
    std::string markerContent;
    std::string details;
    void *remotePath = nullptr;
    void *remoteCode = nullptr;
    SavedThreadContext savedContext;

    switch (options.method) {
        case injection::Method::LoadLibraryRemote:
            injected = injectLoadLibrary(process, wideDll, &error);
            if (injected) {
                details = "CreateRemoteThread(LoadLibraryW) выполнился";
            }
            break;

        case injection::Method::NtCreateThreadEx:
            injected = injectNtCreateThreadEx(process, wideDll, &error);
            if (injected) {
                details = "NtCreateThreadEx(LoadLibraryW) выполнился";
            }
            break;

        case injection::Method::QueueUserApc: {
            injected = injectQueueUserApc(process, pid, wideDll, &remotePath, &error);
            if (injected) {
                injected = verifyLoaded(process, pid, pluginPath, markerPath, verifyMarker,
                                        &markerContent, &error);
                if (injected) {
                    details = "APC доставлен и LoadLibraryW выполнился в alertable-потоке";
                }
            }
            break;
        }

        case injection::Method::EarlyBird: {
            HANDLE mainThread = launch.created ? launch.pi.hThread : nullptr;
            if (!mainThread) {
                error = "Early Bird работает только для процесса, запущенного инжектором";
                break;
            }
            injected = injectEarlyBird(process, mainThread, wideDll, &remotePath, &error);
            if (injected) {
                injected = verifyLoaded(process, pid, pluginPath, markerPath, verifyMarker,
                                        &markerContent, &error);
                if (injected) {
                    details = "APC выполнен главным потоком до точки входа процесса";
                }
            }
            break;
        }

        case injection::Method::ThreadHijack: {
            injected = hijackThread(process, pid, wideDll, savedContext, &remotePath,
                                    &remoteCode, &error);
            if (injected) {
                injected = verifyLoaded(process, pid, pluginPath, markerPath, verifyMarker,
                                        &markerContent, &error);
                if (injected) {
                    details = "RIP потока перенаправлен на shellcode с LoadLibraryW";
                }
            }
            break;
        }

        case injection::Method::ManualMap: {
            injection::ManualMapResult mm{};
            injected = injection::manualMapDll(process, pluginPath, &mm, &error);
            if (injected) {
                std::ostringstream ss;
                ss << "PE-образ отображён вручную по адресу 0x" << std::hex
                   << reinterpret_cast<std::uintptr_t>(mm.remoteBase)
                   << ", точка входа вернула " << std::dec << mm.entryExitCode;
                details = ss.str();
                if (verifyMarker) {
                    injected = waitForMarker(markerPath, markerContent, 2000);
                    if (!injected) {
                        error = "manual map: точка входа выполнилась, но marker не появился";
                    }
                }
            }
            break;
        }

        case injection::Method::LdPreload:
            error = "LD_PRELOAD недоступен на Windows";
            break;
    }

    if (injected) {
        if (verifyMarker && markerContent.empty()) {
            waitForMarker(markerPath, markerContent, 2000);
        }
        std::cout << "✅ Внедрение успешно: " << details << "\n";
        if (!markerContent.empty()) {
            std::cout << "   Marker-файл: " << markerContent << "\n";
        } else if (externalTarget) {
            std::cout << "   (marker не проверялся: цель не запускалась инжектором)\n";
        }
        result = 0;
    } else {
        std::cerr << "❌ Внедрение не удалось: " << error << "\n";
    }

    // Восстанавливаем поток после thread hijacking и освобождаем удалённую память.
    if (savedContext.thread) {
        restoreHijackedThread(savedContext);
    }
    if (remotePath && process) {
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
    }
    if (remoteCode && process) {
        VirtualFreeEx(process, remoteCode, 0, MEM_RELEASE);
    }

    if (launch.created) {
        // Лабораторная цель больше не нужна — завершаем сразу после проверки.
        TerminateProcess(process, 0);
        WaitForSingleObject(process, 2000);
        CloseHandle(launch.pi.hThread);
        CloseHandle(launch.pi.hProcess);
        fs::remove(markerPath, ec);
    } else if (process) {
        CloseHandle(process);
    }

    return result;
}

#else

int runPosixLab(const Options &options, const fs::path &exeDir) {
    if (options.method != injection::Method::LdPreload &&
        options.method != injection::Method::LoadLibraryRemote) {
        std::cerr << "На Linux/macOS в учебной лаборатории доступен только --method ld_preload "
                     "(подключение библиотеки загрузчиком при старте дочернего процесса).\n";
        return 1;
    }
    if (options.pid != 0 || !options.processName.empty()) {
        std::cerr << "На Linux/macOS внедрение в уже запущенный процесс в этой лаборатории "
                     "не реализовано (см. README: ptrace + dlopen).\n";
        return 1;
    }

    const fs::path targetPath = exeDir / LAB_TARGET_FILENAME;
    const fs::path pluginPath =
        options.dllPath.empty() ? exeDir / LAB_PLUGIN_FILENAME : options.dllPath;
    const fs::path markerPath =
        exeDir / ("lab_plugin_marker_" + std::to_string(selfPid()) + ".txt");

    std::error_code ec;
    if (!fs::exists(targetPath, ec)) {
        std::cerr << "Не найден lab_target рядом с инжектором: " << targetPath.string() << "\n";
        return 1;
    }
    if (!fs::exists(pluginPath, ec)) {
        std::cerr << "Не найдена библиотека: " << pluginPath.string() << "\n";
        return 1;
    }
    fs::remove(markerPath, ec);

#  ifdef __APPLE__
    const char *loaderVariable = "DYLD_INSERT_LIBRARIES";
    std::cout << "Механизм macOS: DYLD_INSERT_LIBRARIES (загрузчик dyld)\n";
#  else
    const char *loaderVariable = "LD_PRELOAD";
    std::cout << "Механизм Linux: LD_PRELOAD (динамический загрузчик)\n";
#  endif
    std::cout << "Цель (запускается инжектором): " << targetPath.string() << "\n";
    std::cout << "Плагин: " << pluginPath.string() << "\n";
    std::cout << "Примечание: это подключение библиотеки загрузчиком при старте\n"
              << "подконтрольного процесса, а не внедрение в уже запущенный чужой процесс.\n\n";
    std::cout.flush();

    const pid_t child = fork();
    if (child < 0) {
        std::cerr << "fork() не удалось\n";
        return 1;
    }
    if (child == 0) {
        setenv("LAB_PLUGIN_MARKER", markerPath.string().c_str(), 1);
        setenv(loaderVariable, fs::absolute(pluginPath).string().c_str(), 1);
        const std::string seconds = std::to_string(options.seconds);
        execl(targetPath.string().c_str(), targetPath.string().c_str(), "--seconds",
              seconds.c_str(), static_cast<char *>(nullptr));
        _exit(127);
    }

    std::string markerContent;
    const bool markerFound = waitForMarker(markerPath, markerContent, 3000);
    kill(child, SIGTERM);
    int status = 0;
    waitpid(child, &status, 0);
    fs::remove(markerPath, ec);

    if (markerFound) {
        std::cout << "✅ Плагин загружен в процесс-цель!\n";
        std::cout << "   Marker-файл: " << markerContent << "\n";
        return 0;
    }
    std::cerr << "Marker-файл не появился — плагин не загрузился.\n";
    std::cerr << "На macOS DYLD_INSERT_LIBRARIES может блокироваться SIP/подписью.\n";
    return 1;
}

#endif

}  // namespace

int main(int argc, char *argv[]) {
    setupConsole();

    std::cout << "==========================================================\n"
              << "  Раздел 14: учебная лаборатория внедрения библиотеки\n"
              << "==========================================================\n";

    Options options;
#ifdef _WIN32
    options.method = injection::Method::LoadLibraryRemote;
#else
    options.method = injection::Method::LdPreload;
#endif

    std::string parseError;
    if (!parseOptions(argc, argv, options, parseError)) {
        std::cerr << parseError << "\n\n";
        printUsage(argc > 0 ? argv[0] : "lab_injector");
        return 2;
    }
    if (options.showHelp) {
        printUsage(argc > 0 ? argv[0] : "lab_injector");
        return 0;
    }
    if (options.listMethods) {
        printMethods();
        return 0;
    }

    const fs::path exeDir = executableDir(argc > 0 ? argv[0] : ".");
    std::cout << "Каталог сборки: " << exeDir.string() << "\n\n";

#ifdef _WIN32
    return runWindowsLab(options, exeDir);
#else
    return runPosixLab(options, exeDir);
#endif
}
