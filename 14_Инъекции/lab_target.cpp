/*
 * ============================================================================
 * Раздел 14: Учебная цель lab_target
 * ============================================================================
 * Простое консольное приложение, которое «живёт» несколько секунд.
 * Используется ТОЛЬКО как подконтрольная цель для lab_injector.
 *
 * Запуск:
 *   lab_target                 — живёт 15 секунд
 *   lab_target --seconds 5     — живёт 5 секунд
 * ============================================================================
 */

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <thread>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#else
#  include <unistd.h>
#endif

static void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

static std::uint32_t currentPid() {
#ifdef _WIN32
    return static_cast<std::uint32_t>(GetCurrentProcessId());
#else
    return static_cast<std::uint32_t>(getpid());
#endif
}

#ifdef _WIN32
namespace {
std::atomic<bool> g_stopWorkers{false};

// Поток в alertable-ожидании (SleepEx с bAlertable=TRUE). В таком состоянии
// ядро доставляет APC — это нужно для демонстрации QueueUserAPC и
// перехвата потока (thread hijacking) в учебной лаборатории.
DWORD WINAPI alertableWorkerProc(LPVOID) {
    // Помечаем поток понятным именем, чтобы инжектор мог выбрать именно
    // рабочий поток lab_target, а не системный поток пула.
    using SetThreadDescriptionFn = HRESULT(WINAPI *)(HANDLE, PCWSTR);
    if (HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll")) {
        auto setThreadDescription = reinterpret_cast<SetThreadDescriptionFn>(
            reinterpret_cast<void *>(GetProcAddress(kernel32, "SetThreadDescription")));
        if (setThreadDescription) {
            setThreadDescription(GetCurrentThread(), L"lab_alertable_worker");
        }
    }
    while (!g_stopWorkers.load(std::memory_order_relaxed)) {
        SleepEx(200, TRUE);
    }
    return 0;
}
}  // namespace
#endif

int main(int argc, char *argv[]) {
    setupConsole();
    std::cout.setf(std::ios::unitbuf);

    int seconds = 15;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--seconds") == 0 && i + 1 < argc) {
            seconds = std::atoi(argv[++i]);
            if (seconds < 1) {
                seconds = 1;
            }
        }
    }

    std::cout << "[lab_target] Запущен. PID=" << currentPid()
              << ". Буду работать " << seconds << " с.\n";

#ifdef _WIN32
    // Два рабочих потока в alertable-ожидании: цели для APC / hijack.
    HANDLE workers[2] = {nullptr, nullptr};
    for (HANDLE &worker : workers) {
        worker = CreateThread(nullptr, 0, alertableWorkerProc, nullptr, 0, nullptr);
    }
    std::cout << "[lab_target] Alertable-потоки для APC/hijack: готовы.\n";
#endif

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    while (std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

#ifdef _WIN32
    g_stopWorkers.store(true, std::memory_order_relaxed);
    for (HANDLE worker : workers) {
        if (worker) {
            WaitForSingleObject(worker, 1000);
            CloseHandle(worker);
        }
    }
#endif

    std::cout << "[lab_target] Завершаю работу.\n";
    return 0;
}
