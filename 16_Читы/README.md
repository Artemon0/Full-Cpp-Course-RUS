# 🎯 Раздел 16: Внешний чит для CS2 и CS:GO Legacy

> **Назначение и ограничения.** Раздел показывает, как устроен внешний
> игровой чит: чтение памяти процесса, обход списка сущностей, world-to-screen,
> прозрачный Win32-оверлей, аимбот и триггербот. Для CS2 оффсеты берутся из
> **a2x/cs2-dumper**, для CS:GO Legacy — из отдельного статического
> заголовка `csgo_offsets.hpp`. Использование в мультиплеере нарушает
> правила игры и может привести к блокировке аккаунта — это ваш выбор и
> ваша ответственность.

Проект собирается только на **Windows x64** (сам чит), но ядро (JSON-парсер,
загрузчик оффсетов, тесты) собирается и проверяется в CI на Windows, Linux и
macOS.

---

## 📚 Что внутри

| Файл | Назначение |
|------|------------|
| `src/process.h/.cpp` | Win32: поиск процесса по имени, `OpenProcess`, `ReadProcessMemory`/`WriteProcessMemory`, база модуля через Toolhelp32 |
| `src/math.h` | `Vec2`, `Vec3`, `ViewMatrix`, `worldToScreen` |
| `src/json.h/.cpp` | Минимальный JSON-парсер без зависимостей (для `offsets.json` и `client_dll.json`) |
| `src/cs2_dumper_defaults.hpp` | **Автогенерируемый** заголовок со значениями из `a2x/cs2-dumper` (build 14201) |
| `src/cs2_offsets.h/.cpp` | Структура `Cs2Offsets` + загрузка оффсетов из папки вывода dumper'а во время запуска |
| `src/csgo_offsets.hpp` | **Отдельный файл** со статическими оффсетами CS:GO Legacy (сигнатуры + netvars) |
| `src/game.h` | Общий интерфейс `Game` и снимок `GameSnapshot`/`PlayerSnapshot` |
| `src/cs2_game.h/.cpp` | Логика CS2: контроллер → пешка, entity list чанками по 0x78, `m_iIDEntIndex` для триггербота |
| `src/csgo_game.h/.cpp` | Логика CS:GO Legacy: entity list `client + dwEntityList + i*0x10`, `m_iCrosshairId` |
| `src/overlay.h/.cpp` | Прозрачный click-through оверлей (GDI, layered window), ESP, аимбот, триггербот, горячие клавиши |
| `src/main.cpp` | CLI: выбор игры, `--dumper`, `--fov`, `--smooth`, `--no-*`, `--teammates` |
| `src/selftest.cpp` | Портативные тесты: JSON, загрузка оффсетов CS2, константы CS:GO, world-to-screen |
| `tools/update_cs2_offsets.py` | Скачивает вывод `a2x/cs2-dumper` (или берёт локальную папку `--dir`), кладёт JSON в `data/cs2dumper/` и генерирует `cs2_dumper_defaults.hpp` |
| `data/cs2dumper/` | `offsets.json`, `buttons.json`, `client_dll.json`, `info.json` — свежий вывод `a2x/cs2-dumper` |

---

## 🧠 Как это работает

### 1. Оффсеты CS2 из `a2x/cs2-dumper`

[a2x/cs2-dumper](https://github.com/a2x/cs2-dumper) — внешний дампер
оффсетов и схем CS2. При запуске рядом с игрой он генерирует в `output/`:

* `offsets.json` — глобальные смещения в модулях (`client.dll`:
  `dwEntityList`, `dwLocalPlayerController`, `dwLocalPlayerPawn`,
  `dwViewMatrix`, `dwGameRules`, `dwPlantedC4`, ...);
* `client_dll.json` — дерево классов (`classes` → `fields` + `parent`),
  откуда берутся netvars (`m_iHealth`, `m_iTeamNum`, `m_vecAbsOrigin`,
  `m_hPlayerPawn`, ...);
* `info.json` — `build_number` и `timestamp`;
* `buttons.json`, `interfaces.json`, `engine2_dll.json` и т.д.

Рабочий процесс:

```bash
# 1. Запустите CS2 (можно в главном меню) и сам cs2-dumper
#    (или возьмите свежий output из репозитория a2x/cs2-dumper).

# 2a. Скачать свежий вывод с GitHub и обновить заголовок:
python 16_Читы/tools/update_cs2_offsets.py

# 2b. Либо использовать локальную папку output вашего cs2-dumper:
python 16_Читы/tools/update_cs2_offsets.py --dir D:\cs2dumper\output
```

Скрипт:

1. копирует `offsets.json`, `buttons.json`, `client_dll.json`, `info.json`
   в `16_Читы/data/cs2dumper/`;
2. резолвит нужные netvars по цепочке `parent` в `client_dll.json`
   (`C_BaseEntity::m_iHealth`, `C_GameSceneNode::m_vecAbsOrigin`,
   `CCSPlayerController::m_hPlayerPawn` и т.д.);
3. генерирует `src/cs2_dumper_defaults.hpp` с константами
   `cheat::cs2::dumper::client_dll::*` и `...::netvars::*` и
   `kBuildNumber`/`kTimestamp`.

Во время запуска чит ищет папку `cs2dumper` рядом с `external_cheat.exe`
(или берёт путь из `--dumper <dir>`) и **перечитывает JSON**:
`cs2::loadCs2Offsets()` кладёт значения в `Cs2Offsets`. Если папки/файлов
нет — используются значения из сгенерированного заголовка. CMake копирует
`data/cs2dumper` рядом с exe автоматически.

### 2. Оффсеты CS:GO Legacy — отдельный файл

В CS:GO Legacy оффсеты зафиксированы на финальном билде и не меняются.
Поэтому они вынесены в `src/csgo_offsets.hpp`:

```cpp
namespace cheat::csgo::signatures {
inline constexpr std::uintptr_t dwLocalPlayer = 0xDEF97C;
inline constexpr std::uintptr_t dwEntityList = 0x4E051DC;
inline constexpr std::uintptr_t dwViewMatrix = 0x4DF6024;
// ...
}
namespace cheat::csgo::netvars {
inline constexpr std::uintptr_t m_iHealth = 0x100;
inline constexpr std::uintptr_t m_iTeamNum = 0xF4;
// ...
}
```

Используются значения hazedumper-совместимого дампа от 2024-09-24
(`kDumpTimestamp = 1727190914`). Если понадобится другой билд — правится
только этот файл, логика (`csgo_game.cpp`) остаётся прежней.

### 3. Обход сущностей

**CS2** (`src/cs2_game.cpp`):

* `entityList = read<uintptr_t>(client + dwEntityList)` — указатель на
  `CGameEntitySystem`;
* чанк: `read<uintptr_t>(entityList + 8 * ((index & 0x7FFF) >> 9) + 0x10)`;
* сущность: `read<uintptr_t>(chunk + 0x78 * (index & 0x1FF))`;
* индекс 1..64 → контроллер (`CCSPlayerController`), из него
  `m_hPlayerPawn` (handle) → пешка (`C_CSPlayerPawn`);
* координаты: `m_pGameSceneNode` → `m_vecAbsOrigin`, глаза —
  `origin + m_vecViewOffset`, «спит» ли — `m_bDormant` на scene node;
* имя — `m_sSanitizedPlayerName` у контроллера;
* триггербот — `m_iIDEntIndex` у локальной пешки (индекс сущности под
  прицелом) → проверка команды/здоровья.

**CS:GO Legacy** (`src/csgo_game.cpp`):

* локальный игрок: `read<uintptr_t>(client + dwLocalPlayer)`;
* сущность `i`: `read<uintptr_t>(client + dwEntityList + i * 0x10)`
  (в CS:GO список лежит прямо по этому адресу, шаг 0x10);
* `m_bDormant`, `m_iHealth`, `m_iTeamNum`, `m_lifeState`, `m_vecOrigin`,
  `m_vecViewOffset`;
* триггербот — `m_iCrosshairId` у локального игрока.

### 4. World-to-screen и оверлей

`worldToScreen()` проецирует мировую точку через `dwViewMatrix` (16 float) в
пиксели клиентской области. Оверлей — окно Win32 со стилями
`WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW |
WS_EX_NOACTIVATE`, цветовой ключ `RGB(0,0,0)` делает чёрный фон прозрачным,
а `WS_EX_TRANSPARENT` пропускает клики в игру. Каждый кадр:

1. позиция/размер окна подгоняются под `GetClientRect` окна игры;
2. `Game::update()` заполняет `GameSnapshot` (игроки, здоровье, команда,
   экранные координаты, `triggerTarget`);
3. GDI-отрисовка в backbuffer: боксы, полоса здоровья, ник, дистанция,
   снаплайны, круг FOV;
4. `BitBlt` в окно оверлея;
5. аимбот (по удержанию клавиши) и триггербот (по удержанию клавиши).

### 5. Аимбот и триггербот

* **Аимбот** (`XBUTTON1` — боковая кнопка мыши «назад»): среди живых
  противников на экране выбирается ближайший к центру экрана в радиусе
  `--fov` пикселей; мышь двигается относительными событиями `SendInput`
  с делением на `--smooth` (чем больше, тем плавнее/медленнее).
* **Триггербот** (`XBUTTON2` — «вперёд»): если под прицелом враг
  (`triggerTarget`), отправляется клик левой кнопкой (`SendInput`,
  `MOUSEEVENTF_LEFTDOWN/UP`) с антидребезгом 120 мс.

Используется `SendInput`, а не запись в `dwForceAttack`/`dwViewAngles`,
поэтому не требуются права на запись памяти (но `Process` всё равно
открывает процесс с `PROCESS_VM_WRITE` для единообразия).

---

## 🏗️ Сборка и запуск

Из корня курса:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target external_cheat cheat_offsets_selftest
ctest --test-dir build -R cheat_offsets_selftest --output-on-failure
```

Бинарники:

```
build/build_modules/16_cheats/external_cheat.exe
build/build_modules/16_cheats/cheat_offsets_selftest.exe
build/build_modules/16_cheats/cs2dumper/...
```

Запуск:

```powershell
# CS2 (оффсеты из data/cs2dumper рядом с exe; можно указать свою папку)
.\external_cheat.exe cs2
.\external_cheat.exe cs2 --dumper D:\cs2dumper\output

# CS:GO Legacy
.\external_cheat.exe csgo

# Автоопределение (сначала cs2.exe, потом csgo.exe)
.\external_cheat.exe
```

Опции: `--fov 140`, `--smooth 4`, `--no-esp`, `--no-aimbot`,
`--no-triggerbot`, `--teammates`, `--help`.

### Управление в игре

Окно игры должно быть в фокусе (запускайте игру в оконном режиме или
borderless; в эксклюзивном fullscreen оверлей может быть не виден).

| Клавиша | Действие |
|---------|----------|
| `XBUTTON1` (боковая кнопка мыши) | удерживать — аимбот |
| `XBUTTON2` (боковая кнопка мыши) | удерживать — триггербот |
| `F1` | вкл/выкл ESP |
| `F2` | вкл/выкл аимбот |
| `F3` | вкл/выкл триггербот |
| `F4` | показывать союзников |
| `F5` | снаплайны |
| `F6` | ники |
| `F7` | дистанция |
| `END` | выход |

---

## 🧪 Тесты

`cheat_offsets_selftest` (запускается в CI на всех ОС) проверяет:

* JSON-парсер (числа, строки с escape, массивы, объекты, ошибки);
* загрузку `offsets.json` + `client_dll.json` из `cs2dumper/` и совпадение
  с `cs2_dumper_defaults.hpp` (включая все используемые netvars);
* поведение при отсутствующей папке dumper'а (остаются дефолты);
* константы `csgo_offsets.hpp`;
* математику `worldToScreen`, `distance3d`, `length2d`.

Сам чит требует запущенной игры и в CI не запускается.

---

## ⚠️ Ограничения и заметки

* Только Windows x64 (Win32 API: Toolhelp32, `ReadProcessMemory`, GDI,
  `SendInput`).
* Защищённые процессы (античиты с драйвером, Protected Process) не
  откроются через `OpenProcess`; обход защит в этом разделе не
  рассматривается.
* Оверлей использует GDI и цветовой ключ — на некоторых конфигурациях с
  HDR/эксклюзивным fullscreen возможны артефакты; используйте borderless.
* Для CS2 оффсеты меняются после обновлений игры — запускайте
  `update_cs2_offsets.py` (или передавайте свежий `--dumper`).
* Триггербот CS:GO проверяет оба варианта трактовки `m_iCrosshairId`
  (индекс и индекс-1), чтобы не зависеть от конкретной сборки.
* Для CS2 имена игроков читаются из `m_sSanitizedPlayerName` контроллера;
  для CS:GO используется `player <index>` (чтение PlayerInfo в этом
  примере не реализовано).
* `--dumper` и путь к exe лучше держать в ASCII-путях: GDI/`SendInput`
  не зависят от кодировки, но меньше сюрпризов с аргументами командной
  строки.
