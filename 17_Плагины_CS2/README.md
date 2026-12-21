# 🧩 Раздел 17: Плагины для CS2 — Metamod:Source + HL2SDK/SDK (ветка `cs2`)

> **Статус:** учебный курс + готовый пример `example_plugin/`.
> Все примеры рассчитаны на актуальный на 2026 год стек: **Metamod:Source 2.x
> (`master`)**, **alliedmodders/s2sdk ветка `cs2`** (современный «hl2sdk для
> Source 2»; исторический `hl2sdk` с веткой `cs2` не содержит `engine2/`-
> заголовков и для CS2-плагинов уже не используется), **KHook** (идёт
> сабмодулем Metamod) и **AMBuild 2.2+**.

Курс рассчитан на C++-разработчика, который уже умеет собирать проекты в
CMake/консоли и знает основы C++ (указатели, классы, виртуальные функции).
Опыт с SourceMod не обязателен.

---

## 📚 Содержание

1. [Как устроены плагины CS2](#1-как-устроены-плагины-cs2)
2. [Что понадобится](#2-что-понадобится)
3. [Подготовка окружения и SDK](#3-подготовка-окружения-и-sdk)
4. [Урок 1. Анатомия плагина Metamod](#4-урок-1-анатомия-плагина-metamod)
5. [Урок 2. Сборка AMBuild и установка на сервер](#5-урок-2-сборка-ambuild-и-установка-на-сервер)
6. [Урок 3. ConVar'ы и консольные команды](#6-урок-3-convarы-и-консольные-команды)
7. [Урок 4. Интерфейсы движка и сервера](#7-урок-4-интерфейсы-движка-и-сервера)
8. [Урок 5. Хуки через KHook](#8-урок-5-хуки-через-khook)
9. [Урок 6. Игровые события (IGameEventManager2)](#9-урок-6-игровые-события-igameeventmanager2)
10. [Урок 7. Сущности, схемы и оффсеты CS2](#10-урок-7-сущности-схемы-и-оффсеты-cs2)
11. [Урок 8. Сеть, чат и пользовательские сообщения](#11-урок-8-сеть-чат-и-пользовательские-сообщения)
12. [Урок 9. Обновления CS2 и выживание плагина](#12-урок-9-обновления-cs2-и-выживание-плагина)
13. [Урок 10. Отладка, логирование и типичные ошибки](#13-урок-10-отладка-логирование-и-типичные-ошибки)
14. [Полезные ресурсы](#14-полезные-ресурсы)
15. [Задания](#15-задания)

---

## 1. Как устроены плагины CS2

CS2 — игра на **Source 2**. Серверная часть (`cs2.exe` на Windows,
`libserver.so` на Linux) исполняет игровую логику. Плагины для серверов CS2
делают в основном тремя способами:

| Подход | Язык | Плюсы | Минусы |
|--------|------|-------|--------|
| **Metamod:Source плагин на C++** (`ISmmPlugin` + s2sdk) | C++ | Максимальная скорость и контроль, прямые хуки, доступ к сущностям/сети, минимальные накладные расходы | Нужно собирать под каждую ОС, API движка меняется с обновлениями CS2 |
| **CounterStrikeSharp** (плагины на C#) | C# | Быстрая разработка, большой экосистем; под ним тоже Metamod | Нужен .NET-рантайм, часть низкоуровневых вещей недоступна |
| **SourceMod** (SourcePawn) | Pawn | Простые плагины | Для CS2 поддержка ограничена/неполна по сравнению с CS2 |

Metamod:Source — это «загрузчик» и прослойка: он загружает свою DLL/SO в
процесс сервера, перехватывает цепочку инициализации и предоставляет
**интерфейсы движка** (`ISmmAPI`, фабрики интерфейсов `GetEngineFactory`,
`GetServerFactory`). Плагин Metamod — обычная динамическая библиотека
(`.dll` / `.so`), которая:

1. экспортирует точку входа Metamod (`PLUGIN_EXPOSE`);
2. в `Load()` получает интерфейсы движка/сервера;
3. подписывается на хуки (`KHook`) и события (`IMetamodListener`,
   `IGameEventManager2`, игровые события);
4. в `Unload()` аккуратно снимает всё, что поставила.

### Что такое Source 2 SDK (`s2sdk`)

Классический `alliedmodders/hl2sdk` — это заголовки Source 1 (CS:GO, TF2,
L4D2…). Для CS2 нужны заголовки Source 2: интерфейсы `IVEngineServer2`,
`INetworkServerService`, `IGameEventManager2`, `CGameEntitySystem`,
`ISchemaSystem`, `INetworkMessages` и т.д. Они лежат в репозитории
**[alliedmodders/s2sdk](https://github.com/alliedmodders/s2sdk)**, ветка
**`cs2`** (есть ещё `dota`, `deadlock`). Исторически ветка `cs2` была и в
`hl2sdk`, но сейчас актуальные заголовки и `lib/interfaces` для CS2
поставляются именно в `s2sdk`. В командах сборки ниже SDK-папка называется
`hl2sdk-cs2` — так её ожидает `hl2sdk-manifests`/`AMBuildScript`.

### Архитектура курса

```
17_Плагины_CS2/
├── README.md                 ← вы здесь
└── example_plugin/           ← готовый учебный плагин (AMBuild-проект)
    ├── plugin-metadata.json  ← имя/алиас/версия/описание плагина
    ├── configure.py          ← AMBuild-конфигуратор
    ├── AMBuildScript         ← основной скрипт сборки
    ├── AMBuilder             ← список исходников
    ├── PackageScript         ← раскладка файлов в package/
    └── src/
        ├── plugin.h
        └── plugin.cpp        ← загрузка, хуки, ConVar'ы, команды
```

`example_plugin/` — это официальный `samples/s2_sample_mm` из
Metamod:Source, дополненный комментариями, командами и примерами из этого
курса.

---

## 2. Что понадобится

* **ОС:** Windows 10/11 x64 или Linux x64 (SteamRT3/Ubuntu 22.04+). macOS
  для CS2-серверов не используется.
* **Компилятор:** Visual Studio 2022 Build Tools (MSVC) на Windows;
  Clang (рекомендуется) или GCC на Linux. Только **x86_64** — 32-битные
  сборки для CS2 не нужны.
* **Python 3.8+** и **[AMBuild](https://github.com/alliedmodders/ambuild) 2.2+**.
* **Git** (с поддержкой сабмодулей).
* **CS2 Dedicated Server** (Steam App ID `730`, через SteamCMD) — для
  тестирования. Локальный клиент CS2 не подходит для серверных плагинов:
  Metamod ставится на **выделенный сервер**.
* На Linux дополнительно: `build-essential`, `clang`, `lld` (или `ld.lld`),
  `python3-dev`, `git`.

---

## 3. Подготовка окружения и SDK

### 3.1. Windows

1. Установите **Visual Studio Build Tools 2022** с workload «Разработка
   классических приложений на C++» (MSVC v143 + Windows SDK).
2. Установите Python 3 (галочка «Add to PATH»).
3. Установите AMBuild:

```powershell
py -3 -m pip install --user ambuild
# проверьте, что команда ambuild доступна:
ambuild --version
```

Если `ambuild` не находится, добавьте `%APPDATA%\Python\Python3xx\Scripts`
в `PATH`.

### 3.2. Linux (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install -y git python3 python3-pip clang lld make build-essential
python3 -m pip install --user ambuild
```

### 3.3. Клонирование зависимостей

Возьмём для примера папку `~/cs2dev` (на Windows — короткий путь **без
кириллицы и пробелов**, например `D:\cs2dev`; MSVC плохо переносит длинные
пути в сгенерированных protobuf-файлах):

```bash
mkdir -p ~/cs2dev && cd ~/cs2dev

# Metamod:Source 2.x вместе с сабмодулями (amtl, khook, hl2sdk-manifests)
git clone --recursive https://github.com/alliedmodders/metamod-source mmsource-2.0

# SDK для CS2 — папка должна называться hl2sdk-cs2
git clone --depth 1 -b cs2 https://github.com/alliedmodders/s2sdk hl2sdk-cs2

# Манифесты SDK (нужны AMBuildScript)
git clone --depth 1 https://github.com/alliedmodders/hl2sdk-manifests
```

Итоговая структура:

```
cs2dev/
├── hl2sdk-cs2/            ← s2sdk (ветка cs2)
├── hl2sdk-manifests/
└── mmsource-2.0/          ← metamod-source с сабмодулями
```

> **Почему не `hl2sdk`?** В `hl2sdk` ветка `cs2` содержит общие заголовки
> `public/`, но `engine2/`, `lib/interfaces` и современные заголовки CS2
> лежат в `s2sdk`. `AMBuildScript` из Metamod ищет SDK в
> `<hl2sdk-root>/hl2sdk-cs2`, поэтому просто клонируйте `s2sdk` под этим
> именем (или сделайте symlink/junction).

### 3.4. Установка Metamod:Source на сервер CS2

1. Скачайте **Metamod:Source 2.x (dev build)** с
   <https://www.metamodsource.net/downloads.php?branch=dev> (или соберите из
   `mmsource-2.0`).
2. Распакуйте архив в `game/csgo/` выделенного сервера так, чтобы появились:
   ```
   game/csgo/addons/metamod/...
   ```
3. Пропишите Metamod в `game/csgo/gameinfo.gi`: в блоке `SearchPaths`
   добавьте строку `Game csgo/addons/metamod` **выше** остальных путей
   (перед `Game csgo` / `Game core`), чтобы движок подхватил
   `metamod/bin/.../server`:
   ```
   SearchPaths
   {
       Game            csgo/addons/metamod
       Game            csgo
       Game            core
       ...
   }
   ```
4. Запустите сервер, подключитесь к его консоли (RCON/`-usercon`/tmux) и
   проверьте:
   ```
   meta list
   ```
   Должна отобразиться версия Metamod и список плагинов.

> На Linux пути регистрозависимы; следите за `game/csgo/addons/metamod` и
> `bin/linuxsteamrt64`.

---

## 4. Урок 1. Анатомия плагина Metamod

Минимальный плагин — это класс, унаследованный от `ISmmPlugin` (и, при
необходимости, `IMetamodListener`). Разберём `example_plugin/src/plugin.h`:

```cpp
#include <ISmmPlugin.h>
#include <engine2/isource2server.h>
#include <engine2/ivengineserver2.h>
#include <igameevents.h>
#include "version_gen.h"   // генерируется AMBuildScript из plugin-metadata.json

class CoursePlugin : public ISmmPlugin, public IMetamodListener {
public:
    CoursePlugin();
    bool Load(PluginId id, ISmmAPI *ismm, char *error, size_t maxlen, bool late) override;
    bool Unload(char *error, size_t maxlen) override;
    void AllPluginsLoaded() override;

    void OnLevelInit(char const *pMapName, char const *pMapEntities,
                     char const *pOldLevel, char const *pLandmarkName,
                     bool loadGame, bool background) override;
    void OnLevelShutdown() override;
    // ...
    const char *GetName() override { return PLUGIN_DISPLAY_NAME; }
    const char *GetVersion() override { return PLUGIN_FULL_VERSION; }
    // GetAuthor/GetDescription/GetURL/GetLicense/GetDate/GetLogTag ...
};
```

Ключевые моменты:

* **`PLUGIN_GLOBALVARS()`** в конце заголовка объявляет внешние глобалы
  `g_SMAPI`, `g_PLAPI`, `g_PLID` (их определения даёт `PLUGIN_SAVEVARS()` внутри
  `Load()`).
* **`PLUGIN_EXPOSE(CoursePlugin, g_ThisPlugin);`** в `.cpp` экспортирует
  Metamod-точку входа (`MetaEnginePlugin`-подобный символ). Без неё
  Metamod не увидит плагин.
* **`Load()`** — обязательный метод. Внутри:
  ```cpp
  bool CoursePlugin::Load(PluginId id, ISmmAPI *ismm, char *error, size_t maxlen, bool late) {
      PLUGIN_SAVEVARS();

      GET_V_IFACE_CURRENT(GetEngineFactory, engine, IVEngineServer,
                          INTERFACEVERSION_VENGINESERVER);
      GET_V_IFACE_CURRENT(GetEngineFactory, icvar, ICvar, CVAR_INTERFACE_VERSION);
      GET_V_IFACE_ANY(GetServerFactory, server, IServerGameDLL,
                      INTERFACEVERSION_SERVERGAMEDLL);
      GET_V_IFACE_ANY(GetServerFactory, gameclients, IServerGameClients,
                      INTERFACEVERSION_SERVERGAMECLIENTS);
      GET_V_IFACE_ANY(GetEngineFactory, g_pNetworkServerService,
                      INetworkServerService, NETWORKSERVERSERVICE_INTERFACE_VERSION);

      g_SMAPI->AddListener(this, this);   // включаем IMetamodListener
      // ... хуки, ConVar'ы ...
      return true;
  }
  ```
  Макросы `GET_V_IFACE_*` при ошибке заполняют `error`/`maxlen` и возвращают
  `false` из `Load`.
* **`Unload()`** — снимаем всё, что поставили: хуки, слушателей событий,
  таймеры. Если оставить хук на выгруженную DLL, сервер упадёт при
  следующем вызове функции.
* **`late == true`** означает, что плагин загрузили (`meta load ...`) уже
  после старта карты. В этом случае нужно вручную подхватить текущее
  состояние (например, перечитать список игроков/сущностей).
* **`IMetamodListener`** даёт колбэки `OnLevelInit`, `OnLevelShutdown`,
  `OnPluginLoad`, `OnPluginUnload`, `AllPluginsLoaded` и др. Регистрация:
  `g_SMAPI->AddListener(this, this);`.

---

## 5. Урок 2. Сборка AMBuild и установка на сервер

### 5.1. Конфигурация

Все команды выполняются из папки `example_plugin/build`:

```bash
cd 17_Плагины_CS2/example_plugin
mkdir -p build && cd build

# Linux/macOS
python3 ../configure.py -s cs2 --targets=x86_64 \
    --mms_path=$HOME/cs2dev/mmsource-2.0 \
    --hl2sdk-root=$HOME/cs2dev \
    --hl2sdk-manifests=$HOME/cs2dev/hl2sdk-manifests

# Windows (из Developer Command Prompt / x64 Native Tools)
py -3 ..\configure.py -s cs2 --targets=x86_64 ^
    --mms_path=D:\cs2dev\mmsource-2.0 ^
    --hl2sdk-root=D:\cs2dev ^
    --hl2sdk-manifests=D:\cs2dev\hl2sdk-manifests

# Сборка
ambuild
```

Вместо аргументов можно задать переменные окружения (см.
`AMBuildScript`): `MMSOURCE20` / `MMSOURCE_DEV`, `HL2SDKROOT`,
`HL2SDKMANIFESTS`, либо точечно `HL2SDKCS2=D:\cs2dev\hl2sdk-cs2`.

Полезные опции:

* `--enable-optimize` — оптимизированная сборка (`/Ox` или `-O3`);
* `--enable-debug` — отладочные символы;
* `--gen=vs --vs-version=2022` — сгенерировать Visual Studio решение;
* `-s cs2` — список SDK; для CS2 нужен только `cs2`.

### 5.2. Что делает AMBuildScript

* читает `plugin-metadata.json` (имя, алиас, версия, автор, log tag);
* генерирует `build/versioning/version_gen.h` с макросами `PLUGIN_*` и
  `versionlib.cpp` (строки `PLUGIN_FULL_VERSION` и git-хэши);
* подключает заголовки `s2sdk`, `metamod-source/core`, `khook/include`,
  `hl2sdk-manifests`;
* компилирует `src/plugin.cpp` и `s2sdk`-файлы (`memoverride.cpp`,
  `convar.cpp`) с `-DMETA_IS_SOURCE2`, `-DCS2=25` и т.д.;
* линкует готовый плагин `<name>.2.cs2` и упаковывает его через
  `PackageScript`.

> Если поменяли `.h` или `AMBuilder`, а сборка «не видит» изменений —
> удалите папку `build/<имя_плагина>` (не весь `build`, там кэш
> конфигурации) и запустите `ambuild` снова. Полного rebuild-флага у
> AMBuild нет.

### 5.3. Где лежит результат

После `ambuild`:

```
build/package/cs2/
├── addons/
│   ├── metamod/
│   │   └── cs2_course_plugin.vdf      # авто-загрузка плагина Metamod'ом
│   └── cs2_course_plugin/
│       └── bin/
│           ├── win64/cs2_course_plugin.dll
│           └── linuxsteamrt64/cs2_course_plugin.so
```

Скопируйте содержимое `package/cs2/` в `game/csgo/` сервера (сохраняя
структуру `addons/...`). Плагин загрузится автоматически через `.vdf` из
`addons/metamod/`, либо вручную:

```
meta load cs2_course_plugin
meta list
```

Проверка команд в консоли сервера:

```
mm_course_hello
mm_course_status
mm_course_enabled 0
```

Чтобы выгрузить: `meta unload course` (алиас из `plugin-metadata.json`).

---

## 6. Урок 3. ConVar'ы и консольные команды

### ConVar'ы

В Source 2 HL2SDK ConVar'ы типизированы шаблоном `CConVar<T>` (см.
`public/tier1/convar.h` и `icvar.h` в `s2sdk`). Пример из
`example_plugin/src/plugin.cpp`:

```cpp
CConVar<bool> g_courseEnabled("mm_course_enabled", FCVAR_NONE,
                              "Включён ли учебный плагин", true);

CConVar<int> g_courseFrameInterval("mm_course_frame_log_interval", FCVAR_NONE,
                                   "Как часто печатать счётчик тиков (0 — никогда)",
                                   0, true, 0, true, 100000);
```

Последние аргументы `int`-cvar'а: `hasMin, min, hasMax, max`. У `float`-cvar'а
есть перегрузка с колбэком изменения (см. официальный sample):

```cpp
void OnIntervalChanged(CConVar<float> *cvar, CSplitScreenSlot slot,
                       const float *newVal, const float *oldVal) {
    META_CONPRINTF("%s: %f -> %f\n", cvar->GetName(), *oldVal, *newVal);
}
CConVar<float> g_rate("mm_course_rate", FCVAR_NONE, "rate", 1.0f,
                      true, 0.0f, true, 10.0f, OnIntervalChanged);
```

В `Load()` обязательно:

```cpp
g_pCVar = icvar;
META_CONVAR_REGISTER(FCVAR_RELEASE | FCVAR_GAMEDLL);
```

Чтение/запись: `g_courseEnabled.Get()`, `g_courseEnabled.Set(false)`,
`g_courseEnabled.GetBool()`, `GetInt()`, `GetFloat()`, `GetString()` — в
зависимости от типа/базового интерфейса. Для доступа к **чужим** ConVar'ам
используйте `CConVarRef<T>` (типизированный) или `ConVarRefAbstract`:

```cpp
CConVarRef<int> mpLimitteams("mp_limitteams");
if (mpLimitteams.IsValidRef() && mpLimitteams.IsConVarDataAvailable()) {
    META_CONPRINTF("mp_limitteams = %d\n", mpLimitteams.Get());
}
```

### Консольные команды

Макрос `CON_COMMAND_F` создаёт команду с телом функции:

```cpp
CON_COMMAND_F(mm_course_hello, "Поздороваться из плагина", FCVAR_NONE) {
    META_CONPRINTF("[COURSE] Привет! Слот: %d, команда: %s\n",
                   context.GetPlayerSlot(), args.GetCommandString());
}

CON_COMMAND_F(mm_course_status, "Состояние плагина", FCVAR_NONE) {
    META_CONPRINTF("[COURSE] enabled=%d, tick=%llu\n",
                   g_courseEnabled.Get() ? 1 : 0,
                   static_cast<unsigned long long>(g_frameCount));
}
```

Внутри доступны:

* `context` (`const CCommandContext &`) — контекст вызова
  (`context.GetPlayerSlot()` — слот игрока или -1 для сервера);
* `args` (`const CCommand &`) — аргументы (`args.ArgC()`, `args.Arg(1)`,
  `args.GetCommandString()`).

Флаги: `FCVAR_GAMEDLL`, `FCVAR_RELEASE`, `FCVAR_CLIENT_CAN_EXECUTE` (если
команду может вызывать клиент), `FCVAR_CHEAT`, `FCVAR_PROTECTED` и т.д.
Подробнее — в `public/tier1/convar.h`.

---

## 7. Урок 4. Интерфейсы движка и сервера

Плагин общается с движком через интерфейсы — абстрактные классы с таблицей
виртуальных функций. Получить их можно из фабрик Metamod:

```cpp
ISmmAPI *ismm; // передан в Load()
// Фабрики:
GetEngineFactory;   // INetworkServerService, IVEngineServer2, ISchemaSystem, ...
GetServerFactory;   // IServerGameDLL, IServerGameClients, ...
GetFileSystemFactory;
```

Основные интерфейсы, которые нужны в 90% плагинов:

| Интерфейс | Где получить | Зачем |
|-----------|--------------|-------|
| `IServerGameDLL` | `GetServerFactory`, `INTERFACEVERSION_SERVERGAMEDLL` | `GameFrame`, `DLLInit`/`DLLShutdown`, хуки игрового цикла |
| `IServerGameClients` | `GetServerFactory`, `INTERFACEVERSION_SERVERGAMECLIENTS` | подключение/отключение игроков, `ClientCommand`, `ClientPutInServer` |
| `IVEngineServer` | `GetEngineFactory`, `INTERFACEVERSION_VENGINESERVER` | команды серверу/клиентам, утилиты (`ClientPrintf`) |
| `ICvar` | `GetEngineFactory`, `CVAR_INTERFACE_VERSION` | ConVar'ы и команды |
| `INetworkServerService` | `GetEngineFactory`, `NETWORKSERVERSERVICE_INTERFACE_VERSION` | `GetIGameServer()`, `GetGlobals()` (`CGlobalVars`: curtime, tickcount, maxplayers) |
| `INetworkMessages` | `GetEngineFactory`, `NETWORKMESSAGES_INTERFACE_VERSION` | поиск сетевых сообщений (`TextMsg`, `SayText2`, `player_death` и т.д.) |
| `IGameEventSystem` | `GetEngineFactory`, `GAMEEVENTSYSTEM_INTERFACE_VERSION` | отправка сетевых сообщений/событий (`PostEventAbstract`) |
| `IGameEventManager2` | см. урок 6 | подписка на игровые события (`player_death`, `round_start`, …) |
| `ISchemaSystem` | `GetEngineFactory`, `SCHEMASYSTEM_INTERFACE_VERSION` | поиск схемных классов и полей сущностей |
| `CGameEntitySystem` | `GameEntitySystem()` из `<gameentitysystem.h>` | доступ к сущностям сервера |
| `IFileSystem` | `GetFileSystemFactory`, `FILESYSTEM_INTERFACE_VERSION` | чтение файлов игры (конфиги, KV) |

Текущее время и глобалы сервера:

```cpp
CGlobalVars *globals = nullptr;
if (g_pNetworkServerService) {
    if (INetworkGameServer *gs = g_pNetworkServerService->GetIGameServer()) {
        globals = gs->GetGlobals();
    }
}
```

`globals` равен `nullptr` вне активной карты — всегда проверяйте.

---

## 8. Урок 5. Хуки через KHook

Metamod поставляет библиотеку **KHook** (каталог `third_party/khook`), которая
позволяет перехватывать виртуальные функции интерфейсов без ручного
патчинга vtable.

### Объявление хука

```cpp
class CoursePlugin : public ISmmPlugin {
    // KHook::Virtual<Интерфейс, Возврат, Аргументы...>
    KHook::Virtual<IServerGameDLL, void, bool, bool, bool> m_GameFrame;
    KHook::Virtual<IServerGameClients, void, CPlayerSlot, const char*, uint64,
                   const char*, const char*, bool> m_OnClientConnected;
};

CoursePlugin::CoursePlugin()
    : m_GameFrame(&IServerGameDLL::GameFrame, this, nullptr,
                  &CoursePlugin::Hook_GameFrame),
      m_OnClientConnected(&IServerGameClients::OnClientConnected, this,
                          &CoursePlugin::Hook_OnClientConnected, nullptr) {}
```

Параметры конструктора `KHook::Virtual` (как в официальном примере):

1. указатель на метод интерфейса (`&IServerGameDLL::GameFrame`);
2. `this` плагина (передаётся в колбэк как контекст);
3. pre-хук (вызывается **до** оригинала; может быть `nullptr`);
4. post-хук (вызывается **после** оригинала; может быть `nullptr`).

В `Load()` хук активируется на конкретном объекте интерфейса:

```cpp
m_GameFrame.Add(server);
m_OnClientConnected.Add(gameclients);
```

В `Unload()` — обязательно снимается:

```cpp
m_GameFrame.Remove(server);
m_OnClientConnected.Remove(gameclients);
```

### Возврат из хука

```cpp
KHook::Return<void> CoursePlugin::Hook_GameFrame(IServerGameDLL *, bool simulating,
                                                 bool firstTick, bool lastTick) {
    ++g_frameCount;
    return {KHook::Action::Ignore};   // не вмешиваемся, вызвать оригинал
}
```

* `KHook::Action::Ignore` — вызвать оригинальную функцию и вернуть её
  результат (для pre-хука) / ничего не менять (для post-хука).
* `KHook::Action::Override` — подменить возвращаемое значение (для хуков с
  возвратом):
  ```cpp
  KHook::Return<bool> Hook_ClientConnect(IServerGameClients *, CPlayerSlot slot,
                                         const char *name, uint64 xuid,
                                         const char *networkId, bool unk,
                                         CBufferString *rejectReason) {
      if (/* бан */ false) {
          return {KHook::Action::Override, false}; // отклонить подключение
      }
      return {KHook::Action::Ignore};
  }
  ```
* `KHook::Action::Supercede` — не вызывать оригинал, вернуть своё значение.

### Какие методы полезно хукать

* `IServerGameDLL::GameFrame(bool simulating, bool firstTick, bool lastTick)` —
  тик сервера (не делайте тяжёлых операций каждый тик).
* `IServerGameClients::ClientConnect` — можно отклонить подключение
  (вернуть `false`); `ClientPutInServer`, `ClientActive`,
  `ClientDisconnect`, `OnClientConnected`, `ClientCommand`,
  `ClientSettingsChanged`.
* `IServerGameClients::ClientCommand(CPlayerSlot, const CCommand&)` — можно
  перехватить `say`/`say_team` и реализовать чат-команды (`!menu`).
* `ISource2GameEntities::CheckTransmit` — управление тем, какие сущности
  реплицируются клиентам (скрытие/доп. передача данных).
* `INetworkServerService::StartupServer` — момент старта сервера/сессии.

> **Осторожно:** сигнатуры методов и порядок vtable-слотов меняются с
> обновлениями CS2 (особенно в `IServerGameClients` и `ISource2GameEntities`).
> Всегда сверяйтесь с `s2sdk` и `metamod-source` после обновления игры, а
> также тестируйте на отдельном сервере.

---

## 9. Урок 6. Игровые события (IGameEventManager2)

Игровые события — это `player_death`, `round_start`, `player_hurt`,
`bomb_planted`, `player_spawn` и др. В Source 2 они представлены
интерфейсом `IGameEventManager2` (`public/igameevents.h` из `s2sdk`).

### Слушатель

```cpp
#include <igameevents.h>

class DeathListener : public IGameEventListener2 {
public:
    void FireGameEvent(IGameEvent *event) override {
        if (std::strcmp(event->GetName(), "player_death") != 0) {
            return;
        }
        // Ключи события в CS2 — это CKV3MemberName (GameEventKeySymbol_t),
        // строковый литерал преобразуется в него автоматически.
        const CPlayerSlot victim   = event->GetPlayerSlot("userid");
        const CPlayerSlot attacker = event->GetPlayerSlot("attacker");
        const char *weapon = event->GetString("weapon", "unknown");
        const bool headshot = event->GetBool("headshot", false);

        META_CONPRINTF("[COURSE] %d убил %d из %s (headshot=%d)\n",
                       attacker.Get(), victim.Get(), weapon, headshot ? 1 : 0);
    }
};
```

`IGameEvent` умеет больше:

* `GetBool / GetInt / GetFloat / GetString / GetUint64` — значения полей;
* `GetPlayerSlot("userid")` — слот игрока (0..63, -1 если нет);
* `GetPlayerController("attacker")` / `GetPlayerPawn("attacker")` —
  `CEntityInstance*` контроллера/пешки;
* `GetEntityIndex("entityid")`, `GetEHandle(...)`, `GetEntity(...)`;
* `GetName()`, `GetID()`, `IsReliable()`, `IsLocal()`.

### Регистрация слушателя

```cpp
IGameEventManager2 *g_pGameEvents = nullptr; // получить см. ниже
DeathListener g_deathListener;

void RegisterListeners() {
    if (!g_pGameEvents) return;
    g_pGameEvents->AddListener(&g_deathListener, "player_death", true);
}
void UnregisterListeners() {
    if (g_pGameEvents) g_pGameEvents->RemoveListener(&g_deathListener);
}
```

Третий аргумент `AddListener(..., bool bServerSide)` — `true` для серверных
событий. Обязательно вызывайте `RemoveListener` в `Unload()` **до**
выгрузки DLL.

### Как получить `IGameEventManager2` в CS2

В отличие от CS:GO, в CS2 менеджер событий не выдаётся «из коробки» через
`GetEngineFactory` с известным именем интерфейса. Рабочий приём (так делает
[CS2Fixes](https://github.com/Source2ZE/CS2Fixes)) — перехватить
`IGameEventManager2::LoadEventsFromFile` и запомнить `pThis`, либо найти
объект по сигнатуре/оффсету из геймдаты:

```cpp
IGameEventManager2 *g_pGameEvents = nullptr;

KHook::Return<int> Hook_LoadEventsFromFile(IGameEventManager2 *pThis,
                                           const char *filename, bool searchAll) {
    if (!g_pGameEvents) {
        g_pGameEvents = pThis;
        RegisterListeners();   // регистрируем слушателей, как только узнали объект
    }
    return {KHook::Action::Ignore};
}
```

Хук ставится на уже существующий объект `IGameEventManager2` (его адрес
ищется через сигнатуру или через `GetEngineFactory` конкретной сборки; в
CS2Fixes это `g_pCGameEventManagerVTable` + `KHook::Virtual<IGameEventManager2,
int, const char*, bool> loadEventsFromFileHook(&IGameEventManager2::LoadEventsFromFile,
Hook_LoadEventsFromFile, nullptr);`). После загрузки карты список
слушателей может сбрасываться — перерегистрируйте их в `OnLevelInit` /
через `RegisterEventListeners()` по флагу `bRegistered`.

> Если вам нужны только события и не хочется возиться с сигнатурами —
> посмотрите CounterStrikeSharp: там `RegisterEventHandler<EventPlayerDeath>`
> доступен «из коробки». В курсе Metamod-плагинов этот урок показывает
> нижний уровень.

---

## 10. Урок 7. Сущности, схемы и оффсеты CS2

### 10.1. Доступ к системе сущностей

```cpp
#include <gameentitysystem.h>
#include <entity2/entityinstance.h>

CGameEntitySystem *entitySystem = GameEntitySystem(); // nullptr до Init / после Shutdown
if (!entitySystem) return;

// Перебор всех контроллеров игроков:
EntityInstanceByClassIter_t iter("cs_player_controller");
for (CEntityInstance *entity = iter.First(); entity != nullptr; entity = iter.Next()) {
    // entity — указатель на CBasePlayerController/CCSPlayerController
    META_CONPRINTF("[COURSE] controller: %p\n", entity);
}
```

Другие способы:

* `entitySystem->GetEntityInstance(CEntityIndex(i))` — по индексу сущности;
* `entitySystem->GetEntityIdentity(...)` — `CEntityIdentity*` (класс, имя,
  флаги, e-handle);
* `EntityInstanceByNameIter_t("name")` — поиск по `targetname`;
* `entitySystem->AddListenerEntity(listener)` — `IEntityListener`
  (`OnEntityCreated`, `OnEntitySpawned`, `OnEntityDeleted`).

Индекс сущности — `CEntityIndex`; дескриптор с поколением —
`CEntityHandle` (защищает от использования «старого» указателя после
удаления сущности). Не храните сырые `CEntityInstance*` между тиками без
проверки `IsValid()`/identity.

### 10.2. Где взять смещения полей

В CS2 нет стабильных C++-заголовков классов игры (`CBaseEntity`,
`CCSPlayerController` и т.д.) — они генерируются из схемы. Два способа:

**1) a2x/cs2-dumper** — внешний дампер, который запускается при работающей
игре и кладёт в `output/`:

* `offsets.json` — глобальные смещения (`client.dll`: `dwEntityList`,
  `dwLocalPlayerController`, `dwLocalPlayerPawn`, `dwViewMatrix`, ...);
* `client_dll.json` — классы, поля и `parent` (например,
  `CCSPlayerController` → `fields` → `m_iTeamNum`, `m_hPlayerPawn`,
  `m_iszPlayerName`, ...);
* `engine2_dll.json`, `buttons.json`, `interfaces.json`, `info.json`
  (номер сборки игры).

Скрипт из раздела `16_Читы/tools/update_cs2_offsets.py` показывает, как
автоматически скачать/скопировать вывод dumper'а и сгенерировать
C++-заголовок с константами (`cs2_dumper_defaults.hpp`).

**2) `ISchemaSystem`** — та же информация, но прямо в памяти сервера:

```cpp
ISchemaSystem *schema = nullptr;
GET_V_IFACE_ANY(GetEngineFactory, schema, ISchemaSystem,
                SCHEMASYSTEM_INTERFACE_VERSION);

if (schema) {
    CSchemaTypeScope *scope = schema->FindTypeScopeForModule("server.dll");
    if (scope) {
        SchemaClassInfoData_t *cls = scope->FindDeclaredClass("CCSPlayerController");
        if (cls) {
            for (int i = 0; i < cls->m_nFieldCount; ++i) {
                const SchemaClassFieldData_t &field = cls->m_pFields[i];
                META_CONPRINTF("%s + 0x%X\n", field.m_pszName, field.m_nOffset);
            }
        }
    }
}
```

> Точные имена типов (`CSchemaTypeScope`, `SchemaClassInfoData_t`) зависят от
> версии `s2sdk`; проверьте `public/schemasystem/schematypes.h`. Удобнее
> всего использовать готовые SDK-обёртки (например,
> [FemboyKZ/mm-utils](https://github.com/FemboyKZ/mm-utils) с
> `SCHEMA_FIELD(...)`) или генератор классов из `a2x/cs2-dumper` (`*.hpp`).

### 10.3. Чтение поля по смещению

Зная `offset` поля из dumper'а, его читают как обычное поле структуры:

```cpp
template <typename T>
T ReadField(CEntityInstance *entity, std::size_t offset) {
    return *reinterpret_cast<T *>(reinterpret_cast<std::uint8_t *>(entity) + offset);
}

// Пример: m_iTeamNum из a2x/cs2-dumper (client_dll.json -> C_BaseEntity)
// int team = ReadField<int>(entity, 0x3e7);
```

При обновлении игры смещения меняются — **никогда не хардкодьте их в
логике**: вынесите в один заголовок/JSON и обновляйте скриптом (как в
`16_Читы`). Для CS2-плагинов на сервере нужны оффсеты серверных классов
(`server.dll`), а не клиентских, поэтому для серверной логики чаще
используют `ISchemaSystem` и `server.dll`-дампы.

### 10.4. Полезные сущности CS2

| Класс | Что внутри |
|-------|------------|
| `CCSPlayerController` | слот игрока, имя, команда, статистика, ссылка на пешку (`m_hPlayerPawn`) |
| `CCSPlayerPawn` | здоровье, броня, позиция, оружие, флаги движения |
| `CCSPlayerPawnBase` | общие поля пешки |
| `CCSGameRules` / `C_CSGameRulesProxy` | правила раунда, счёт, режим |
| `CPlantedC4` | бомба: таймер, сайт, дефьюз |
| `CBaseEntity`/`CEntityInstance` | базовые поля и identity |

---

## 11. Урок 8. Сеть, чат и пользовательские сообщения

В CS2 сетевые сообщения описаны protobuf-схемами (`common/netmessages.proto`,
`game/shared/usermessages.proto`, `game/shared/cstrike15/...`) и
обрабатываются через `INetworkMessages` + `IGameEventSystem`.

### Отправка сообщения в чат

Упрощённый пример (полный вариант — в `mm-utils/game/print.cpp`, откуда
взяты вызовы):

```cpp
#include <engine2/igameeventsystem.h>
#include <networksystem/inetworkmessages.h>
#include <recipientfilter.h>
#include <usermessages.pb.h>

INetworkMessages *g_pNetworkMessages = nullptr;
IGameEventSystem *g_pGameEventSystem = nullptr;

void SendChat(int slot, const char *text) {
    if (!g_pNetworkMessages || !g_pGameEventSystem) return;

    NetMessageInfo_t *info = g_pNetworkMessages->FindNetworkMessagePartial("TextMsg");
    if (!info) return;

    CNetMessage *data = info->AllocateMessage();
    if (!data) return;

    auto *msg = data->ToPB<CUserMessageTextMsg>();
    msg->set_dest(HUD_PRINTTALK);
    msg->add_param(text);

    CRecipientFilter filter;
    filter.MakeReliable();
    filter.AddRecipient(slot);

    g_pGameEventSystem->PostEventAbstract(-1, false, &filter, info, data, 0);
    delete data;
}
```

Интерфейсы получаются в `Load()`:

```cpp
GET_V_IFACE_ANY(GetEngineFactory, g_pNetworkMessages, INetworkMessages,
                NETWORKMESSAGES_INTERFACE_VERSION);
GET_V_IFACE_ANY(GetEngineFactory, g_pGameEventSystem, IGameEventSystem,
                GAMEEVENTSYSTEM_INTERFACE_VERSION);
```

Для клиентских команд (`!команда`) можно либо ловить `ClientCommand` через
хук `IServerGameClients::ClientCommand` (см. урок 5), либо вешать хук на
`ICvar::DispatchConCommand` (так делает `mm-cs2menus`) и разбирать
`CCommand`.

> Для `SayText2` / `TextMsg` нужен proto-заголовок, сгенерированный
> `protoc` из `s2sdk` — AMBuild делает это автоматически для
> `network_connection.proto`; для `usermessages.pb.h` добавьте proto в
> `AMBuilder` (см. `binary.custom = [builder.tools.Protoc(...)]` в
> официальном примере) или используйте готовые `mm-utils`/CS2Fixes.

---

## 12. Урок 9. Обновления CS2 и выживание плагина

CS2 часто обновляется. Что ломается и как к этому готовиться:

1. **Схемные поля (netvars)** — смещения меняются почти каждым крупным
   апдейтом. Решение: генерировать константы из `a2x/cs2-dumper` или
   резолвить поля через `ISchemaSystem` по имени (устойчивее к сдвигам).
2. **Сигнатуры функций/глобальных переменных** — для CS2-плагинов частично
   решается через `ISmmAPI`/интерфейсы; для внутренних функций игры нужны
   паттерны (геймдата) и библиотека вроде
   [DynLibUtils](https://github.com/Sewer56/DynLibUtils) / сигскан.
3. **Виртуальные таблицы интерфейсов** (`IServerGameClients`,
   `ISource2GameEntities`) — Metamod обновляется вслед за игрой; используйте
   актуальный `metamod-source` и сверяйте `s2sdk` ветку `cs2`.
4. **Protobuf-сообщения** — перегенерируйте `.pb.h/.pb.cc` из актуальных
   `.proto` после обновления `s2sdk`.
5. **Хуки KHook** — при изменении сигнатуры метода компилятор укажет на
   несоответствие; не подавляйте ошибки, обновляйте объявление хука.

Практики надёжного плагина:

* проверяйте все указатели на `nullptr` (интерфейсы могут не отдаваться на
  ранней стадии загрузки или при `late` load);
* не сохраняйте указатели на сущности между картами/тиками без
  e-handle/identity;
* снимайте хуки и слушателей в `Unload()`;
* ограничивайте частоту тяжёлых операций в `GameFrame`;
* логируйте через `META_CONPRINTF` (или свой логгер) с тегом плагина;
* тестируйте на локальном выделенном сервере с `-condebug`/`-usercon`,
  а не на публичном.

---

## 13. Урок 10. Отладка, логирование и типичные ошибки

### Логирование

`META_CONPRINTF(...)` пишет в консоль сервера (формат printf). Для файловых
логов делайте свою обёртку (`std::ofstream` + мьютекс) или используйте
LoggingChannel движка. Не вызывайте `std::cout` из потоков без
синхронизации.

### Подключение отладчика

* **Windows:** соберите с `--enable-debug`, запустите сервер, подключитесь
  Visual Studio (`Debug → Attach to Process → cs2.exe`) или используйте
  `cdb`/WinDbg; символы ищите в `.pdb` рядом с DLL.
* **Linux:** `gdb -p <pid>` / `lldb -p <pid>`; соберите с `--enable-debug`.
  Для SteamRT может понадобиться `gdb` из того же окружения.

### Типичные ошибки

| Симптом | Причина / решение |
|---------|-------------------|
| `meta list` не показывает плагин | неверный путь/`.vdf`, неверная битность (нужен x64), не прописан `SearchPaths` для Metamod |
| Плагин грузится, но `Load()` возвращает `false` | один из `GET_V_IFACE_*` не нашёл интерфейс (часто из-за запуска до готовности движка); посмотрите `meta list`/консоль |
| Сервер падает при выгрузке | остались хуки/слушатели после `Unload()` или незакрытые потоки/таймеры |
| `fatal error C1083: Cannot open compiler generated file` | слишком длинный путь к `build/` (особенно на Windows) — перенесите проект в короткий путь |
| `Could not find a source copy of Metamod:Source` | не передан `--mms_path`/`MMSOURCE20` или путь не существует |
| Не находится `hl2sdk-cs2` | папка SDK должна называться именно `hl2sdk-cs2`; проверьте `--hl2sdk-root` |
| После обновления CS2 всё упало | обновите `metamod-source`, `s2sdk` (ветка `cs2`) и `hl2sdk-manifests`, перегенерируйте оффсеты |
| `CON_COMMAND_F` не компилируется/команда не находится | не задан `g_pCVar = icvar;` или не вызван `META_CONVAR_REGISTER(...)` |
| Слушатель событий не вызывается | не вызван `AddListener`, менеджер событий не получен, или список слушателей сброшен после смены карты |

### Отладочный чек-лист

1. `meta list` — плагин в списке, статус `RUN`, версия и алиас верные.
2. Команды `mm_course_hello` / `mm_course_status` работают.
3. `mm_course_frame_log_interval 100` — в консоли идут тики с картой и
   числом игроков.
4. Подключение/отключение игрока печатает `OnClientConnected`,
   `ClientPutInServer`, `ClientDisconnect`.
5. `meta unload course` — плагин выгружается без падения сервера;
   `meta load cs2_course_plugin` — снова загружается.

---

## 14. Полезные ресурсы

* Metamod:Source: <https://github.com/alliedmodders/metamod-source>
  * пример CS2-плагина: `samples/s2_sample_mm`
  * KHook: <https://github.com/Kenzzer/KHook>
* s2sdk (ветка `cs2`, современные заголовки Source 2):
  <https://github.com/alliedmodders/s2sdk>
* hl2sdk-manifests: <https://github.com/alliedmodders/hl2sdk-manifests>
* AMBuild: <https://github.com/alliedmodders/ambuild>
* a2x/cs2-dumper (оффсеты/схемы CS2): <https://github.com/a2x/cs2-dumper>
* CS2Fixes — большой открытый Metamod-плагин для CS2 (примеры хуков,
  событий, чата, сущностей): <https://github.com/Source2ZE/CS2Fixes>
* mm-utils — утилиты для Metamod-плагинов CS2 (печать в чат, игроки,
  schema-поля): <https://github.com/FemboyKZ/mm-utils>
* CounterStrikeSharp: <https://github.com/roflmuffin/CounterStrikeSharp>
* AlliedModders Wiki: <https://wiki.alliedmods.net/>

---

## 15. Задания

1. **ConVar-колбэк:** добавьте `CConVar<int> mm_course_max_players` с
   ограничителем [1; 64] и колбэком, который печатает изменение значения.
2. **Чат-команда:** перехватите `IServerGameClients::ClientCommand` и на
   `say !status` выведите `mm_course_status` только этому игроку
   (`META_CONPRINTF` пишет в консоль сервера; для ответа игроку
   используйте `SendChat` из урока 8).
3. **Событие:** зарегистрируйте слушатель `player_death` и ведите счёт
   убийств по слотам в массиве `int g_kills[64]`; выводите топ-3 командой
   `mm_course_top`.
4. **Сущности:** через `EntityInstanceByClassIter_t("cs_player_controller")`
   посчитайте количество контроллеров на карте и выведите в
   `mm_course_status`.
5. **Безопасная выгрузка:** убедитесь, что после `meta unload course` и
   повторного `meta load cs2_course_plugin` не остаётся висячих хуков и
   двойных регистраций слушателей.
6. **Обновление оффсетов:** сгенерируйте заголовок из `a2x/cs2-dumper`
   скриптом из `16_Читы/tools/update_cs2_offsets.py` и сравните смещения
   `m_iTeamNum`/`m_iHealth` с тем, что отдаёт `ISchemaSystem` на вашем
   сервере.

Удачи в разработке плагинов! Если сервер упал — читайте `meta list`,
консоль и стек в отладчике: 90% проблем видны сразу.
