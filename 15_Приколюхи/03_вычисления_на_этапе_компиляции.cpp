/*
 * ============================================================================
 * Урок 15.3: Вычисления на этапе компиляции (constexpr / шаблоны)
 * ============================================================================
 * C++ умеет считать во время компиляции: факториалы, простые числа, хеши строк,
 * таблицы. Результат попадает в бинарник готовым — в рантайме нет вычислений.
 * ============================================================================
 */

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string_view>
#include <type_traits>

#ifdef _WIN32
#  include <windows.h>
#endif

static void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

// --- constexpr-функции (C++14+: локальные переменные и циклы разрешены) ---
constexpr long long factorial(int n) {
    long long result = 1;
    for (int i = 2; i <= n; ++i) {
        result *= i;
    }
    return result;
}

constexpr long long fibonacci(int n) {
    if (n <= 1) return n;
    long long a = 0, b = 1;
    for (int i = 2; i <= n; ++i) {
        const long long next = a + b;
        a = b;
        b = next;
    }
    return b;
}

constexpr bool isPrime(int n) {
    if (n < 2) return false;
    for (int d = 2; d * d <= n; ++d) {
        if (n % d == 0) return false;
    }
    return true;
}

// FNV-1a — простой хеш строки, считается на этапе компиляции.
constexpr std::uint64_t fnv1a(std::string_view text) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (char ch : text) {
        hash ^= static_cast<unsigned char>(ch);
        hash *= 1099511628211ULL;
    }
    return hash;
}

// Таблица первых 25 простых чисел — целиком вычисляется компилятором.
constexpr std::array<int, 25> makeFirstPrimes() {
    std::array<int, 25> primes{};
    int count = 0;
    for (int value = 2; count < 25; ++value) {
        if (isPrime(value)) {
            primes[static_cast<std::size_t>(count)] = value;
            ++count;
        }
    }
    return primes;
}

constexpr auto kPrimes = makeFirstPrimes();

// static_assert проверяет вычисления ещё при компиляции.
static_assert(factorial(0) == 1, "0! == 1");
static_assert(factorial(10) == 3628800, "10! == 3628800");
static_assert(fibonacci(20) == 6765, "F(20) == 6765");
static_assert(isPrime(97) && !isPrime(100), "проверка простых чисел");
static_assert(kPrimes[0] == 2 && kPrimes[24] == 97, "25-е простое число равно 97");
static_assert(sizeof(kPrimes) / sizeof(kPrimes[0]) == 25, "размер таблицы");

// --- Шаблонное метапрограммирование (классика до constexpr) ---
template <int N>
struct Factorial {
    static constexpr long long value = N * Factorial<N - 1>::value;
};

template <>
struct Factorial<0> {
    static constexpr long long value = 1;
};

static_assert(Factorial<10>::value == 3628800, "шаблонный факториал");

// --- if constexpr (C++17): ветвление на этапе компиляции ---
template <typename T>
std::string describeType(T) {
    if constexpr (std::is_integral_v<T>) {
        return "целочисленный тип";
    } else if constexpr (std::is_floating_point_v<T>) {
        return "тип с плавающей точкой";
    } else {
        return "другой тип";
    }
}

int main() {
    setupConsole();
    std::cout << "=== Вычисления на этапе компиляции ===\n\n";

    std::cout << "factorial(10) = " << factorial(10) << " (вычислено компилятором)\n";
    std::cout << "fibonacci(20) = " << fibonacci(20) << "\n";
    std::cout << "Factorial<10>::value = " << Factorial<10>::value << "\n\n";

    std::cout << "Первые 25 простых чисел (таблица в бинарнике):\n  ";
    for (std::size_t i = 0; i < kPrimes.size(); ++i) {
        std::cout << kPrimes[i] << (i + 1 == kPrimes.size() ? "\n" : " ");
    }

    constexpr std::uint64_t compileTimeHash = fnv1a("Полный курс C++");
    const std::uint64_t runtimeHash = fnv1a("Полный курс C++");
    std::cout << "\nFNV-1a(\"Полный курс C++\"):\n"
              << "  constexpr: " << compileTimeHash << "\n"
              << "  runtime:   " << runtimeHash << "\n"
              << "  совпадает: " << (compileTimeHash == runtimeHash ? "да" : "нет") << "\n\n";

    std::cout << "describeType(42)      -> " << describeType(42) << "\n";
    std::cout << "describeType(3.14)    -> " << describeType(3.14) << "\n";
    std::cout << "describeType(\"text\")  -> " << describeType("text") << "\n";

    std::cout << "\nПопробуйте: constexpr-сортировка массива (std::sort в C++20),\n"
              << "парсер чисел/строк на этапе компиляции, генерация таблиц CRC.\n";

    return (compileTimeHash == runtimeHash && kPrimes[24] == 97) ? 0 : 1;
}
