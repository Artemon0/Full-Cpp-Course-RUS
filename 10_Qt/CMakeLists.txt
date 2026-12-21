cmake_minimum_required(VERSION 3.20)
project(cpp_course_qt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Подсказка для Windows/MSYS2: если g++ лежит в <prefix>/bin, поищем Qt6
# в <prefix>/lib/cmake/Qt6 (например, C:/msys64/mingw64).
if(WIN32)
    get_filename_component(_compiler_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_filename_component(_compiler_prefix "${_compiler_bin}" DIRECTORY)
    if(EXISTS "${_compiler_prefix}/lib/cmake/Qt6")
        list(APPEND CMAKE_PREFIX_PATH "${_compiler_prefix}")
    endif()
endif()

# Ищем Qt6. Если его нет — раздел просто пропускается, остальной курс собирается.
find_package(Qt6 6.2 QUIET COMPONENTS Widgets)

if(NOT Qt6_FOUND)
    message(STATUS "==========================================================")
    message(STATUS "Qt6 (компонент Widgets) не найден — примеры 10_Qt пропущены.")
    message(STATUS "Как установить Qt6:")
    message(STATUS "  Windows (MSYS2): pacman -S mingw-w64-x86_64-qt6-base")
    message(STATUS "  Ubuntu/Debian:   sudo apt install qt6-base-dev")
    message(STATUS "  macOS (Homebrew): brew install qt")
    message(STATUS "После установки перезапустите CMake.")
    message(STATUS "==========================================================")
    return()
endif()

message(STATUS "Qt6 найден: ${Qt6_VERSION} (${Qt6_DIR})")

# Бинарные каталоги — ASCII (см. примечание в корневом CMakeLists.txt).
add_subdirectory(01_hello_qt 01_hello_qt)
add_subdirectory("02_калькулятор" 02_calculator)
add_subdirectory("03_заметки" 03_notes)

# Дымовые тесты GUI: запускаем приложения без экрана (offscreen) и с автозакрытием.
if(BUILD_TESTING)
    foreach(qt_app qt_hello qt_calculator qt_notes)
        add_test(NAME ${qt_app}_smoke COMMAND ${qt_app})
        set_tests_properties(${qt_app}_smoke PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;CPP_COURSE_AUTOCLOSE_MS=300"
            TIMEOUT 20
        )
    endforeach()
endif()
