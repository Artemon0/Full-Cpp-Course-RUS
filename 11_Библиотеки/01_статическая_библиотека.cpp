/*
 * ============================================================================
 * Урок 11.1: Статическая библиотека (.a / .lib)
 * ============================================================================
 * mathlib собрана как STATIC-библиотека и слинкована с этой программой.
 * В готовом исполняемом файле уже лежит код mathlib — отдельный файл
 * библиотеки при запуске не нужен.
 *
 * Сборка через CMake: см. 11_Библиотеки/CMakeLists.txt
 * Вручную (GCC/Clang):
 *   g++ -c mathlib/mathlib.cpp -o mathlib.o
 *   ar rcs libmathlib.a mathlib.o
 *   g++ 01_статическая_библиотека.cpp -Imathlib -L. -lmathlib -o static_demo
 * ============================================================================
 */

#include "mathlib.h"

#include <iostream>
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

int main() {
    setupConsole();

    std::cout << "=== Статическая библиотека mathlib ===\n\n";

    const std::vector<double> scores = {5.0, 4.5, 4.0, 5.0, 3.5};
    std::cout << "add(40, 2)        = " << mathlib::add(40, 2) << '\n';
    std::cout << "multiply(6, 7)    = " << mathlib::multiply(6, 7) << '\n';
    std::cout << "factorial(10)     = " << mathlib::factorial(10) << '\n';
    std::cout << "gcd(1071, 462)    = " << mathlib::gcd(1071, 462) << '\n';
    std::cout << "isPrime(97)       = " << (mathlib::isPrime(97) ? "да" : "нет") << '\n';
    std::cout << "average(scores)   = " << mathlib::average(scores) << '\n';

    std::cout << "\nПроверка: код mathlib уже внутри исполняемого файла.\n";
    std::cout << "Удалите libmathlib.a после сборки — программа продолжит работать.\n";

    // Проверки для автотестов
    const bool ok = mathlib::add(40, 2) == 42 && mathlib::multiply(6, 7) == 42 &&
                    mathlib::factorial(10) == 3628800 && mathlib::gcd(1071, 462) == 21 &&
                    mathlib::isPrime(97) && mathlib::average(scores) == 4.4;
    return ok ? 0 : 1;
}
