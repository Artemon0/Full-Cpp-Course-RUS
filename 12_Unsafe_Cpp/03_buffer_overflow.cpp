/*
 * ============================================================================
 * Урок 12.3: Переполнение буфера (controlled demo)
 * ============================================================================
 * ⚠️ ВНИМАНИЕ!
 * Это УЧЕБНАЯ демонстрация в полностью контролируемых условиях: перезапись
 * происходит внутри ОДНОЙ локальной структуры Packet, без выхода за её
 * пределы, без порчи стека и без влияния на другие объекты.
 *
 * Мы НЕ даём инструкций по эксплуатации чужих программ. Реальное переполнение
 * буфера — основа множества уязвимостей; его использование против чужих
 * систем незаконно. Показываем проблему, чтобы вы понимали, как писать
 * безопасный код и почему возникают уязвимости.
 * ============================================================================
 */

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <iostream>
#include <string_view>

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
// УЯЗВИМАЯ структура: поля лежат подряд в памяти.
// ---------------------------------------------------------------------------
struct Packet {
    char name[8];       // смещение 0..7
    int isAdmin;        // смещение 8..11  <- «флаг администратора»
    int magic;          // смещение 12..15
};

static_assert(offsetof(Packet, name) == 0, "ожидаем name по смещению 0");
static_assert(offsetof(Packet, isAdmin) == 8, "ожидаем isAdmin по смещению 8");
static_assert(offsetof(Packet, magic) == 12, "ожидаем magic по смещению 12");
static_assert(sizeof(Packet) == 16, "ожидаем размер Packet 16 байт");

// Классическая ошибка: копируем сколько передали, не проверяя размер приёмника.
static void unsafeSetName(Packet &packet, const unsigned char *data, std::size_t length) {
    std::memcpy(packet.name, data, length);  // <-- нет проверки length <= sizeof(packet.name)!
}

// ---------------------------------------------------------------------------
// БЕЗОПАСНАЯ версия
// ---------------------------------------------------------------------------
struct SafePacket {
    std::array<char, 8> name{};
    int isAdmin = 0;
    int magic = 0x5AFE;
};

static bool safeSetName(SafePacket &packet, std::string_view name) {
    // Оставляем место под завершающий '\0'.
    if (name.size() >= packet.name.size()) {
        return false;  // отказ: имя слишком длинное
    }
    packet.name.fill('\0');
    std::copy(name.begin(), name.end(), packet.name.begin());
    return true;
}

int main() {
    setupConsole();

    std::cout << "=== Переполнение буфера: контролируемая демонстрация ===\n\n";
    std::cout << "Packet: name[8] @0, isAdmin @8, magic @12, sizeof = " << sizeof(Packet) << "\n\n";

    Packet packet{};
    packet.isAdmin = 0;
    packet.magic = 0x1234;

    // Готовим входные данные: 8 байт имени + 4 байта значения isAdmin = 1.
    // Длина 12 байт > размера name[8], поэтому запись затрогает соседнее поле.
    int adminValue = 1;
    unsigned char payload[8 + sizeof(int)];
    std::memset(payload, 'A', 8);
    std::memcpy(payload + 8, &adminValue, sizeof(adminValue));

    std::cout << "До копирования:\n";
    std::cout << "  isAdmin = " << packet.isAdmin << ", magic = 0x" << std::hex << packet.magic
              << std::dec << "\n";
    std::cout << "  name = \"" << std::string(packet.name, 8) << "\"\n\n";

    // Копируем 12 байт в name[8]. Выход за name[8] попадает ровно в isAdmin,
    // но НЕ выходит за пределы объекта Packet — поэтому программа не падает.
    unsafeSetName(packet, payload, sizeof(payload));

    std::cout << "После unsafeSetName(payload, 12 байт):\n";
    std::cout << "  isAdmin = " << packet.isAdmin
              << "  <-- перезаписано через переполнение name[8]!\n";
    std::cout << "  magic   = 0x" << std::hex << packet.magic << std::dec
              << " (не тронуто, т.к. вышли только на 4 байта)\n\n";

    // В реальной программе так можно перезаписать соседние переменные,
    // сохранённый адрес возврата, указатель и т.д. — вплоть до выполнения
    // чужого кода. Именно поэтому существуют stack canary, ASLR, DEP/NX, CFG.
    std::cout << "В реальном коде переполнение может затереть:\n"
              << "  * соседние переменные и указатели;\n"
              << "  * сохранённый адрес возврата функции (на стеке);\n"
              << "  * служебные поля кучи -> повреждение аллокатора.\n\n";

    // --- Безопасный вариант ---
    std::cout << "Безопасная версия SafePacket:\n";
    SafePacket safe;
    safe.isAdmin = 0;

    const std::string_view longName = "ОченьДлинноеИмя";
    const std::string_view normalName = "Герой";

    if (!safeSetName(safe, longName)) {
        std::cout << "  safeSetName(\"" << longName << "\") отклонено: имя длиннее 7 байт\n";
    }
    if (safeSetName(safe, normalName)) {
        std::cout << "  safeSetName(\"" << normalName << "\") принято: name = \"" << safe.name.data()
                  << "\", isAdmin = " << safe.isAdmin << "\n";
    }

    std::cout << "\nЗащита в реальных проектах:\n"
              << "  * std::array, std::string, std::vector, std::string_view;\n"
              << "  * std::snprintf / memcpy_s с явной проверкой размера;\n"
              << "  * санитайзеры: -fsanitize=address, -D_FORTIFY_SOURCE=2;\n"
              << "  * stack protector (-fstack-protector-strong), ASLR, DEP/NX, CFG;\n"
              << "  * статический анализ и code review.\n";

    return (packet.isAdmin == 1 && safe.isAdmin == 0) ? 0 : 1;
}
