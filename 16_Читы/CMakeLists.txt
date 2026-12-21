cmake_minimum_required(VERSION 3.20)
project(cpp_course_external_cheats LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Портативное ядро: JSON-парсер и загрузчик оффсетов a2x/cs2-dumper.
# Собирается на всех платформах, чтобы CI проверял парсер и оффсеты.
# ---------------------------------------------------------------------------
add_library(cheat_core STATIC
    src/json.cpp
    src/cs2_offsets.cpp
)
target_include_directories(cheat_core PUBLIC src)

# Копируем вывод cs2-dumper рядом с будущими бинарниками (ASCII-путь сборки).
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/cs2dumper")
file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/data/cs2dumper/"
     DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/cs2dumper")

# ---------------------------------------------------------------------------
# Самотест ядра — работает везде.
# ---------------------------------------------------------------------------
add_executable(cheat_offsets_selftest src/selftest.cpp)
target_link_libraries(cheat_offsets_selftest PRIVATE cheat_core)
if(BUILD_TESTING)
    add_test(NAME cheat_offsets_selftest COMMAND cheat_offsets_selftest)
    set_tests_properties(cheat_offsets_selftest PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        TIMEOUT 30
    )
endif()

# ---------------------------------------------------------------------------
# Сам внешний чит — только Windows (CS2 / CS:GO Legacy работают на Windows).
# ---------------------------------------------------------------------------
if(WIN32)
    add_executable(external_cheat
        src/main.cpp
        src/process.cpp
        src/cs2_game.cpp
        src/csgo_game.cpp
        src/overlay.cpp
    )
    target_link_libraries(external_cheat PRIVATE cheat_core user32 gdi32 winmm)
    target_compile_definitions(external_cheat PRIVATE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
        _CRT_SECURE_NO_WARNINGS
    )
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(external_cheat PRIVATE -Wall -Wextra)
    endif()
    # Копируем JSON-вывод cs2-dumper рядом с external_cheat.exe.
    add_custom_command(TARGET external_cheat POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/data/cs2dumper"
            "$<TARGET_FILE_DIR:external_cheat>/cs2dumper"
        COMMENT "Копирование вывода a2x/cs2-dumper рядом с external_cheat"
    )
else()
    message(STATUS "16_Читы: external_cheat собирается только на Windows; ядро и тесты — на всех ОС.")
endif()
