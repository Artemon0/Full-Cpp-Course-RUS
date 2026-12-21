/*
 * ============================================================================
 * Урок 12.4: Биты, endianness, union и type punning
 * ============================================================================
 * Как посмотреть на байты чисел с плавающей точкой, определить порядок байт
 * и почему union/ reinterpret_cast для этого опасны.
 * ============================================================================
 */

#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <string>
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

// Безопасное «переосмысление битов»: memcpy копирует байты без нарушения
// strict aliasing. В C++20 для этого есть std::bit_cast<T>(value).
template <typename To, typename From>
static To bitCopy(const From &source) {
    static_assert(sizeof(To) == sizeof(From), "Размеры типов должны совпадать");
    static_assert(std::is_trivially_copyable<To>::value && std::is_trivially_copyable<From>::value,
                  "Типы должны быть trivially copyable");
    To destination;
    std::memcpy(&destination, &source, sizeof(To));
    return destination;
}

static int popcount32(std::uint32_t value) {
    int count = 0;
    while (value) {
        value &= (value - 1);  // сбрасывает младший установленный бит
        ++count;
    }
    return count;
}

// Битовые поля: порядок расположения в памяти зависит от компилятора/платформы!
struct Flags {
    unsigned int isAlive : 1;
    unsigned int team : 3;
    unsigned int level : 4;
    unsigned int : 0;  // выравнивание до следующего int
    unsigned int armor : 8;
};

int main() {
    setupConsole();
    std::cout << "=== Биты, endianness и type punning ===\n\n";

    // --- 1. Порядок байт (endianness) ---
    const std::uint32_t number = 0x01020304u;
    unsigned char bytes[4];
    std::memcpy(bytes, &number, sizeof(bytes));

    std::cout << "[1] Порядок байт\n";
    std::cout << "  число 0x01020304 в памяти: ";
    for (unsigned char b : bytes) {
        std::cout << std::hex << std::setw(2) << std::setfill('0') << int(b) << ' ';
    }
    std::cout << std::dec << std::setfill(' ') << '\n';
    const bool littleEndian = bytes[0] == 0x04;
    std::cout << "  платформа: " << (littleEndian ? "little-endian" : "big-endian") << '\n';
    std::cout << "  байты в сети (network byte order) всегда big-endian:\n"
              << "  htonl/ntohl на x86 меняют порядок байт.\n\n";

    // --- 2. Биты float ---
    std::cout << "[2] Байты числа с плавающей точкой\n";
    const float value = -13.37f;
    const std::uint32_t bits = bitCopy<std::uint32_t>(value);
    const float restored = bitCopy<float>(bits);
    std::cout << "  float " << value << " -> uint32_t 0x" << std::hex << std::setw(8)
              << std::setfill('0') << bits << std::dec << std::setfill(' ') << '\n';
    std::cout << "  обратно -> " << restored << " (совпадает: " << (restored == value ? "да" : "нет")
              << ")\n";
    std::cout << "  знак=" << ((bits >> 31) & 1u) << ", экспонента=0x" << std::hex
              << ((bits >> 23) & 0xFFu) << std::dec << ", мантисса=0x" << std::hex
              << (bits & 0x7FFFFFu) << std::dec << "\n\n";

    // --- 3. union: работает на практике, но в C++ это UB ---
    std::cout << "[3] union type punning (осторожно: формально UB в C++)\n";
    union Raw {
        std::uint32_t u;
        unsigned char b[4];
    };
    Raw raw;
    raw.u = 0x11223344u;
    std::cout << "  raw.u = 0x11223344, raw.b[0] = 0x" << std::hex << int(raw.b[0]) << std::dec
              << " (на little-endian ожидаем 0x44)\n";
    std::cout << "  В C++ безопаснее memcpy/std::bit_cast; в C union-punning легален.\n\n";

    // --- 4. Битовые поля ---
    std::cout << "[4] Битовые поля\n";
    Flags flags{};
    flags.isAlive = 1;
    flags.team = 5;
    flags.level = 12;
    flags.armor = 200;
    std::cout << "  sizeof(Flags) = " << sizeof(Flags) << " байт\n";
    std::cout << "  isAlive=" << flags.isAlive << ", team=" << flags.team
              << ", level=" << flags.level << ", armor=" << flags.armor << '\n';
    std::cout << "  Раскладка битовых полей — implementation-defined!\n"
              << "  Для сетевых протоколов и файлов используйте явные сдвиги и маски.\n\n";

    // --- 5. Маски и popcount ---
    std::cout << "[5] Маски и количество установленных битов\n";
    const std::uint32_t mask = 0b10110100u;
    std::cout << "  0b10110100: popcount = " << popcount32(mask) << '\n';
    std::cout << "  бит 2 установлен: " << ((mask >> 2) & 1u) << '\n';
    std::cout << "  установить бит 0: " << (mask | 1u) << " (0b10110101)\n";
    std::cout << "  сбросить бит 2:   " << (mask & ~(1u << 2)) << " (0b10110000)\n";
    std::cout << "  (в C++20 есть <bit>: std::popcount, std::countl_zero, std::endian)\n\n";

    // --- 6. Невыровненный доступ через memcpy ---
    std::cout << "[6] Чтение uint32_t из середины массива\n";
    const unsigned char buffer[8] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x00, 0x00, 0x00};
    // НЕЛЬЗЯ: *reinterpret_cast<const std::uint32_t*>(buffer + 1) — адрес не
    // выровнен по 4 байта, это UB (на ARM может быть аппаратное исключение).
    std::uint32_t safeValue = 0;
    std::memcpy(&safeValue, buffer + 1, sizeof(safeValue));
    std::cout << "  memcpy(buffer+1, 4) = 0x" << std::hex << safeValue << std::dec
              << " (безопасно, компилятор генерирует эффективный код)\n";

    return 0;
}
