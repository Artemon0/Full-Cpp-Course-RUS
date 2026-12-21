cmake_minimum_required(VERSION 3.20)
project(cpp_course_unsafe LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(unsafe_01_ub 01_undefined_behavior.cpp)
add_executable(unsafe_02_memory 02_pointers_and_memory.cpp)
add_executable(unsafe_03_overflow 03_buffer_overflow.cpp)
add_executable(unsafe_04_bits 04_bits_and_type_punning.cpp)

foreach(target unsafe_01_ub unsafe_02_memory unsafe_03_overflow unsafe_04_bits)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endforeach()

# Для урока про переполнение буфера: демонстрация намеренно содержит
# запись за пределы массива внутри собственной структуры.
# Флаги -Wno-stringop-overflow/-Wno-array-bounds поддерживаются GCC;
# у Clang первый флаг неизвестен и даёт -Wunknown-warning-option.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(unsafe_03_overflow PRIVATE -Wno-stringop-overflow -Wno-array-bounds)
endif()

if(BUILD_TESTING)
    add_test(NAME unsafe_02_memory COMMAND unsafe_02_memory)
    add_test(NAME unsafe_03_overflow COMMAND unsafe_03_overflow)
    add_test(NAME unsafe_04_bits COMMAND unsafe_04_bits)
endif()
