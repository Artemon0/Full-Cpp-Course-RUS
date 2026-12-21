/*
 * ============================================================================
 * Урок 15.2: Арена-аллокатор (bump allocator) на сырой памяти
 * ============================================================================
 * Выделяем один большой выровненный буфер и раздаём из него память простым
 * сдвигом указателя. Никаких new/delete и malloc на каждую сущность:
 *   - O(1) выделение;
 *   - отличная локальность данных;
 *   - освобождение только целиком (reset) — идеально для кадра игры,
 *     парсинга пакета, временных объектов.
 *
 * Объекты создаются через placement new, деструкторы вызываются вручную
 * (в демо мы используем простые типы без ресурсов).
 * ============================================================================
 */

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <new>
#include <string>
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

class Arena {
public:
    explicit Arena(std::byte *buffer, std::size_t capacity)
        : buffer_(buffer), capacity_(capacity) {}

    template <typename T, typename... Args>
    T *create(Args &&...args) {
        const std::size_t aligned = alignUp(offset_, alignof(T));
        if (aligned + sizeof(T) > capacity_) {
            throw std::bad_alloc();
        }
        void *place = buffer_ + aligned;
        offset_ = aligned + sizeof(T);
        ++allocationCount_;
        // placement new: вызывает конструктор T в заранее выделенной памяти.
        return new (place) T(std::forward<Args>(args)...);
    }

    template <typename T>
    void destroy(T *object) {
        object->~T();
    }

    void reset() {
        offset_ = 0;
        allocationCount_ = 0;
    }

    std::size_t used() const { return offset_; }
    std::size_t capacity() const { return capacity_; }
    std::size_t allocations() const { return allocationCount_; }

private:
    static std::size_t alignUp(std::size_t value, std::size_t alignment) {
        return (value + alignment - 1) & ~(alignment - 1);
    }

    std::byte *buffer_ = nullptr;
    std::size_t capacity_ = 0;
    std::size_t offset_ = 0;
    std::size_t allocationCount_ = 0;
};

struct Vec3 {
    float x;
    float y;
    float z;
};

struct Monster {
    int id;
    int hp;
    double damage;
};

static void printVec(const char *label, const Vec3 *v) {
    std::cout << "  " << label << " " << static_cast<const void *>(v) << ": {" << v->x << ", "
              << v->y << ", " << v->z << "}\n";
}

int main() {
    setupConsole();
    std::cout << "=== Арена-аллокатор ===\n\n";

    alignas(std::max_align_t) static std::byte storage[256];
    Arena arena(storage, sizeof(storage));

    Vec3 *position = arena.create<Vec3>(Vec3{1.0f, 2.0f, 3.0f});
    int *score = arena.create<int>(1337);
    Monster *boss = arena.create<Monster>(Monster{1, 5000, 42.5});

    std::cout << "Выделено " << arena.allocations() << " объекта(ов), занято " << arena.used()
              << " из " << arena.capacity() << " байт:\n";
    printVec("position", position);
    std::cout << "  score     " << static_cast<const void *>(score) << ": " << *score << "\n";
    std::cout << "  boss      " << static_cast<const void *>(boss) << ": {id=" << boss->id
              << ", hp=" << boss->hp << ", damage=" << boss->damage << "}\n";

    const auto positionAddress = reinterpret_cast<std::uintptr_t>(position);
    std::cout << "  выравнивание Vec3 (адрес % 4) = " << (positionAddress % alignof(Vec3))
              << " (0 — корректно)\n\n";

    // Демонстрация переполнения арены: создаём объекты, пока не кончится место.
    int created = 0;
    try {
        while (true) {
            arena.create<Monster>(Monster{created, 100, 1.0});
            ++created;
        }
    } catch (const std::bad_alloc &) {
        std::cout << "Арена заполнена после ещё " << created << " объектов — пойман std::bad_alloc\n";
    }
    std::cout << "Использовано памяти: " << arena.used() << " / " << arena.capacity() << " байт\n\n";

    // Освобождаем всё разом: деструкторы простых типов можно не вызывать.
    arena.reset();
    std::cout << "После reset(): занято " << arena.used() << " байт, выделений "
              << arena.allocations() << "\n";

    Vec3 *reused = arena.create<Vec3>(Vec3{9.0f, 8.0f, 7.0f});
    std::cout << "Новый объект после reset() лежит по тому же адресу: "
              << (static_cast<const void *>(reused) == static_cast<const void *>(storage) ? "да" : "нет")
              << "\n";

    std::cout << "\nИдея: в игре можно каждый кадр делать arena.reset() и заново\n"
              << "размещать временные объекты — без фрагментации и лишних аллокаций.\n";
    return 0;
}
