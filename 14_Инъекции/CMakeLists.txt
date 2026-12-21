cmake_minimum_required(VERSION 3.20)
project(cpp_course_injection_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Учебная цель, в которую мы внедряем библиотеку (только она и только как child).
add_executable(lab_target lab_target.cpp)

# Учебная библиотека-плагин, которая пишет marker-файл при загрузке.
add_library(lab_plugin SHARED lab_plugin.cpp)
set_target_properties(lab_plugin PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

# Учебный инжектор: по умолчанию сам запускает lab_target и внедряет
# lab_plugin; также умеет --pid/--process и разные --method.
set(INJECTOR_SOURCES
    lab_injector.cpp
    injection_methods.h
)
if(WIN32)
    list(APPEND INJECTOR_SOURCES manual_map.cpp manual_map.h)
endif()

add_executable(lab_injector ${INJECTOR_SOURCES})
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
    if(WIN32)
        # На Windows проверяем каждый способ внедрения в подконтрольный дочерний
        # процесс: классический remote thread, NtCreateThreadEx, APC, Early Bird,
        # перехват потока и manual map.
        foreach(method loadlibrary ntcreatethreadex apc earlybird threadhijack manualmap)
            add_test(NAME injection_lab_${method} COMMAND lab_injector --method ${method})
            set_tests_properties(injection_lab_${method} PROPERTIES TIMEOUT 30)
        endforeach()
    else()
        # POSIX: LD_PRELOAD / DYLD_INSERT_LIBRARIES (подключение загрузчиком).
        add_test(NAME injection_lab COMMAND lab_injector --method ld_preload)
        set_tests_properties(injection_lab PROPERTIES TIMEOUT 30)
    endif()
endif()
