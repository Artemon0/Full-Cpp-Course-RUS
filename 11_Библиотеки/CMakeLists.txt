cmake_minimum_required(VERSION 3.16)
project(cpp_course_libraries LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS OFF)

# ---------------------------------------------------------------------------
# 1. Статическая библиотека mathlib (.a на Linux/macOS, .lib/.a на Windows)
# ---------------------------------------------------------------------------
add_library(mathlib STATIC
    mathlib/mathlib.cpp
    mathlib/mathlib.h
)
target_include_directories(mathlib PUBLIC mathlib)

# ---------------------------------------------------------------------------
# 2. Динамическая библиотека greeter (.dll / .so / .dylib)
# ---------------------------------------------------------------------------
add_library(greeter SHARED
    greeter/greeter.cpp
    greeter/greeter.h
)
target_include_directories(greeter PUBLIC greeter)
target_compile_definitions(greeter PRIVATE GREETER_BUILD)
set_target_properties(greeter PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

# ---------------------------------------------------------------------------
# 3. Пример статической линковки
# ---------------------------------------------------------------------------
add_executable(01_static_demo 01_статическая_библиотека.cpp)
target_link_libraries(01_static_demo PRIVATE mathlib)

# ---------------------------------------------------------------------------
# 4. Пример загрузки динамической библиотеки во время выполнения
# ---------------------------------------------------------------------------
add_executable(02_dynamic_demo 02_динамическая_библиотека.cpp dynamic_library.h)
target_link_libraries(02_dynamic_demo PRIVATE ${CMAKE_DL_LIBS})
add_dependencies(02_dynamic_demo greeter)

# Копируем собранную библиотеку рядом с исполняемым файлом,
# чтобы пример нашёл её без настройки PATH / LD_LIBRARY_PATH.
add_custom_command(TARGET 02_dynamic_demo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:greeter>"
        "$<TARGET_FILE_DIR:02_dynamic_demo>/$<TARGET_FILE_NAME:greeter>"
    COMMENT "Копирование динамической библиотеки greeter рядом с 02_dynamic_demo"
)

if(BUILD_TESTING)
    add_test(NAME libraries_static_demo COMMAND 01_static_demo)
    add_test(NAME libraries_dynamic_demo COMMAND 02_dynamic_demo)
endif()
