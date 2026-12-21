# 🚀 Полный курс C++ — от основ до системного программирования (v2.1.0)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Language: C++23](https://img.shields.io/badge/Language-C%2B%2B23-blue.svg)](https://isocpp.org/)
[![Platform: Windows | Linux | macOS](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey.svg)](#)
[![Compile Check](https://img.shields.io/github/actions/workflow/status/Artemon0/Full-Cpp-Course-RUS/compile-check.yml?label=Compile%20Check&logo=github)](https://github.com/Artemon0/Full-Cpp-Course-RUS/actions)
[![GitHub stars](https://img.shields.io/github/stars/Artemon0/Full-Cpp-Course-RUS?style=social)](https://github.com/Artemon0/Full-Cpp-Course-RUS/stargazers)
[![Website](https://img.shields.io/badge/Website-Online-green.svg)](https://artemon0.github.io/Full-Cpp-Course-RUS/)

> **⚠️ ВНИМАНИЕ!** Курс создан с помощью нейросети и может содержать ошибки. Писать [@Artemon0000](https://t.me/Artemon0000)

Комплексный курс по C++ с практическими примерами, консольными играми, Qt,
динамическими библиотеками, сырой памятью, инъекциями, внешними читами для
CS2/CS:GO Legacy и разработкой плагинов CS2 на Metamod:Source.
**Версия 2.1.0 — проект переведён на C++23, полностью кроссплатформенная
сборка (Windows, Linux, macOS; сам чит — Windows x64).**

🌐 **[Сайт курса](https://artemon0.github.io/Full-Cpp-Course-RUS/)** | 📚 **[Документация](https://github.com/Artemon0/Full-Cpp-Course-RUS)** | 🐛 **[Issues](https://github.com/Artemon0/Full-Cpp-Course-RUS/issues)**

---

## ✨ Что нового в v2.1.0

| Раздел | Что изучается |
|--------|----------------|
| 🖥️ **10_Qt** | Qt6 Widgets: окна, сигналы и слоты, `Q_OBJECT`, калькулятор, заметки с файлами и `QSettings` |
| 📦 **11_Библиотеки** | Статические `.a`/`.lib`, динамические `.dll`/`.so`/`.dylib`, `LoadLibrary`/`dlopen`, `extern "C"`, ABI, безопасность загрузки |
| ☢️ **12_Unsafe_Cpp** | Undefined Behavior, `reinterpret_cast`, placement new, `offsetof`/`container_of`, контролируемое переполнение буфера, type punning |
| 🧠 **13_Память_и_процессы** | Кроссплатформенный `ProcessMemory`, учебная одиночная игра «Кузница Героя», мини-трейнер со сканером памяти |
| 💉 **14_Инъекции** | 6 способов внедрения: `CreateRemoteThread+LoadLibrary`, `NtCreateThreadEx`, `QueueUserAPC`, Early Bird, thread hijacking и **manual map** (плюс `LD_PRELOAD` на POSIX), разбор «когда что нужно» и защита |
| 🎉 **15_Приколюхи** | Обработчик краша со стеком вызовов, арена-аллокатор, `constexpr`-вычисления, вращающийся ASCII-бублик |
| 🎯 **16_Читы** | Внешний чит для **CS2** (оффсеты из `a2x/cs2-dumper`: скрипт обновления + загрузка JSON в рантайме) и **CS:GO Legacy** (статический `csgo_offsets.hpp`): ESP-оверлей, аимбот, триггербот |
| 🧩 **17_Плагины_CS2** | Полный курс по плагинам CS2: Metamod:Source + s2sdk (ветка `cs2`), AMBuild, KHook-хуки, события, сущности/схемы, сеть и чат + готовый `example_plugin` |

Подробности — в [CHANGELOG.md](CHANGELOG.md) и [RELEASE.md](RELEASE.md).

> **⚠️ Замечание.** Материалы разделов 13–17 посвящены системному
> программированию: работе с памятью, инъекциям, внешним читам и серверным
> плагинам. Применяйте их к собственным процессам, серверам и проектам;
> использование читов в мультиплеере нарушает правила игр и может привести к
> блокировке аккаунта. Подробности — в README разделов
> [13_Память_и_процессы](13_Память_и_процессы/README.md),
> [14_Инъекции](14_Инъекции/README.md), [16_Читы](16_Читы/README.md) и
> [17_Плагины_CS2](17_Плагины_CS2/README.md).

---

## 📋 Структура курса

### 📚 Классические разделы

- `01_Основы/` — базовый синтаксис, переменные, операторы, константы и литералы ✅
- `02_Управляющие_конструкции/` — условия, циклы, switch ✅
- `03_Функции/` — объявление, параметры, перегрузка ✅
- `04_Массивы_и_строки/` — работа с массивами и строками ✅
- `05_Указатели_и_ссылки/` — память, указатели, ссылки ✅
  - `примеры_с_заголовками/` — примеры работы с `.h`/`.hpp` файлами (от простого к сложному)
- `06_ООП/` — классы, наследование, полиморфизм ✅
- `07_STL/` — `vector`, `string`, `map` ✅
- `08_Файлы/` — чтение и запись файлов ✅
- `09_Продвинутые_темы/` — шаблоны, исключения ✅

### 🆕 Продвинутые разделы v2

- `10_Qt/` — Qt6 GUI: `01_hello_qt`, `02_калькулятор`, `03_заметки` (+ [README](10_Qt/README.md))
- `11_Библиотеки/` — `mathlib` (static), `greeter` (shared), `dynamic_library.h`, два демо (+ [README](11_Библиотеки/README.md))
- `12_Unsafe_Cpp/` — 4 урока по UB и сырой памяти (+ [README](12_Unsafe_Cpp/README.md))
- `13_Память_и_процессы/` — `process_memory`, `game_target`, `trainer` (+ [README](13_Память_и_процессы/README.md))
- `14_Инъекции/` — `lab_target`, `lab_plugin`, `lab_injector` (6 способов + manual map), обзор других методов и защита (+ [README](14_Инъекции/README.md))
- `15_Приколюхи/` — crash handler, arena, constexpr, ASCII donut (+ [README](15_Приколюхи/README.md))
- `16_Читы/` — внешний чит CS2 (`a2x/cs2-dumper`) + CS:GO Legacy (`csgo_offsets.hpp`), ESP/aimbot/triggerbot (+ [README](16_Читы/README.md))
- `17_Плагины_CS2/` — курс по плагинам CS2 (Metamod:Source + s2sdk `cs2`) и проект `example_plugin/` (+ [README](17_Плагины_CS2/README.md))

### 🎮 Практические проекты (консольные игры)

- `Игры/01_Угадай_число/` — простая игра для начинающих ✅
- `Игры/02_Камень_ножницы_бумага/` — игра с компьютером ✅
- `Игры/03_Виселица/` — угадывание слов ✅
- `Игры/04_Крестики_нолики/` — игра для двух игроков ✅

---

## 🚀 Быстрый старт v2 (CMake — Windows / Linux / macOS)

### Требования

- Компилятор с поддержкой **C++23**: GCC 13+, Clang 16+ или MSVC 2022 17.9+
- **CMake 3.20+** и **Ninja** (или Make)
- **Qt6** — необязательно: если не найден, раздел `10_Qt` просто пропускается
- Для раздела `16_Читы` (сам чит) — Windows x64; ядро и тесты собираются везде
- Для раздела `17_Плагины_CS2` — отдельный стек Metamod/AMBuild/s2sdk (см. его README), в CMake курса не входит

### Установка зависимостей

**Windows (MSYS2, UCRT64 или MINGW64):**
```bash
pacman -Syu
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja
pacman -S mingw-w64-x86_64-qt6-base   # опционально, для раздела 10_Qt
```
Добавьте `C:\msys64\mingw64\bin` в `PATH`.

**Ubuntu / Debian:**
```bash
sudo apt update
sudo apt install g++ cmake ninja-build
sudo apt install qt6-base-dev qt6-qpa-plugins   # опционально, для Qt
```

**macOS:**
```bash
xcode-select --install
brew install cmake ninja        # ninja опционально
brew install qt                 # опционально, для Qt
```

### Сборка и тесты

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Если Qt установлен в нестандартное место:

```bash
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.8.0/mingw_64
```

Готовые бинарники лежат в `build/build_modules/...`, например:

```bash
./build/build_modules/11_libraries/02_dynamic_demo
./build/build_modules/13_process_memory/trainer --demo
./build/build_modules/14_injection/lab_injector --method manualmap
./build/build_modules/15_fun/fun_04_donut
./build/build_modules/16_cheats/external_cheat --help   # Windows: чит для CS2/CS:GO
```

> 💡 На Windows пути к объектным файлам CMake для новых разделов сделаны
> ASCII-именами (`build_modules/...`), потому что ассемблер MinGW не умеет
> писать `.obj` по путям с кириллицей. Исходники при этом лежат в привычных
> папках с русскими названиями.

### Классические уроки без CMake

**Windows:**
```cmd
g++ "01_Основы\01_hello_world.cpp" -o hello.exe
hello.exe
ГЛАВНОЕ_МЕНЮ.bat
```

**Linux/macOS:**
```bash
g++ "01_Основы/01_hello_world.cpp" -o hello
./hello
```

Проверить компиляцию всех классических уроков одной командой (Linux/macOS/MSYS2):

```bash
bash scripts/check_legacy.sh
```

Подробная инструкция: [КАК_КОМПИЛИРОВАТЬ.md](КАК_КОМПИЛИРОВАТЬ.md).

---

## 🧪 Что проверяется в CI

GitHub Actions ([`.github/workflows/compile-check.yml`](.github/workflows/compile-check.yml)) собирает проект на **Ubuntu, Windows (MSYS2) и macOS**:

- компиляция всех классических уроков и игр (`scripts/check_legacy.sh`);
- CMake-сборка новых разделов 10–15;
- запуск тестов `ctest`: статические/динамические библиотеки, unsafe-демо,
  самотест трейнера, учебная инъекция, crash handler, арена, constexpr, donut
  и дымовые Qt-тесты в offscreen-режиме (на Ubuntu и Windows).

---

## 🧠 Полезные документы

- [CHANGELOG.md](CHANGELOG.md) — история версий
- [RELEASE.md](RELEASE.md) — описание релиза v2.0.0
- [10_Qt/README.md](10_Qt/README.md) — Qt6: установка, сигналы/слоты, сборка
- [11_Библиотеки/README.md](11_Библиотеки/README.md) — `.a/.lib`, `.so/.dll`, `dlopen`/`LoadLibrary`
- [12_Unsafe_Cpp/README.md](12_Unsafe_Cpp/README.md) — UB, память, защиты
- [13_Память_и_процессы/README.md](13_Память_и_процессы/README.md) — трейнер для одиночной игры (с дисклеймером)
- [14_Инъекции/README.md](14_Инъекции/README.md) — учебная лаборатория инъекций и защита
- [15_Приколюхи/README.md](15_Приколюхи/README.md) — необычные проекты
- [docs/](docs/) — исходники сайта курса (GitHub Pages)

---

## ⚠️ Важно: кодировка

Все файлы в UTF-8. В Windows-уроках используется:

```cpp
#ifdef _WIN32
#include <windows.h>
#endif
// ...
#ifdef _WIN32
SetConsoleOutputCP(CP_UTF8);
SetConsoleCP(CP_UTF8);
#endif
```

В новых разделах (10–15) то же самое делается через небольшую функцию
`setupConsole()`. Если видите кракозябры — проверьте, что файл сохранён в UTF-8,
а в Windows 10+ используется современный терминал.

---

## 🔧 Решение проблем

- **g++ не найден?** Запустите `ПРОВЕРКА_G++.bat`, см. [БЫСТРОЕ_РЕШЕНИЕ.md](БЫСТРОЕ_РЕШЕНИЕ.md).
- **Qt не находится CMake?** Укажите `-DCMAKE_PREFIX_PATH=...` или установите Qt6
  тем же компилятором (MinGW/MSVC). На MSYS2 обновите пакеты через `pacman -Syu`.
- **Ошибка `0xC0000139` при запуске Qt-приложения?** Версии `g++`/`libstdc++`
  и Qt6 не совпадают или в `PATH` раньше стоит другой MinGW. Поставьте
  `C:\msys64\mingw64\bin` первым в `PATH` и обновите пакеты.
- **Трейнер не видит игру на Linux?** Учебная `game_target` сама разрешает ptrace;
  для сторонних программ может понадобиться `kernel.yama.ptrace_scope=0` (не рекомендуется).
- Больше ответов: [РЕШЕНИЕ_ПРОБЛЕМ.md](РЕШЕНИЕ_ПРОБЛЕМ.md).

---

## 🤝 Вклад в проект

Нашли ошибку или хотите улучшить курс?

- 🐛 [Создайте Issue](https://github.com/Artemon0/Full-Cpp-Course-RUS/issues)
- 🔧 [Отправьте Pull Request](https://github.com/Artemon0/Full-Cpp-Course-RUS/pulls)
- 📖 Читайте [CONTRIBUTING.md](CONTRIBUTING.md)
- 🌐 Посетите [сайт курса](https://artemon0.github.io/Full-Cpp-Course-RUS/)

## ⭐ Поддержите проект

- ⭐ Поставьте звезду на GitHub
- 🔄 Поделитесь с друзьями
- 💬 Оставьте отзыв в Issues

## 📜 Лицензия

MIT License — см. файл [LICENSE](LICENSE). Используйте материалы ответственно:
разделы про память процессов и инъекции — только для обучения и собственных
приложений/одиночных игр.

---

**Удачи в изучении C++!** 🚀

Made with ❤️ for Russian-speaking C++ learners

## 📞 Обратная связь

- 💬 Telegram: [@Artemon0000](https://t.me/Artemon0000)
- 🐛 [GitHub Issues](https://github.com/Artemon0/Full-Cpp-Course-RUS/issues)
