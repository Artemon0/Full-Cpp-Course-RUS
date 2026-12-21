cmake_minimum_required(VERSION 3.20)
project(FullCppCourse VERSION 2.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

option(CPP_COURSE_BUILD_QT "Собирать примеры Qt (если найден Qt6)" ON)
option(CPP_COURSE_BUILD_LIBRARIES "Собирать раздел 11_Библиотеки" ON)
option(CPP_COURSE_BUILD_UNSAFE "Собирать раздел 12_Unsafe_Cpp" ON)
option(CPP_COURSE_BUILD_PROCESS_MEMORY "Собирать раздел 13_Память_и_процессы" ON)
option(CPP_COURSE_BUILD_INJECTION "Собирать раздел 14_Инъекции" ON)
option(CPP_COURSE_BUILD_FUN "Собирать раздел 15_Приколюхи" ON)
option(CPP_COURSE_BUILD_CHEATS "Собирать раздел 16_Читы" ON)

message(STATUS "==========================================================")
message(STATUS "  Полный курс C++ — версия ${PROJECT_VERSION}")
message(STATUS "  Компилятор: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "  Система:    ${CMAKE_SYSTEM_NAME}")
message(STATUS "==========================================================")

# Небольшая хитрость: бинарные каталоги CMake для новых разделов заданы
# ASCII-именами (build_modules/...), потому что некоторые утилиты MinGW
# (например, ассемблер as) на Windows не умеют писать файлы по путям
# с кириллицей. Исходники при этом могут лежать в папках с русскими именами.
if(CPP_COURSE_BUILD_QT)
    add_subdirectory("10_Qt" "build_modules/10_qt")
endif()
if(CPP_COURSE_BUILD_LIBRARIES)
    add_subdirectory("11_Библиотеки" "build_modules/11_libraries")
endif()
if(CPP_COURSE_BUILD_UNSAFE)
    add_subdirectory("12_Unsafe_Cpp" "build_modules/12_unsafe_cpp")
endif()
if(CPP_COURSE_BUILD_PROCESS_MEMORY)
    add_subdirectory("13_Память_и_процессы" "build_modules/13_process_memory")
endif()
if(CPP_COURSE_BUILD_INJECTION)
    add_subdirectory("14_Инъекции" "build_modules/14_injection")
endif()
if(CPP_COURSE_BUILD_FUN)
    add_subdirectory("15_Приколюхи" "build_modules/15_fun")
endif()
if(CPP_COURSE_BUILD_CHEATS)
    add_subdirectory("16_Читы" "build_modules/16_cheats")
endif()
