cmake_minimum_required(VERSION 3.16)
project(cpp_course_fun LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(fun_01_crash_handler 01_обработчик_краша.cpp)
if(UNIX AND NOT APPLE)
    # Чтобы в стеке были имена функций, а не только адреса.
    target_link_options(fun_01_crash_handler PRIVATE -rdynamic)
endif()

add_executable(fun_02_arena 02_арена_аллокатор.cpp)
add_executable(fun_03_constexpr 03_вычисления_на_этапе_компиляции.cpp)
add_executable(fun_04_donut 04_вращающийся_бублик.cpp)

foreach(target fun_01_crash_handler fun_02_arena fun_03_constexpr fun_04_donut)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endforeach()

if(BUILD_TESTING)
    add_test(NAME fun_crash_handler_safe COMMAND fun_01_crash_handler --no-crash)
    add_test(NAME fun_arena COMMAND fun_02_arena)
    add_test(NAME fun_constexpr COMMAND fun_03_constexpr)
    add_test(NAME fun_donut COMMAND fun_04_donut --frames 2 --fps 1000)
endif()
