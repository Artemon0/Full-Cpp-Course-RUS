/*
 * ============================================================================
 * Раздел 14: Учебный инжектор lab_injector
 * ============================================================================
 * ⚠️ ЭТО УЧЕБНАЯ ЛАБОРАТОРНАЯ РАБОТА, А НЕ УНИВЕРСАЛЬНЫЙ ИНЖЕКТОР.
 *
 * Инжектор НЕ принимает PID и НЕ умеет выбирать произвольную цель.
 * Он сам запускает встроенную учебную цель lab_target (лежит рядом с ним)
 * и внедряет в неё учебный плагин lab_plugin. Это позволяет безопасно
 * разобрать механику внедрения и не создаёт инструмент для чужих процессов
 * или многопользовательских игр.
 *
 * Windows:
 *   1. CreateProcess(lab_target) — запускаем подконтрольную цель.
 *   2. OpenProcess + VirtualAllocEx + WriteProcessMemory — кладём путь к DLL
 *      в память цели.
 *   3. CreateRemoteThread(LoadLibraryW, путь) — заставляем цель загрузить DLL.
 *   4. Ждём marker-файл, который создаёт статический конструктор плагина.
 *
 * Linux / macOS:
 *   Используется штатный механизм динамического загрузчика при запуске
 *   подконтрольного процесса: LD_PRELOAD (Linux) / DYLD_INSERT_LIBRARIES (macOS).
 *   Это не внедрение в уже работающий чужой процесс, а демонстрация того,
 *   как загрузчик подключает библиотеку к процессу.
 *
 * ⚠️ Внедрение библиотек в чужие процессы без разрешения владельца
 *    незаконно и/или нарушает правила игр. Материал — только для защиты,
 *    отладки своих приложений и обучения.
 * ============================================================================
 */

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
#else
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

static void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

static unsigned long selfPid() {
#ifdef _WIN32
    return static_cast<unsigned long>(GetCurrentProcessId());
#else
    return static_cast<unsigned long>(getpid());
#endif
}

static fs::path executableDir(const char *argv0) {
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

static void sleepMs(int milliseconds) {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

static bool waitForMarker(const fs::path &markerPath, std::string &content, int timeoutMs) {
    for (int waited = 0; waited <= timeoutMs; waited += 100) {
        std::error_code ec;
        if (fs::exists(markerPath, ec)) {
            std::ifstream file(markerPath);
            std::ostringstream ss;
            ss << file.rdbuf();
            content = ss.str();
            // Убираем перевод строки в конце для аккуратного вывода.
            while (!content.empty() && (content.back() == '\n' || content.back() == '\r')) {
                content.pop_back();
            }
            return true;
        }
        sleepMs(100);
    }
    return false;
}

#ifdef _WIN32
static std::string formatWinError(unsigned long code) {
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

static int runWindowsLab(const fs::path &exeDir, const fs::path &targetPath,
                         const fs::path &pluginPath, const fs::path &markerPath) {
    (void)exeDir;
    std::cout << "Механизм Windows: CreateRemoteThread + LoadLibraryW\n";
    std::cout << "Цель (запускается инжектором): " << targetPath.string() << "\n";
    std::cout << "Плагин: " << pluginPath.string() << "\n\n";
    std::cout.flush();

    SetEnvironmentVariableA("LAB_PLUGIN_MARKER", markerPath.string().c_str());

    // Используем широкие строки, чтобы путь с русскими буквами тоже работал.
    const std::wstring wideTarget = fs::absolute(targetPath).wstring();
    std::wstring commandLine = L"\"" + wideTarget + L"\" --seconds 6";
    std::vector<wchar_t> commandBuffer(commandLine.begin(), commandLine.end());
    commandBuffer.push_back(L'\0');

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(wideTarget.c_str(), commandBuffer.data(), nullptr, nullptr,
                        FALSE, 0, nullptr, nullptr, &startup, &process)) {
        std::cerr << "CreateProcessW не удалось: " << formatWinError(GetLastError()) << "\n";
        return 1;
    }

    // Даём цели немного времени на инициализацию.
    sleepMs(500);
    if (WaitForSingleObject(process.hProcess, 0) != WAIT_TIMEOUT) {
        std::cerr << "Цель завершилась слишком рано.\n";
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return 1;
    }

    int result = 1;
    HANDLE remoteProcess = nullptr;
    void *remoteMemory = nullptr;
    HANDLE remoteThread = nullptr;

    do {
        const DWORD access = PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
                             PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ;
        remoteProcess = OpenProcess(access, FALSE, process.dwProcessId);
        if (!remoteProcess) {
            std::cerr << "OpenProcess не удалось: " << formatWinError(GetLastError()) << "\n";
            break;
        }

        // Адрес LoadLibraryW в kernel32 одинаков во всех процессах одной
        // разрядности в текущей сессии Windows (ASLR использует общий образ системы).
        HMODULE kernel32 = GetModuleHandleA("kernel32.dll");
        if (!kernel32) {
            std::cerr << "Не удалось получить kernel32.dll\n";
            break;
        }
        auto loadLibrary = reinterpret_cast<LPTHREAD_START_ROUTINE>(
            GetProcAddress(kernel32, "LoadLibraryW"));
        if (!loadLibrary) {
            std::cerr << "Не удалось найти LoadLibraryW\n";
            break;
        }

        const std::wstring widePath = fs::absolute(pluginPath).wstring();
        const SIZE_T pathBytes = (widePath.size() + 1) * sizeof(wchar_t);

        remoteMemory = VirtualAllocEx(remoteProcess, nullptr, pathBytes,
                                      MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!remoteMemory) {
            std::cerr << "VirtualAllocEx не удалось: " << formatWinError(GetLastError()) << "\n";
            break;
        }

        SIZE_T written = 0;
        if (!WriteProcessMemory(remoteProcess, remoteMemory, widePath.c_str(), pathBytes,
                                &written) || written != pathBytes) {
            std::cerr << "WriteProcessMemory не удалось: " << formatWinError(GetLastError()) << "\n";
            break;
        }

        remoteThread = CreateRemoteThread(remoteProcess, nullptr, 0, loadLibrary,
                                          remoteMemory, 0, nullptr);
        if (!remoteThread) {
            std::cerr << "CreateRemoteThread не удалось: " << formatWinError(GetLastError()) << "\n";
            break;
        }

        const DWORD waitResult = WaitForSingleObject(remoteThread, 5000);
        if (waitResult != WAIT_OBJECT_0) {
            std::cerr << "Поток LoadLibraryW не завершился вовремя.\n";
            break;
        }
        DWORD moduleHandle = 0;
        GetExitCodeThread(remoteThread, &moduleHandle);
        if (moduleHandle == 0) {
            std::cerr << "LoadLibraryW в цели вернул 0 (DLL не загрузилась).\n";
            break;
        }

        std::string markerContent;
        if (waitForMarker(markerPath, markerContent, 3000)) {
            std::cout << "✅ Плагин загружен в процесс-цель!\n";
            std::cout << "   Marker-файл: " << markerContent << "\n";
            result = 0;
        } else {
            std::cerr << "Marker-файл не появился — плагин не выполнился.\n";
        }
    } while (false);

    if (remoteThread) CloseHandle(remoteThread);
    if (remoteMemory) VirtualFreeEx(remoteProcess, remoteMemory, 0, MEM_RELEASE);
    if (remoteProcess) CloseHandle(remoteProcess);

    // Дожидаемся завершения цели (она живёт 6 секунд), иначе завершаем принудительно.
    if (WaitForSingleObject(process.hProcess, 8000) == WAIT_TIMEOUT) {
        TerminateProcess(process.hProcess, 1);
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);

    std::error_code ec;
    fs::remove(markerPath, ec);
    return result;
}
#else
static int runPosixLab(const fs::path &exeDir, const fs::path &targetPath,
                       const fs::path &pluginPath, const fs::path &markerPath) {
    (void)exeDir;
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
        execl(targetPath.string().c_str(), targetPath.string().c_str(), "--seconds", "5",
              static_cast<char *>(nullptr));
        _exit(127);
    }

    std::string markerContent;
    const bool markerFound = waitForMarker(markerPath, markerContent, 3000);

    int status = 0;
    waitpid(child, &status, 0);

    std::error_code ec;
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

int main(int argc, char *argv[]) {
    setupConsole();

    std::cout << "==========================================================\n"
              << "  Раздел 14: учебная лаборатория внедрения библиотеки\n"
              << "==========================================================\n"
              << "⚠️  Только для собственной учебной цели lab_target!\n"
              << "    Никаких чужих процессов, игр и обхода античитов.\n\n";

    const fs::path exeDir = executableDir(argc > 0 ? argv[0] : ".");
    const fs::path targetPath = exeDir / LAB_TARGET_FILENAME;
    const fs::path pluginPath = exeDir / LAB_PLUGIN_FILENAME;
    const fs::path markerPath =
        exeDir / ("lab_plugin_marker_" + std::to_string(selfPid()) + ".txt");

    std::error_code ec;
    if (!fs::exists(targetPath, ec)) {
        std::cerr << "Не найден lab_target рядом с инжектором: " << targetPath.string() << "\n";
        return 1;
    }
    if (!fs::exists(pluginPath, ec)) {
        std::cerr << "Не найден lab_plugin рядом с инжектором: " << pluginPath.string() << "\n";
        return 1;
    }
    fs::remove(markerPath, ec);

    std::cout << "Каталог сборки: " << exeDir.string() << "\n\n";

#ifdef _WIN32
    return runWindowsLab(exeDir, targetPath, pluginPath, markerPath);
#else
    return runPosixLab(exeDir, targetPath, pluginPath, markerPath);
#endif
}
