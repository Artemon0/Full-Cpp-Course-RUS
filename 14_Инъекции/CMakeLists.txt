cmake_minimum_required(VERSION 3.16)
project(cpp_course_injection_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Учебная цель, в которую мы внедряем библиотеку (только она и только как child).
add_executable(lab_target lab_target.cpp)

# Учебная библиотека-плагин, которая пишет marker-файл при загрузке.
add_library(lab_plugin SHARED lab_plugin.cpp)
set_target_properties(lab_plugin PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

# Учебный инжектор. Работает ТОЛЬКО с lab_target, запущенным им же самим.
add_executable(lab_injector lab_injector.cpp)
target_compile_definitions(lab_injector PRIVATE
    LAB_TARGET_FILENAME="$<TARGET_FILE_NAME:lab_target>"
    LAB_PLUGIN_FILENAME="$<TARGET_FILE_NAME:lab_plugin>"
)
add_dependencies(lab_injector lab_target lab_plugin)

if(WIN32)
    target_compile_definitions(lab_injector PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_compile_definitions(lab_target PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

if(BUILD_TESTING)
    add_test(NAME injection_lab COMMAND lab_injector)
    set_tests_properties(injection_lab PROPERTIES TIMEOUT 30)
endif()
