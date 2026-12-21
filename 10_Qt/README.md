# 🖥️ Раздел 10: Qt — кроссплатформенные графические приложения

Qt — один из самых популярных C++-фреймворков для создания GUI, консольных утилит
и встраиваемых систем. Один и тот же код компилируется под Windows, Linux и macOS.

## 📚 Что внутри

| Папка | Что демонстрирует |
|-------|-------------------|
| `01_hello_qt/` | Минимальное окно, `QApplication`, `QLabel`, `QLineEdit`, `QPushButton`, сигналы и слоты через лямбды |
| `02_калькулятор/` | Класс с `Q_OBJECT`, собственные слоты, `QGridLayout`, `sender()`, обработка ошибок |
| `03_заметки/` | `QMainWindow`, меню и `QAction`, горячие клавиши, `QFileDialog`, `QSettings`, `QTextEdit`, событие закрытия |

## 🧠 Главные идеи Qt

### 1. Сигналы и слоты (Signals & Slots)

Вместо колбэков и ручной обработки сообщений Windows (`WndProc`) Qt использует
механизм «сигнал → слот»:

```cpp
connect(button, &QPushButton::clicked, this, &MyWindow::onClicked);
connect(lineEdit, &QLineEdit::returnPressed, this, [this]() { /* ... */ });
```

* **Сигнал** — событие объекта (`clicked`, `textChanged`, `returnPressed`).
* **Слот** — обычная функция-член класса или лямбда, которая вызывается при сигнале.
* Связь настраивается один раз, а Qt сам отслеживает удаление объектов.

### 2. `Q_OBJECT` и мета-объектная система

Класс, который объявляет свои сигналы/слоты, наследуется от `QObject`/`QWidget`
и содержит макрос `Q_OBJECT`. Специальная утилита **moc** (Meta-Object Compiler)
генерирует для него дополнительный код.

* В CMake включается строкой `set(CMAKE_AUTOMOC ON)` — moc запускается автоматически.
* В qmake — автоматически.
* Если `Q_OBJECT` используется в `.cpp`, а не в `.h`, в конец `.cpp` нужно добавить
  `#include "имя_файла.moc"`. В наших примерах классы объявлены в заголовках, поэтому
  этого делать не нужно.

### 3. Родитель-потомок и владение памятью

Почти все виджеты принимают `parent`. Когда родитель удаляется, Qt сам удаляет
всех потомков. Поэтому `new QPushButton(...)` без `delete` — нормальная практика в Qt.

### 4. Кроссплатформенность

Qt абстрагирует Win32 API, X11/Wayland и Cocoa. Код `QApplication` + виджеты
работает одинаково везде, а стили и системные диалоги выглядят нативно.

---

## 🔧 Установка Qt6

### Windows (MSYS2, UCRT64/MINGW64 — тот же компилятор, что и g++)

```bash
pacman -Syu
pacman -S mingw-w64-x86_64-qt6-base
```

Убедитесь, что `g++` и `cmake` из `mingw64/bin` доступны в `PATH`.

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install qt6-base-dev cmake g++
```

### macOS (Homebrew)

```bash
brew install qt cmake
```

Если CMake не находит Qt, укажите путь вручную:

```bash
cmake -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
```

### Qt Online Installer

Альтернатива — официальный установщик с https://www.qt.io/download-qt-installer
(нужно отметить **Qt 6 → Desktop → MinGW/MSVC** или **macOS/Linux**). После установки
передайте путь к Qt в `CMAKE_PREFIX_PATH`, например:
`-DCMAKE_PREFIX_PATH=C:/Qt/6.8.0/mingw_64`.

---

## 🏗️ Сборка раздела

Из корня курса (сборка всего, Qt подключится автоматически, если найден):

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Если CMake не нашёл Qt из MSYS2, укажите префикс вручную:

```bash
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/msys64/mingw64
```

> На Windows MSYS2 Qt6 и `g++` должны быть одной версии/сборки (обновите пакеты:
> `pacman -Syu`, затем `pacman -S mingw-w64-x86_64-qt6-base`). Если при запуске
> ошибка `0xC0000139` — проверьте, что первым в `PATH` идёт `C:\msys64\mingw64\bin`.

Запуск (бинарники лежат в `build/build_modules/10_qt/...`):

```bash
./build/build_modules/10_qt/01_hello_qt/qt_hello              # Linux/macOS
build\build_modules\10_qt\01_hello_qt\qt_hello.exe            # Windows
```

Если Qt не установлен, CMake выведет понятное сообщение и просто пропустит
примеры — остальной курс соберётся без ошибок.

### Автозакрытие для автотестов

Все три приложения понимают переменную окружения `CPP_COURSE_AUTOCLOSE_MS`:
если она задана (в миллисекундах), окно автоматически закроется. Это удобно для CI:

```bash
CPP_COURSE_AUTOCLOSE_MS=500 QT_QPA_PLATFORM=offscreen ./build/build_modules/10_qt/01_hello_qt/qt_hello
```

---

## 💡 Qt vs «голый» Win32

| Задача | Win32 API | Qt |
|--------|-----------|----|
| Создать окно | `RegisterClass` + `CreateWindowEx` + цикл сообщений | `QApplication` + `QWidget` |
| Кнопка | `CreateWindowEx(L"BUTTON", ...)` | `QPushButton` |
| Обработка клика | `WM_COMMAND` в `WndProc` | `connect(button, &QPushButton::clicked, ...)` |
| Вёрстка | ручные координаты/ресурсы | `QVBoxLayout`, `QGridLayout` |
| Файловый диалог | `GetOpenFileName` | `QFileDialog::getOpenFileName` |
| Кроссплатформенность | только Windows | Windows / Linux / macOS |

---

## 📝 Задания

1. лобавьте в `01_hello_qt` счётчик символов в `QLineEdit` (сигнал `textChanged`).
2. В калькуляторе добавьте кнопку `±` (смена знака) и поддержку клавиатуры
   (`keyPressEvent`).
3. В «Заметках» добавьте панель инструментов (`QToolBar`) с кнопками
   «Открыть» и «Сохранить» и сохранение последних файлов в меню «Файл → Недавние».
4. Сделайте свою тему оформления через QSS-файл и `qApp->setStyleSheet(...)`.

## ⚠️ Важно

* лля Qt6 нужен компилятор с поддержкой C++23 (GCC 13+, Clang 16+, MSVC 2022 17.9+).
* Не смешивайте в одном проекте библиотеки Qt, собранные разными компиляторами
  (MinGW vs MSVC) — это приведёт к ошибкам линковки или падениям.
* лля коммерческих проектов проверяйте лицензию Qt (LGPL/GPL/коммерческая).
