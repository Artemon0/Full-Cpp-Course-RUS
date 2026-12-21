/*
 * ============================================================================
 * Раздел 14: Учебный плагин lab_plugin (загружается в lab_target)
 * ============================================================================
 * При загрузке библиотеки (static-конструктор) плагин записывает marker-файл,
 * путь к которому передан в переменной окружения LAB_PLUGIN_MARKER.
 * Это доказывает, что код библиотеки реально выполнился внутри процесса-цели.
 *
 * ⚠️ Только для учебной лаборатории! Не используйте для внедрения в чужие
 *    или многопользовательские процессы.
 * ============================================================================
 */

#include <cstdint>
#include <cstdio>
#include <cstdlib>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#else
#  include <unistd.h>
#endif

#ifdef _WIN32
#  define LAB_PLUGIN_API __declspec(dllexport)
#else
#  define LAB_PLUGIN_API __attribute__((visibility("default")))
#endif

namespace {

unsigned long currentPid() {
#ifdef _WIN32
    return static_cast<unsigned long>(GetCurrentProcessId());
#else
    return static_cast<unsigned long>(getpid());
#endif
}

void writeMarker(const char *reason) {
    const char *markerPath = std::getenv("LAB_PLUGIN_MARKER");
    if (!markerPath || !*markerPath) {
        markerPath = "lab_plugin_marker.txt";
    }

    char text[256];
    const int length = std::snprintf(
        text, sizeof(text),
        "loaded pid=%lu reason=%s\n", currentPid(), reason ? reason : "unknown");
    if (length <= 0) {
        return;
    }

#ifdef _WIN32
    // В DllMain/статическом конструкторе безопаснее использовать простые
    // Win32-вызовы без iostream и сложной инициализации CRT.
    HANDLE file = CreateFileA(markerPath, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(file, text, static_cast<DWORD>(length), &written, nullptr);
        CloseHandle(file);
    }
#else
    FILE *file = std::fopen(markerPath, "w");
    if (file) {
        std::fputs(text, file);
        std::fclose(file);
    }
#endif
}

// Глобальный объект: его конструктор выполняется загрузчиком при загрузке
// библиотеки (LoadLibrary / dlopen / LD_PRELOAD).
struct AutoMarker {
    AutoMarker() { writeMarker("static_constructor"); }
};

AutoMarker g_autoMarker;

}  // namespace

extern "C" {

// Экспортируемые функции — проверка, что мы можем найти символы плагина.
LAB_PLUGIN_API int lab_plugin_magic(void) {
    return 0x1337;
}

LAB_PLUGIN_API const char *lab_plugin_message(void) {
    return "Привет из lab_plugin!";
}

}  // extern "C"
