/*
 * ============================================================================
 * Раздел 13: Кроссплатформенная работа с памятью другого процесса
 * ============================================================================
 * Windows: OpenProcess + ReadProcessMemory / WriteProcessMemory / VirtualQueryEx
 * Linux:   /proc/<pid>/mem + /proc/<pid>/maps
 * macOS:   в учебных целях не реализовано (нужны Mach API и entitlements)
 *
 * ⚠️ Класс предназначен ТОЛЬКО для собственных процессов и одиночных
 * офлайн-игр. В open() встроен запрет на известные многопользовательские
 * игры (CS2, CS:GO, Dota 2, Valorant и др.).
 * ============================================================================
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct MemoryRegion {
    std::uintptr_t start = 0;
    std::uintptr_t end = 0;
    bool readable = false;
    bool writable = false;
    bool executable = false;
    std::string name;
};

enum class AccessMode {
    ReadOnly,
    ReadWrite
};

class ProcessMemory {
public:
    ProcessMemory() = default;
    ~ProcessMemory();

    ProcessMemory(const ProcessMemory &) = delete;
    ProcessMemory &operator=(const ProcessMemory &) = delete;

    // Открыть процесс. Возвращает false и заполняет error при неудаче.
    bool open(std::uint32_t pid, AccessMode mode, std::string *error = nullptr);
    void close();
    bool isOpen() const;
    std::uint32_t pid() const { return pid_; }

    bool read(std::uintptr_t address, void *buffer, std::size_t size,
              std::string *error = nullptr) const;
    bool write(std::uintptr_t address, const void *buffer, std::size_t size,
               std::string *error = nullptr) const;

    // Список отображённых регионов памяти процесса (читаемые/записываемые/исполняемые).
    std::vector<MemoryRegion> regions(std::string *error = nullptr) const;

    template <typename T>
    bool readValue(std::uintptr_t address, T &value, std::string *error = nullptr) const {
        return read(address, &value, sizeof(T), error);
    }

    template <typename T>
    bool writeValue(std::uintptr_t address, const T &value, std::string *error = nullptr) const {
        return write(address, &value, sizeof(T), error);
    }

    // Вспомогательные функции
    static std::uint32_t selfPid();
    static std::string processName(std::uint32_t pid);
    static bool isBlockedProcess(const std::string &name);

private:
    std::uint32_t pid_ = 0;
    bool writable_ = false;

#ifdef _WIN32
    void *handle_ = nullptr;
#elif defined(__linux__)
    int fd_ = -1;
#endif
};
