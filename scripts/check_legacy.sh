#!/usr/bin/env bash
# Проверка компиляции классических уроков (разделы 01-09 и игры).
# Запускается в CI на Linux, macOS и Windows (MSYS2), а также локально.
set -euo pipefail

if [ -z "${CXX:-}" ]; then
    if command -v g++ >/dev/null 2>&1; then
        CXX="g++"
    else
        CXX="c++"
    fi
fi
STD="${STD:--std=c++23}"

# В MSYS2 отключаем автоматическую конвертацию POSIX-путей в аргументах:
# иначе пути с кириллицей могут искажаться при вызове нативного g++.
export MSYS2_ARG_CONV_EXCL='*'

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

echo "Compiler: $CXX ($("$CXX" --version | head -n 1))"

FILES=(
    "01_Основы/01_hello_world.cpp"
    "01_Основы/02_переменные.cpp"
    "01_Основы/03_операторы.cpp"
    "01_Основы/04_константы_и_литералы.cpp"
    "02_Управляющие_конструкции/01_if_else.cpp"
    "02_Управляющие_конструкции/02_циклы.cpp"
    "02_Управляющие_конструкции/03_switch.cpp"
    "03_Функции/01_основы_функций.cpp"
    "03_Функции/02_перегрузка_функций.cpp"
    "04_Массивы_и_строки/01_массивы.cpp"
    "04_Массивы_и_строки/02_строки.cpp"
    "05_Указатели_и_ссылки/01_указатели.cpp"
    "05_Указатели_и_ссылки/02_ссылки.cpp"
    "05_Указатели_и_ссылки/03_заголовочные_файлы.cpp"
    "06_ООП/01_классы_и_объекты.cpp"
    "06_ООП/02_наследование.cpp"
    "07_STL/01_vector.cpp"
    "07_STL/02_string.cpp"
    "07_STL/03_map.cpp"
    "08_Файлы/01_чтение_и_запись.cpp"
    "09_Продвинутые_темы/01_шаблоны.cpp"
    "09_Продвинутые_темы/02_исключения.cpp"
    "Игры/01_Угадай_число/game.cpp"
    "Игры/02_Камень_ножницы_бумага/game.cpp"
    "Игры/03_Виселица/game.cpp"
    "Игры/04_Крестики_нолики/game.cpp"
)

for file in "${FILES[@]}"; do
    echo "==> $file"
    "$CXX" $STD -fsyntax-only "$file"
done

cd "05_Указатели_и_ссылки/примеры_с_заголовками"

echo "==> main.cpp + math.cpp"
"$CXX" $STD -fsyntax-only main.cpp math.cpp

echo "==> main_student.cpp + Student.cpp"
"$CXX" $STD -fsyntax-only main_student.cpp Student.cpp

echo "==> main_calculator.cpp + Calculator.cpp"
"$CXX" $STD -fsyntax-only main_calculator.cpp Calculator.cpp

echo "==> main_array.cpp + Array.cpp"
"$CXX" $STD -fsyntax-only main_array.cpp Array.cpp

echo "==> demo_include_guards/test_with.cpp (если файл есть в репозитории)"
if [ -f "demo_include_guards/test_with.cpp" ]; then
    "$CXX" $STD -fsyntax-only "demo_include_guards/test_with.cpp"
fi

echo "==> example_hpp/main.cpp + Calculator.cpp"
"$CXX" $STD -fsyntax-only "example_hpp/main.cpp" "example_hpp/Calculator.cpp"

echo "OK: все классические уроки успешно проверены ($CXX)."
