# 🔥 Полный курс C++ v2.0.0 — кроссплатформенный релиз

<div align="center">

### 🎯 Windows • Linux • macOS — Qt6, библиотеки, Unsafe C++, память процессов, учебные инъекции и приколюхи

[![Compile Check](https://img.shields.io/github/actions/workflow/status/Artemon0/Full-Cpp-Course-RUS/compile-check.yml?label=Compile%20Check&logo=github)](https://github.com/Artemon0/Full-Cpp-Course-RUS/actions)
[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey.svg)](#)

</div>

---

## 📖 О релизе

**v2.0.0** — крупнейшее обновление курса. Помимо классических основ C++ (разделы 01–09)
и консольных игр, добавлены шесть продвинутых разделов (10–15), единая CMake-сборка,
автотесты и полноценная матрица CI на **Ubuntu, Windows (MSYS2) и macOS**.

> **⚠️ ВАЖНО:** Курс создан с помощью нейросети и может содержать ошибки. Если нашли
> неточность — создайте Issue или напишите [@Artemon0000](https://t.me/Artemon0000).

### ⚠️ Этика и отказ от ответственности

Разделы `13_Память_и_процессы` и `14_Инъекции` — **учебные** и предназначены
для собственных процессов и одиночных офлайн-игр. Позже (в ветке 2.1.0) в курс
были добавлены отдельные разделы `16_Читы` (внешний чит для CS2 с оффсетами из
`a2x/cs2-dumper` и CS:GO Legacy) и `17_Плагины_CS2` (Metamod:Source + s2sdk);
инжектор `lab_injector` научился шести способам внедрения, включая manual map.
Исторические детали ниже относятся к релизу v2.0.0.

Читерство в мультиплеере вредит другим игрокам, нарушает правила игр и может быть
незаконным. В `ProcessMemory` встроен блок-лист многопользовательских процессов;
используйте материалы только на собственных процессах и серверах.

---

## 🆕 Что нового в v2.0.0

### 1. 🖥️ Qt6 — раздел `10_Qt`

* `01_hello_qt` — `QApplication`, компоновки, `QLineEdit`, `QPushButton`, сигналы и
  слоты через лямбды.
* `02_калькулятор` — класс с `Q_OBJECT`, собственные слоты, `QGridLayout`,
  `qobject_cast<QPushButton*>(sender())`, обработка деления на ноль.
* `03_заметки` — `QMainWindow`, меню и `QAction` с горячими клавишами, `QFileDialog`,
  `QSettings`, `QTextEdit`, обработка `closeEvent` и несохранённых изменений.
* Qt — **опциональная зависимость**: если Qt6 не найден, CMake выводит подсказку
  и пропускает раздел, остальной курс собирается без ошибок.
* Дымовые тесты запускают все три приложения в `QT_QPA_PLATFORM=offscreen` с
  автозакрытием (`CPP_COURSE_AUTOCLOSE_MS`).

### 2. 📦 Библиотеки — раздел `11_Библиотеки`

* `mathlib` — статическая библиотека (`.a` / `.lib`), линкуется в `01_static_demo`.
* `greeter` — динамическая библиотека (`.dll` / `.so` / `.dylib`) с чистым
  C-интерфейсом `extern "C"` и `__declspec(dllexport)` / visibility.
* `dynamic_library.h` — RAII-обёртка `DynamicLibrary` над `LoadLibraryA` /
  `GetProcAddress` / `FreeLibrary` (Windows) и `dlopen` / `dlsym` / `dlclose`
  (Linux/macOS), с понятными сообщениями об ошибках.
* `02_dynamic_demo` ищет библиотеку рядом с собой, вызывает `greeter_version`,
  `greeter_add`, `greeter_format`, демонстрирует обработку отсутствующего символа.
* README подробно разбирает `ar`/`nm`/`ldd`/`dumpbin`, ABI, `extern "C"`,
  name mangling и безопасность загрузки (DLL hijacking, `LD_PRELOAD`).

### 3. ☢️ Unsafe C++ — раздел `12_Unsafe_Cpp`

* `01_undefined_behavior.cpp` — знаковое переполнение, сдвиги, неинициализированная
  память, выход за границы, strict aliasing, sequence points; безопасные аналоги
  и санитайзеры.
* `02_pointers_and_memory.cpp` — `alignas`, `sizeof`/`alignof`, placement new и
  явный вызов деструктора, `std::launder`, `offsetof`, `container_of`,
  `reinterpret_cast` через `uintptr_t`, невыровненный доступ через `memcpy`.
* `03_buffer_overflow.cpp` — **контролируемая** перезапись соседнего поля
  внутри одной локальной структуры (без выхода за объект и без вреда системе),
  сравнение с безопасным `std::array` + `std::string_view`, обзор защит
  (stack canary, ASLR, DEP/NX, CFG).
* `04_bits_and_type_punning.cpp` — endianness, биты `float` через `memcpy`,
  union-punning, битовые поля, маски, popcount.

### 4. 🧠 Память процессов и трейнер — раздел `13_Память_и_процессы`

* `ProcessMemory` — кроссплатформенный класс:
  * **Windows:** `OpenProcess`, `ReadProcessMemory`, `WriteProcessMemory`,
    `VirtualQueryEx`, `GetMappedFileNameA`, `QueryFullProcessImageNameA`;
  * **Linux:** `/proc/<pid>/mem`, `pread`/`pwrite`, парсинг `/proc/<pid>/maps`;
  * **macOS:** проект собирается, но чтение памяти не реализовано (выводится
    понятная ошибка).
* `game_target.cpp` — учебная одиночная игра «Кузница Героя»: HP, золото, уровень,
  зелья лежат в глобальной `volatile`-структуре; на Linux игра сама разрешает
  `ptrace` для учебного трейнера.
* `trainer.cpp` — мини-трейнер: `scan`, `filter`, `list`, `read`, `write`,
  `regions`, `detach`, самотест `--demo`, подтверждение согласия и блок-лист
  многопользовательских процессов.
* README содержит пошаговую лабораторную работу и большой дисклеймер.

### 5. 💉 Учебная лаборатория инъекций — раздел `14_Инъекции`

* `lab_target` — подконтрольный процесс-цель.
* `lab_plugin` — библиотека, статический конструктор которой пишет marker-файл
  (доказательство загрузки), экспортирует `lab_plugin_magic` / `lab_plugin_message`.
* `lab_injector` — в v2.0.0 **не принимал PID и работал только с lab_target**.
  В v2.1.0 добавлены `--pid`/`--process`/`--dll` и шесть способов внедрения
  (`loadlibrary`, `ntcreatethreadex`, `apc`, `earlybird`, `threadhijack`,
  `manualmap`), см. раздел 14 и CHANGELOG:
  * **Windows:** сам запускает `lab_target` (или подключается к своему
    процессу), затем `OpenProcess` → `VirtualAllocEx` → `WriteProcessMemory`
    → `CreateRemoteThread(LoadLibraryW)` / `NtCreateThreadEx` / APC /
    Early Bird / hijack / manual map → проверка marker-файла;
  * **Linux:** `fork` + `LD_PRELOAD` + `exec` подконтрольного `lab_target`;
  * **macOS:** `fork` + `DYLD_INSERT_LIBRARIES` + `exec`.
* README разбирает механизмы внедрения, обнаружение и защиту (списки модулей,
  подписи, защищённые процессы, ETW, Yama ptrace_scope, SIP и т.д.).

### 6. 🎉 Приколюхи — раздел `15_Приколюхи`

* `01_crash_handler.cpp` — `SetUnhandledExceptionFilter` + `CaptureStackBackTrace`
  (Windows), `sigaction` + `backtrace_symbols_fd` (Linux/macOS); собирается с
  `-rdynamic` на Linux.
* `02_arena_allocator.cpp` — bump-аллокатор поверх выровненного буфера: placement new,
  выравнивание, `reset()`, `std::bad_alloc` при переполнении.
* `03_constexpr.cpp` — `constexpr`-факториал, Фибоначчи,
  простые числа, FNV-1a, таблица первых 25 простых в бинарнике, `static_assert`,
  шаблонный `Factorial<N>`, `if constexpr`.
* `04_ascii_donut.cpp` — классический ASCII-donut с z-буфером и ANSI-цветами;
  поддерживает `--frames` и `--fps`.

### 7. 🏗️ Сборка, тесты и CI

* Корневой `CMakeLists.txt` собирает разделы 10–15, поддерживает опции
  `CPP_COURSE_BUILD_*` и `CTest`.
* Бинарные каталоги новых модулей — ASCII (`build_modules/...`), чтобы MinGW-ассемблер
  не спотыкался о кириллицу в путях на Windows.
* `ctest` запускает 14 тестов: библиотеки, unsafe-демо, самотест трейнера,
  инъекцию, crash handler, арену, constexpr, donut и три Qt-дымовых теста.
* GitHub Actions (`compile-check.yml`):
  * классические уроки — Ubuntu, macOS, Windows/MSYS2 (`scripts/check_legacy.sh`);
  * CMake + тесты — Ubuntu (+Qt6), Windows/MSYS2 (+Qt6), macOS.

### 8. 🐛 Исправления кроссплатформенности

* Все оставшиеся вызовы `SetConsoleOutputCP` / `SetConsoleCP` в разделах 06–09
  обёрнуты в `#ifdef _WIN32`.
* `Student.h`: убран `using namespace std;` из заголовка, типы заменены на
  `std::string` — устранён конфликт `std::byte` и `byte` из `<windows.h>` в C++17.
* `.gitignore` дополнен `.vs/`.

---

## 📊 Структура релиза

| 📚 Раздел | Содержимое |
|-----------|------------|
| `01_Основы` – `09_Продвинутые_темы` | Классический курс C++ (22 урока + примеры с заголовками) |
| `10_Qt` | 3 Qt6-приложения + README |
| `11_Библиотеки` | Static/shared библиотеки, загрузчик, 2 демо + README |
| `12_Unsafe_Cpp` | 4 урока по UB и сырой памяти + README |
| `13_Память_и_процессы` | `process_memory`, `game_target`, `trainer` + README |
| `14_Инъекции` | `lab_target`, `lab_plugin`, `lab_injector` + README |
| `15_Приколюхи` | 4 мини-проекта + README |
| `Игры` | 4 консольные игры |
| `scripts` | `check_legacy.sh` |
| `.github/workflows` | Кроссплатформенный CI |

---

## 🚀 Быстрый старт

```bash
git clone https://github.com/Artemon0/Full-Cpp-Course-RUS.git
cd Full-Cpp-Course-RUS

cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Запуск примеров:

```bash
./build/build_modules/11_libraries/02_dynamic_demo
./build/build_modules/12_unsafe_cpp/unsafe_03_overflow
./build/build_modules/13_process_memory/trainer --demo
./build/build_modules/14_injection/lab_injector
./build/build_modules/15_fun/fun_04_donut
```

На Windows бинарники находятся в `build\build_modules\...` (с расширением `.exe`).

Классические уроки компилируются как раньше — вручную через `g++` или через
`ГЛАВНОЕ_МЕНЮ.bat` / `КОМПИЛИРОВАТЬ_УРОК.bat`.

---

## 📖 Документация

| Ресурс | Ссылка |
|--------|--------|
| Главная страница | [README.md](README.md) |
| История версий | [CHANGELOG.md](CHANGELOG.md) |
| Сайт курса | https://artemon0.github.io/Full-Cpp-Course-RUS/ |
| Как компилировать | [КАК_КОМПИЛИРОВАТЬ.md](КАК_КОМПИЛИРОВАТЬ.md) |
| Решение проблем | [РЕШЕНИЕ_ПРОБЛЕМ.md](РЕШЕНИЕ_ПРОБЛЕМ.md) |
| Contributing | [CONTRIBUTING.md](CONTRIBUTING.md) |

---

## 🐛 Нашли ошибку?

Курс создан с помощью нейросети и может содержать ошибки.

- 🐛 [Создать Issue](https://github.com/Artemon0/Full-Cpp-Course-RUS/issues)
- 💬 Telegram: [@Artemon0000](https://t.me/Artemon0000)
- 🔧 [Pull Request](https://github.com/Artemon0/Full-Cpp-Course-RUS/pulls)

## 📜 Лицензия

**MIT License** — используйте и модифицируйте как хотите (см. [LICENSE](LICENSE)).
Материалы по памяти процессов и инъекциям используйте только в учебных целях и
на собственных/одиночных процессах.

---

**Удачи в изучении C++!** 🚀

Made with ❤️ for Russian-speaking C++ learners
