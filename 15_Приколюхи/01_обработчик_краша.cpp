/*
 * ============================================================================
 * Урок 15.1: Свой обработчик краша (segfault / access violation)
 * ============================================================================
 * Показывает, как перехватить падение программы и напечатать стек вызовов.
 *
 *   Windows: SetUnhandledExceptionFilter + CaptureStackBackTrace
 *   Linux/macOS: sigaction + backtrace / backtrace_symbols_fd
 *
 * Запуск:
 *   fun_01_crash_handler            — установить обработчик и упасть (демо)
 *   fun_01_crash_handler --no-crash — только установить обработчик (без падения)
 *
 * Для символов на Linux собирайте с -rdynamic (CMake уже добавляет флаг).
 * На Windows адреса можно сопоставить с PDB-символами через отладчик/CDB.
 * ============================================================================
 */

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#else
#  include <execinfo.h>
#  include <unistd.h>
#endif

static void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

#ifdef _WIN32

static LONG WINAPI unhandledExceptionFilter(EXCEPTION_POINTERS *info) {
    const DWORD code = info && info->ExceptionRecord ? info->ExceptionRecord->ExceptionCode : 0;
    std::fprintf(stderr, "\n[crash] Необработанное исключение Windows: 0x%08lX\n",
                 static_cast<unsigned long>(code));

    void *frames[32] = {};
    const USHORT count = CaptureStackBackTrace(0, 32, frames, nullptr);
    std::fprintf(stderr, "[crash] Стек вызовов (%u кадров):\n", static_cast<unsigned>(count));
    for (USHORT i = 0; i < count; ++i) {
        std::fprintf(stderr, "  #%02u  %p\n", static_cast<unsigned>(i), frames[i]);
    }
    std::fflush(stderr);
    return EXCEPTION_EXECUTE_HANDLER;
}

static void installCrashHandler() {
    SetUnhandledExceptionFilter(unhandledExceptionFilter);
}

#else

static void signalHandler(int signalNumber) {
    const char *name = "UNKNOWN";
    switch (signalNumber) {
        case SIGSEGV: name = "SIGSEGV (нарушение доступа к памяти)"; break;
        case SIGABRT: name = "SIGABRT (abort)"; break;
        case SIGFPE: name = "SIGFPE (арифметическая ошибка)"; break;
        case SIGILL: name = "SIGILL (недопустимая инструкция)"; break;
#ifdef SIGBUS
        case SIGBUS: name = "SIGBUS (ошибка шины/адресации)"; break;
#endif
        default: break;
    }

    char message[256];
    const int length = std::snprintf(message, sizeof(message),
                                     "\n[crash] Получен сигнал %d: %s\n[crash] Стек вызовов:\n",
                                     signalNumber, name);
    if (length > 0) {
        // write() — async-signal-safe, в отличие от std::cout/printf.
        ssize_t ignored = ::write(STDERR_FILENO, message, static_cast<std::size_t>(length));
        (void)ignored;
    }

    void *frames[32] = {};
    const int count = backtrace(frames, 32);
    backtrace_symbols_fd(frames, count, STDERR_FILENO);
    _exit(128 + signalNumber);
}

static void installCrashHandler() {
    struct sigaction action {};
    action.sa_handler = signalHandler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_RESETHAND;  // после первого срабатывания вернуть обработчик по умолчанию
    sigaction(SIGSEGV, &action, nullptr);
    sigaction(SIGABRT, &action, nullptr);
    sigaction(SIGFPE, &action, nullptr);
    sigaction(SIGILL, &action, nullptr);
#ifdef SIGBUS
    sigaction(SIGBUS, &action, nullptr);
#endif
}

#endif

// Функция, которая специально разыменовывает nullptr (в демо-режиме).
// noinline нужен, чтобы вызов остался в стеке и был виден в backtrace.
#if defined(_MSC_VER)
__declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
__attribute__((noinline))
#endif
static void triggerCrash() {
    volatile int *pointer = nullptr;
    *pointer = 42;  // обращение по нулевому адресу
}

int main(int argc, char *argv[]) {
    setupConsole();
    std::cout << "=== Обработчик краша ===\n";
    std::cout << "Устанавливаем обработчик и...\n";

    installCrashHandler();

    const bool noCrash = (argc > 1 && std::strcmp(argv[1], "--no-crash") == 0);
    if (noCrash) {
        std::cout << "Режим --no-crash: обработчик установлен, падение не провоцируем.\n";
        return 0;
    }

    std::cout << "Сейчас произойдёт намеренное падение (SIGSEGV / Access Violation).\n"
              << "Обработчик должен напечатать стек вызовов.\n\n";
    std::cout.flush();
    triggerCrash();

    std::cout << "Эта строка не выполнится.\n";
    return 0;
}
