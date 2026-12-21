# Пример плагина курса 17_Плагины_CS2

Это учебный Metamod:Source плагин для CS2 (Windows/Linux x86_64), основанный
на официальном `samples/s2_sample_mm` из
[alliedmodders/metamod-source](https://github.com/alliedmodders/metamod-source)
(public domain) и дополненный комментариями и примерами.

Что внутри `src/plugin.cpp`:

* получение интерфейсов `IVEngineServer`, `ICvar`, `IServerGameDLL`,
  `IServerGameClients`, `INetworkServerService`;
* `CConVar<bool>` / `CConVar<int>`: `mm_course_enabled`,
  `mm_course_frame_log_interval`;
* `CON_COMMAND_F`: `mm_course_hello`, `mm_course_status`;
* хуки `GameFrame`, `OnClientConnected`, `ClientPutInServer`, `ClientDisconnect`
  через `KHook::Virtual`;
* `IMetamodListener`: `OnLevelInit` / `OnLevelShutdown`;
* корректное снятие хуков в `Unload()`.

## Сборка

Полная инструкция по установке зависимостей — в
[../README.md](../README.md) (уроки 1–4). Кратко:

```bash
# 1. Зависимости (пример для Linux/macOS; на Windows — Developer Command Prompt)
mkdir -p ~/cs2dev && cd ~/cs2dev
git clone --recursive https://github.com/alliedmodders/metamod-source mmsource-2.0
git clone --depth 1 -b cs2 https://github.com/alliedmodders/s2sdk hl2sdk-cs2
git clone --depth 1 https://github.com/alliedmodders/hl2sdk-manifests
python3 -m pip install --user ambuild

# 2. Сборка плагина
cd /path/to/Full-Cpp-Course-RUS/17_Плагины_CS2/example_plugin
mkdir -p build && cd build
python3 ../configure.py -s cs2 --targets=x86_64 \
    --mms_path=$HOME/cs2dev/mmsource-2.0 \
    --hl2sdk-root=$HOME/cs2dev \
    --hl2sdk-manifests=$HOME/cs2dev/hl2sdk-manifests
ambuild
```

> На Windows путь к `hl2sdk-cs2` должен быть ASCII и по возможности коротким:
> `configure.py` ищет SDK в `<hl2sdk-root>/hl2sdk-cs2`, а `s2sdk` клонируется
> именно в папку с таким именем.

Результат появится в `build/package/cs2/`:

```
addons/
  metamod/
    cs2_course_plugin.vdf
  cs2_course_plugin/
    bin/win64/cs2_course_plugin.dll     # или linuxsteamrt64/cs2_course_plugin.so
```

Скопируйте `addons/` в `game/csgo/` выделенного сервера CS2 (или
`csgo/addons/` в зависимости от layout сервера), проверьте
`meta list` в консоли сервера. После загрузки доступны команды:

```
mm_course_hello
mm_course_status
mm_course_enabled 1
mm_course_frame_log_interval 100
```

## Полезные файлы

* `plugin-metadata.json` — имя, алиас, описание, версия (используется
  `AMBuildScript` для генерации `version_gen.h` и имени бинарника);
* `AMBuildScript`, `AMBuilder`, `PackageScript`, `configure.py` — система
  сборки AMBuild (взята из официального примера без изменений);
* `src/plugin.h`, `src/plugin.cpp` — исходники плагина.
