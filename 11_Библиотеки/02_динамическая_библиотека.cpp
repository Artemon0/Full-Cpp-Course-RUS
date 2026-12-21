/*
 * ============================================================================
 * Урок 11.2: Динамическая загрузка библиотеки (DLL / SO / DYLIB)
 * ============================================================================
 * Программа не линкуется с greeter на этапе сборки. Вместо этого она
 * загружает библиотеку во время выполнения через LoadLibraryA (Windows)
 * или dlopen (Linux/macOS) и ищет функции по имени через GetProcAddress/dlsym.
 *
 * Именно так работают плагины: ядро приложения не знает заранее, какие
 * библиотеки будут подключены.
 *
 * Использование:
 *   02_dynamic_demo                 — ищет библиотеку greeter рядом с собой
 *   02_dynamic_demo путь/к/файлу    — загружает указанную библиотеку
 * ============================================================================
 */

#include "dynamic_library.h"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#  include <windows.h>
#endif

static void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

int main(int argc, char *argv[]) {
    setupConsole();
    namespace fs = std::filesystem;

    std::cout << "=== Динамическая загрузка библиотеки ===\n\n";

    // Собираем список кандидатов: путь из аргумента или файл рядом с exe.
    std::vector<std::string> candidates;
    if (argc > 1) {
        candidates.emplace_back(argv[1]);
    }

    std::error_code ec;
    fs::path exeDir = fs::absolute(argv[0], ec).parent_path();
    if (ec) {
        exeDir = fs::current_path(ec);
    }
    for (const std::string &name : DynamicLibrary::candidateNames("greeter")) {
        candidates.push_back((exeDir / name).string());
    }

    DynamicLibrary library;
    std::string error;
    bool loaded = false;
    for (const std::string &candidate : candidates) {
        if (library.open(candidate, &error)) {
            loaded = true;
            break;
        }
    }

    if (!loaded) {
        std::cerr << "Не удалось загрузить библиотеку greeter.\n";
        std::cerr << "Последняя ошибка: " << error << "\n";
        std::cerr << "Соберите проект через CMake — библиотека копируется автоматически.\n";
        return 1;
    }

    std::cout << "Загружена библиотека: " << library.path() << "\n\n";

    // Типы функций должны ТОЧНО совпадать с сигнатурами в greeter.h.
    using VersionFn = const char *(*)();
    using AddFn = int (*)(int, int);
    using FormatFn = int (*)(const char *, char *, int);

    auto version = library.symbol<VersionFn>("greeter_version", &error);
    auto add = library.symbol<AddFn>("greeter_add", &error);
    auto format = library.symbol<FormatFn>("greeter_format", &error);

    if (!version || !add || !format) {
        std::cerr << "Ошибка поиска символов: " << error << "\n";
        return 1;
    }

    std::cout << "greeter_version() = " << version() << "\n";
    std::cout << "greeter_add(40, 2) = " << add(40, 2) << "\n";

    char buffer[128] = {};
    const int written = format("Мир", buffer, static_cast<int>(sizeof(buffer)));
    if (written >= 0) {
        std::cout << "greeter_format(\"Мир\") = " << buffer << "\n";
    } else {
        std::cout << "greeter_format: буфер слишком мал\n";
    }

    // Демонстрация обработки ошибки: символа с таким именем нет.
    auto missing = library.symbol<AddFn>("greeter_teleport", &error);
    std::cout << "\nПоиск несуществующего символа greeter_teleport:\n"
              << "  результат = " << (missing ? "найден" : "nullptr") << "\n"
              << "  ошибка   = " << error << "\n";

    // library уничтожится в конце main() и выгрузит библиотеку.
    std::cout << "\nБиблиотека будет выгружена автоматически (деструктор DynamicLibrary).\n";

    return (add(40, 2) == 42 && written > 0 && !missing) ? 0 : 1;
}
