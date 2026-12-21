/*
 * ============================================================================
 * Урок 12.1: Undefined Behavior (неопределённое поведение)
 * ============================================================================
 * UB — это ситуации, для которых стандарт C++ НЕ гарантирует никакого
 * результата. Компилятор вправе считать, что UB не случается, и оптимизировать
 * код исходя из этого — вплоть до полного удаления «лишних» проверок.
 *
 * Здесь МЫ НЕ запускаем UB-примеры (иначе программа могла бы упасть или
 * вывести мусор). Вместо этого показаны типичные ловушки и безопасные аналоги.
 * ============================================================================
 */

#include <climits>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <stdexcept>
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

// ---------------------------------------------------------------------------
// 1. Знаковое переполнение (signed integer overflow)
// ---------------------------------------------------------------------------
// int x = INT_MAX; int y = x + 1;   // UB! Компилятор может решить, что x+1 > x
//                                   // всегда, и выкинуть проверку "if (x + 1 < x)".
// Безопасный вариант — проверить границы ДО сложения.
static bool safeAddInt(int a, int b, int &result) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_add_overflow(a, b, &result) == 0;
#else
    if ((b > 0 && a > INT_MAX - b) || (b < 0 && a < INT_MIN - b)) {
        return false;
    }
    result = a + b;
    return true;
#endif
}

// ---------------------------------------------------------------------------
// 2. Сдвиги (shifts)
// ---------------------------------------------------------------------------
// 1 << 32 или 1 << -1 — UB; 1 << 31 для int — UB (знаковое переполнение).
// Безопасно использовать беззнаковые типы: 1u << 31.
static std::uint32_t safeBit(int index) {
    if (index < 0 || index >= 32) {
        return 0;
    }
    return std::uint32_t{1} << index;
}

// ---------------------------------------------------------------------------
// 3. Strict aliasing (строгое следование типам)
// ---------------------------------------------------------------------------
// float f = 1.0f; uint32_t bits = *reinterpret_cast<uint32_t*>(&f); // UB!
// Компилятор считает, что указатели на разные типы не ссылаются на одну память.
// Безопасный способ — std::memcpy (компилятор превращает его в одну инструкцию).
static std::uint32_t floatToBits(float value) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

int main() {
    setupConsole();

    std::cout << "=== Undefined Behavior: ловушки и безопасные аналоги ===\n\n";

    // --- 1. Переполнение ---
    std::cout << "[1] Знаковое переполнение\n";
    int sum = 0;
    if (safeAddInt(INT_MAX, 1, sum)) {
        std::cout << "  INT_MAX + 1 = " << sum << '\n';
    } else {
        std::cout << "  INT_MAX + 1: переполнение обнаружено, операция отклонена\n";
    }
    if (safeAddInt(40, 2, sum)) {
        std::cout << "  40 + 2 = " << sum << " (безопасно)\n";
    }
    std::cout << "  Беззнаковое переполнение определено стандартом:\n";
    const std::uint32_t u = std::numeric_limits<std::uint32_t>::max();
    std::cout << "  UINT32_MAX + 1 = " << (u + 1) << " (0 — это нормально)\n\n";

    // --- 2. Сдвиги ---
    std::cout << "[2] Сдвиги\n";
    std::cout << "  1u << 4  = " << safeBit(4) << '\n';
    std::cout << "  1u << 40 = " << safeBit(40) << " (защита от UB)\n\n";

    // --- 3. Неинициализированные переменные ---
    std::cout << "[3] Неинициализированная память\n";
    // int x; std::cout << x;          // UB: чтение неинициализированной переменной
    // int* p = new int; std::cout << *p; // UB: *p не инициализировано
    std::vector<int> zeroes(5);        // value-initialization -> все нули
    std::cout << "  std::vector<int>(5) содержит:";
    for (int v : zeroes) std::cout << ' ' << v;
    std::cout << " (всегда нули)\n\n";

    // --- 4. Выход за границы массива ---
    std::cout << "[4] Выход за границы массива\n";
    std::vector<int> data = {10, 20, 30};
    try {
        std::cout << "  data.at(10) = " << data.at(10) << '\n';
    } catch (const std::out_of_range &e) {
        std::cout << "  data.at(10): поймано исключение out_of_range — "
                     "безопасно, но медленнее\n";
    }
    // data[10] — UB: проверки нет, можно прочитать чужую память или упасть.
    std::cout << "  data[10] скомпилируется, но это UB (без проверки границ)\n\n";

    // --- 5. Strict aliasing ---
    std::cout << "[5] Type punning через memcpy\n";
    const float pi = 3.14159265f;
    const std::uint32_t bits = floatToBits(pi);
    float restored = 0.0f;
    std::memcpy(&restored, &bits, sizeof(restored));
    std::cout << "  float pi -> uint32_t: 0x" << std::hex << bits << std::dec << '\n';
    std::cout << "  обратно -> float: " << restored << '\n';
    // *reinterpret_cast<uint32_t*>(&pi) — UB и нарушение strict aliasing.
    std::cout << "  reinterpret_cast<uint32_t*>(&pi) — UB (нарушение strict aliasing)\n\n";

    // --- 6. Sequence points ---
    std::cout << "[6] Несколько изменений переменной в одном выражении\n";
    // i = i++ + ++i;  // UB: порядок вычислений не определён
    // std::cout << i++ << i++; // UB (до C++17 в некоторых случаях)
    int i = 5;
    const int a = i++;
    const int b = ++i;
    std::cout << "  i=5; a=i++ (a=" << a << "), b=++i (b=" << b << "), i=" << i
              << " — определено\n\n";

    std::cout << "Другие классические UB (не запускаем):\n"
              << "  * разыменование nullptr и висячего указателя (use-after-free)\n"
              << "  * двойное delete / delete не того типа\n"
              << "  * гонка данных (data race) без std::atomic / мьютекса\n"
              << "  * деление на ноль для целых чисел\n"
              << "  * возврат ссылки на локальную переменную\n\n";

    std::cout << "Совет: собирайте с -fsanitize=address,undefined (GCC/Clang)\n"
              << "или включайте /fsanitize=address в MSVC — санитайзеры ловят UB.\n";

    return 0;
}
