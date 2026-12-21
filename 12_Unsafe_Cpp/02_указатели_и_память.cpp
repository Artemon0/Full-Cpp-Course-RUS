/*
 * ============================================================================
 * Урок 12.2: Указатели, сырая память, placement new, offsetof, container_of
 * ============================================================================
 * «Опасный» C++: работа с памятью напрямую, без помощи контейнеров STL.
 * Всё, что здесь происходит, корректно с точки зрения стандарта (мы аккуратно
 * соблюдаем время жизни объектов и выравнивание), но требует понимания.
 * ============================================================================
 */

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <new>
#include <string>
#include <type_traits>
#include <utility>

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
// 1. Выравнивание и размеры
// ---------------------------------------------------------------------------
struct alignas(16) Vec4 {
    float x = 1.0f;
    float y = 2.0f;
    float z = 3.0f;
    float w = 4.0f;
};

struct Widget {
    int id;
    std::string name;

    Widget(int id_, std::string name_) : id(id_), name(std::move(name_)) {
        std::cout << "    Widget(" << id << ") создан в сырой памяти\n";
    }
    ~Widget() { std::cout << "    ~Widget(" << id << ") вызван явно\n"; }

    void print() const { std::cout << "    Widget: id=" << id << ", name=" << name << '\n'; }
};

// ---------------------------------------------------------------------------
// 2. offsetof и классический container_of
// ---------------------------------------------------------------------------
// В C (ядрах Linux, драйверах) часто хранят узел внутри структуры и получают
// указатель на всю структуру по указателю на поле. Это работает, только если
// тип — standard-layout, а смещение известно (offsetof).
struct IntrusiveNode {
    IntrusiveNode *next = nullptr;
    int value = 0;
};

struct Item {
    int id = 0;
    char name[16] = {};
    IntrusiveNode node;
    double weight = 0.0;
};

static_assert(std::is_standard_layout<Item>::value, "offsetof требует standard-layout");

constexpr std::size_t kNodeOffset = offsetof(Item, node);

static Item *containerOf(IntrusiveNode *nodePtr) {
    // ОПАСНО: если nodePtr указывает не на поле node внутри Item — будет мусор.
    return reinterpret_cast<Item *>(reinterpret_cast<std::byte *>(nodePtr) - kNodeOffset);
}

int main() {
    setupConsole();
    std::cout << "=== Сырая память и указатели ===\n\n";

    // --- 1. Выравнивание ---
    std::cout << "[1] Выравнивание и sizeof\n";
    std::cout << "  sizeof(Vec4)  = " << sizeof(Vec4) << ", alignof = " << alignof(Vec4) << '\n';
    std::cout << "  sizeof(void*) = " << sizeof(void *) << " байт ("
              << (sizeof(void *) == 8 ? "64-бит" : "32-бит") << ")\n";
    std::cout << "  sizeof(Widget) = " << sizeof(Widget)
              << ", alignof(Widget) = " << alignof(Widget) << '\n';

    // Выравнивание проверяется по адресу: адрес кратен alignof.
    alignas(64) int alignedArray[4] = {1, 2, 3, 4};
    const auto address = reinterpret_cast<std::uintptr_t>(alignedArray);
    std::cout << "  alignas(64) массив: адрес % 64 = " << (address % 64)
              << " (должно быть 0)\n\n";

    // --- 2. Placement new: конструируем объект в готовом буфере ---
    std::cout << "[2] Placement new и явный вызов деструктора\n";
    alignas(Widget) unsigned char storage[sizeof(Widget)];

    // placement new не выделяет память, а вызывает конструктор по адресу storage.
    Widget *widget = new (storage) Widget(42, "Объект в стеке");

    // После placement new адрес можно получить и из storage. std::launder
    // (C++17) подсказывает компилятору, что по этому адресу появился новый объект.
    Widget *sameWidget = std::launder(reinterpret_cast<Widget *>(storage));
    std::cout << "  widget == launder(storage): " << (widget == sameWidget ? "да" : "нет") << '\n';
    widget->print();

    // Деструктор при placement new НЕ вызывается автоматически — зовём вручную.
    widget->~Widget();
    std::cout << "  (буфер в стеке освобождается сам при выходе из main)\n\n";

    // --- 3. offsetof и container_of ---
    std::cout << "[3] offsetof и container_of\n";
    Item item;
    item.id = 7;
    std::strcpy(item.name, "Меч");
    item.node.value = 777;
    item.weight = 3.5;

    IntrusiveNode *nodePtr = &item.node;
    Item *recovered = containerOf(nodePtr);
    std::cout << "  offsetof(Item, node) = " << kNodeOffset << " байт\n";
    std::cout << "  из указателя на node восстановлен Item: id=" << recovered->id
              << ", name=" << recovered->name << ", node.value=" << recovered->node.value
              << ", weight=" << recovered->weight << '\n';
    std::cout << "  &item == recovered: " << (&item == recovered ? "да" : "нет") << '\n';
    std::cout << "  ⚠ container_of корректен только для реального поля node!\n\n";

    // --- 4. reinterpret_cast туда и обратно ---
    std::cout << "[4] reinterpret_cast через uintptr_t\n";
    const auto rawAddress = reinterpret_cast<std::uintptr_t>(recovered);
    auto *back = reinterpret_cast<Item *>(rawAddress);
    std::cout << "  адрес Item: 0x" << std::hex << rawAddress << std::dec << '\n';
    std::cout << "  обратное приведение вернуло тот же объект: "
              << (back == &item ? "да" : "нет") << "\n\n";

    // --- 5. Тривиальное копирование через memcpy ---
    struct Point {
        int x;
        int y;
    };
    static_assert(std::is_trivially_copyable<Point>::value, "Point должен быть trivially copyable");
    Point p1{3, 4};
    Point p2{};
    std::memcpy(&p2, &p1, sizeof(Point));
    std::cout << "[5] memcpy для trivially copyable: Point{" << p2.x << ", " << p2.y << "}\n";
    std::cout << "  ⚠ memcpy для std::string/классов с ресурсами — двойное освобождение!\n\n";

    // --- 6. Опасный reinterpret_cast указателя на невыровненную память ---
    std::cout << "[6] Невыровненный доступ\n";
    unsigned char bytes[8] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88};
    // НЕЛЬЗЯ: auto* p = reinterpret_cast<std::uint32_t*>(bytes + 1); *p; // UB!
    // На x86 обычно «работает» (медленнее), на ARM может упасть (SIGBUS).
    // Безопасно — memcpy:
    std::uint32_t value = 0;
    std::memcpy(&value, bytes + 1, sizeof(value));
    std::cout << "  memcpy из bytes+1: 0x" << std::hex << value << std::dec
              << " (безопасно и без UB)\n";

    std::cout << "\nГлавное правило: если используешь сырую память —\n"
              << "следи за временем жизни, выравниванием и размером буфера.\n";
    return 0;
}
