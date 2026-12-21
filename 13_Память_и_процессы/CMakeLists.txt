cmake_minimum_required(VERSION 3.16)
project(cpp_course_process_memory LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(process_memory STATIC process_memory.cpp process_memory.h)
if(WIN32)
    target_link_libraries(process_memory PUBLIC psapi)
endif()

add_executable(game_target game_target.cpp)
if(WIN32)
    target_compile_definitions(game_target PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

add_executable(trainer trainer.cpp)
target_link_libraries(trainer PRIVATE process_memory)
if(WIN32)
    target_compile_definitions(trainer PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

if(BUILD_TESTING AND NOT APPLE)
    # На macOS чтение чужой/своей памяти через Mach API в учебном модуле не
    # реализовано, поэтому самотест запускаем только на Windows и Linux.
    add_test(NAME memory_trainer_self_test COMMAND trainer --demo)
endif()
