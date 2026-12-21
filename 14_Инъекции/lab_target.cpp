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

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    while (std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::cout << "[lab_target] Завершаю работу.\n";
    return 0;
}
