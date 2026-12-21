/*
 * ============================================================================
 * Раздел 11: Библиотеки — интерфейс динамической библиотеки greeter
 * ============================================================================
 * ВАЖНО: интерфейс для динамической загрузки объявлен как extern "C".
 *
 * Почему extern "C"?
 *   C++ компилятор «манглит» имена функций (кодирует типы параметров),
 *   имена получаются разными у GCC, Clang и MSVC. С extern "C" имя символа
 *   остаётся ровно таким, как написано в коде (greeter_add), поэтому
 *   dlsym / GetProcAddress находят его без знания ABI компилятора.
 * ============================================================================
 */

#pragma once

#ifdef _WIN32
#  ifdef GREETER_BUILD
#    define GREETER_API __declspec(dllexport)
#  else
#    define GREETER_API __declspec(dllimport)
#  endif
#else
#  if defined(__GNUC__) || defined(__clang__)
#    define GREETER_API __attribute__((visibility("default")))
#  else
#    define GREETER_API
#  endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Версия библиотеки (статическая строка, живёт всё время работы программы).
GREETER_API const char *greeter_version(void);

// Простое сложение для проверки вызова функции из загруженной библиотеки.
GREETER_API int greeter_add(int a, int b);

// Формирует приветствие в буфер пользователя.
// Возвращает длину строки (без нуля) или -1, если буфер слишком мал.
GREETER_API int greeter_format(const char *name, char *out, int out_size);

#ifdef __cplusplus
}
#endif
