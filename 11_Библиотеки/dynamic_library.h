/*
 * ============================================================================
 * Раздел 11: Кроссплатформенная обёртка для загрузки динамических библиотек
 * ============================================================================
 * Windows: LoadLibraryA / GetProcAddress / FreeLibrary
 * Linux/macOS: dlopen / dlsym / dlclose (нужна линковка с -ldl, CMAKE_DL_LIBS)
 *
 * RAII: библиотека выгружается в деструкторе, копировать объект нельзя.
 * ============================================================================
 */

#pragma once

#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#else
#  include <dlfcn.h>
#endif

class DynamicLibrary {
public:
    DynamicLibrary() = default;

    explicit DynamicLibrary(const std::string &path, std::string *error = nullptr) {
        open(path, error);
    }

    ~DynamicLibrary() { close(); }

    DynamicLibrary(const DynamicLibrary &) = delete;
    DynamicLibrary &operator=(const DynamicLibrary &) = delete;

    DynamicLibrary(DynamicLibrary &&other) noexcept
        : handle_(other.handle_), path_(std::move(other.path_)) {
        other.handle_ = nullptr;
    }

    DynamicLibrary &operator=(DynamicLibrary &&other) noexcept {
        if (this != &other) {
            close();
            handle_ = std::exchange(other.handle_, nullptr);
            path_ = std::move(other.path_);
        }
        return *this;
    }

    bool open(const std::string &path, std::string *error = nullptr) {
        close();

#ifdef _WIN32
        HMODULE handle = LoadLibraryA(path.c_str());
        if (!handle) {
            if (error) {
                *error = "LoadLibraryA(" + path + ") не удалось: " + formatSystemError(GetLastError());
            }
            return false;
        }
        handle_ = reinterpret_cast<void *>(handle);
#else
        // RTLD_NOW — сразу разрешить все символы (ошибки видны сразу).
        // RTLD_LOCAL — символы библиотеки не попадают в глобальное пространство.
        void *handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!handle) {
            const char *dl_error = dlerror();
            if (error) {
                *error = "dlopen(" + path + ") не удалось: " +
                         (dl_error ? dl_error : "неизвестная ошибка");
            }
            return false;
        }
        handle_ = handle;
#endif

        path_ = path;
        return true;
    }

    void close() {
        if (!handle_) {
            return;
        }
#ifdef _WIN32
        FreeLibrary(reinterpret_cast<HMODULE>(handle_));
#else
        dlclose(handle_);
#endif
        handle_ = nullptr;
        path_.clear();
    }

    bool isOpen() const { return handle_ != nullptr; }
    const std::string &path() const { return path_; }

    // Получение адреса символа с приведением к типу указателя на функцию.
    // Использование: auto fn = lib.symbol<int(*)(int, int)>("greeter_add");
    template <typename Fn>
    Fn symbol(const std::string &name, std::string *error = nullptr) const {
        static_assert(sizeof(Fn) == sizeof(void *),
                      "Ожидается указатель на функцию (размер как у void*)");
        if (!handle_) {
            if (error) *error = "Библиотека не загружена";
            return nullptr;
        }

#ifdef _WIN32
        FARPROC proc = GetProcAddress(reinterpret_cast<HMODULE>(handle_), name.c_str());
        if (!proc) {
            if (error) {
                *error = "Символ '" + name + "' не найден: " + formatSystemError(GetLastError());
            }
            return nullptr;
        }
        return reinterpret_cast<Fn>(proc);
#else
        dlerror();  // сбросить старую ошибку
        void *proc = dlsym(handle_, name.c_str());
        const char *dl_error = dlerror();
        if (dl_error) {
            if (error) *error = "Символ '" + name + "' не найден: " + dl_error;
            return nullptr;
        }
        return reinterpret_cast<Fn>(proc);
#endif
    }

    // Возможные имена файла библиотеки для базового имени (без префикса/суффикса).
    static std::vector<std::string> candidateNames(const std::string &base) {
#ifdef _WIN32
        return {base + ".dll", "lib" + base + ".dll"};
#elif defined(__APPLE__)
        return {"lib" + base + ".dylib", base + ".dylib", "lib" + base + ".so", base + ".so"};
#else
        return {"lib" + base + ".so", base + ".so", "lib" + base + ".so.6"};
#endif
    }

private:
#ifdef _WIN32
    static std::string formatSystemError(unsigned long code) {
        char *buffer = nullptr;
        const unsigned long size = FormatMessageA(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr, code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            reinterpret_cast<char *>(&buffer), 0, nullptr);
        std::string message;
        if (size && buffer) {
            message.assign(buffer, size);
            while (!message.empty() &&
                   (message.back() == '\n' || message.back() == '\r' || message.back() == ' ')) {
                message.pop_back();
            }
        } else {
            message = "код ошибки " + std::to_string(code);
        }
        if (buffer) {
            LocalFree(buffer);
        }
        return message;
    }
#endif

    void *handle_ = nullptr;
    std::string path_;
};
