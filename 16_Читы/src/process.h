#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#ifdef _WIN32

namespace cheat {

// RAII-обёртка над HANDLE процесса Windows: чтение/запись памяти,
// поиск процесса по имени и получение базы загруженного модуля.
class Process {
public:
    Process() = default;
    ~Process();

    Process(const Process &) = delete;
    Process &operator=(const Process &) = delete;

    bool openByName(const std::wstring &exeName, std::string *error = nullptr);
    bool openByPid(std::uint32_t pid, std::string *error = nullptr);
    void close();

    bool isOpen() const { return handle_ != nullptr; }
    std::uint32_t pid() const { return pid_; }

    std::uintptr_t moduleBase(const std::wstring &moduleName,
                              std::string *error = nullptr) const;

    bool readBytes(std::uintptr_t address, void *buffer, std::size_t size) const;
    bool writeBytes(std::uintptr_t address, const void *buffer, std::size_t size) const;

    template <typename T>
    bool read(std::uintptr_t address, T &out) const {
        return readBytes(address, &out, sizeof(T));
    }

    template <typename T>
    bool write(std::uintptr_t address, const T &value) const {
        return writeBytes(address, &value, sizeof(T));
    }

private:
    void *handle_ = nullptr;
    std::uint32_t pid_ = 0;
};

}  // namespace cheat

#endif  // _WIN32
