#include "process.h"

#ifdef _WIN32

#ifndef NOMINMAX
#  define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <tlhelp32.h>

#include <cwchar>
#include <string>

namespace cheat {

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

std::uint32_t findProcessId(const std::wstring &exeName) {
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

}  // namespace

Process::~Process() {
    close();
}

bool Process::openByName(const std::wstring &exeName, std::string *error) {
    const std::uint32_t foundPid = findProcessId(exeName);
    if (foundPid == 0) {
        if (error) {
            *error = "процесс не найден: " +
                     std::string(exeName.begin(), exeName.end());
        }
        return false;
    }
    return openByPid(foundPid, error);
}

bool Process::openByPid(std::uint32_t pid, std::string *error) {
    close();
    if (pid == 0) {
        if (error) *error = "PID не может быть 0";
        return false;
    }
    const DWORD access = PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION |
                         PROCESS_QUERY_INFORMATION;
    HANDLE handle = OpenProcess(access, FALSE, static_cast<DWORD>(pid));
    if (!handle) {
        if (error) {
            *error = "OpenProcess(" + std::to_string(pid) + "): " +
                     formatWinError(GetLastError());
        }
        return false;
    }
    handle_ = handle;
    pid_ = pid;
    return true;
}

void Process::close() {
    if (handle_) {
        CloseHandle(static_cast<HANDLE>(handle_));
        handle_ = nullptr;
    }
    pid_ = 0;
}

std::uintptr_t Process::moduleBase(const std::wstring &moduleName,
                                   std::string *error) const {
    if (!isOpen()) {
        if (error) *error = "процесс не открыт";
        return 0;
    }
    HANDLE snapshot = CreateToolhelp32Snapshot(
        TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, static_cast<DWORD>(pid_));
    if (snapshot == INVALID_HANDLE_VALUE) {
        if (error) *error = "CreateToolhelp32Snapshot: " + formatWinError(GetLastError());
        return 0;
    }
    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    std::uintptr_t base = 0;
    if (Module32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szModule, moduleName.c_str()) == 0) {
                base = reinterpret_cast<std::uintptr_t>(entry.modBaseAddr);
                break;
            }
        } while (Module32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    if (base == 0 && error) {
        *error = "модуль не найден: " +
                 std::string(moduleName.begin(), moduleName.end());
    }
    return base;
}

bool Process::readBytes(std::uintptr_t address, void *buffer, std::size_t size) const {
    if (!isOpen() || address == 0 || size == 0) {
        return false;
    }
    SIZE_T bytesRead = 0;
    const BOOL ok = ReadProcessMemory(static_cast<HANDLE>(handle_),
                                      reinterpret_cast<LPCVOID>(address), buffer, size,
                                      &bytesRead);
    return ok != FALSE && bytesRead == size;
}

bool Process::writeBytes(std::uintptr_t address, const void *buffer, std::size_t size) const {
    if (!isOpen() || address == 0 || size == 0) {
        return false;
    }
    SIZE_T bytesWritten = 0;
    const BOOL ok = WriteProcessMemory(static_cast<HANDLE>(handle_),
                                       reinterpret_cast<LPVOID>(address),
                                       buffer, size, &bytesWritten);
    return ok != FALSE && bytesWritten == size;
}

}  // namespace cheat

#endif  // _WIN32
