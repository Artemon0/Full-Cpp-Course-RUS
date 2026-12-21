# 💉 Раздел 14: Инъекции в процесс — LoadLibrary, APC, Early Bird, Thread Hijack, Manual Map

> **Границы применимости.** Раздел создан для обучения системному
> программированию и тестированию **своих** приложений (отладка, плагины,
> оверлеи, исследования). Внедрение кода в чужие процессы без разрешения
> владельца может нарушать закон и правила сервисов; многопользовательские
> игры с античитами (CS2, CS:GO, Valorant и др.) — отдельная зона, где
> инъекции приводят к блокировкам. Ответственность за использование лежит
> на вас.

В прошлой версии лаборатория умела только `CreateRemoteThread + LoadLibrary`
и только в собственный дочерний процесс. Теперь `lab_injector` показывает
**шесть рабочих способов инъекции** (плюс `LD_PRELOAD`/`DYLD_INSERT_LIBRARIES`
на POSIX) и умеет работать как с встроенной целью `lab_target`, так и с
произвольным процессом по `--pid` / `--process` (для ваших собственных
задач).

---

## 📚 Что внутри

| Файл | Назначение |
|------|------------|
| `lab_target.cpp` | Учебная цель: консольный процесс, живёт N секунд; на Windows создаёт два потока в alertable-ожидании (`SleepEx(TRUE)`) с именем `lab_alertable_worker` |
| `lab_plugin.cpp` | Учебная DLL/SO: статический конструктор пишет marker-файл (`loaded pid=... reason=static_constructor`), экспортирует `lab_plugin_magic()` / `lab_plugin_message()` |
| `lab_injector.cpp` | Инжектор: 6 способов на Windows, `LD_PRELOAD`/`DYLD_INSERT_LIBRARIES` на POSIX, CLI, проверка загрузки по marker/списку модулей |
| `injection_methods.h` | Перечисление методов, парсинг имён, человекочитаемые описания |
| `manual_map.h/.cpp` | Ручной PE-маппер x64 DLL: секции, релокации, импорты, права страниц, вызов точки входа |
| `CMakeLists.txt` | Сборка и тесты (`ctest -R injection_lab`) |

---

## 🚀 Использование

```text
lab_injector [опции]

  --method <name>   способ внедрения (см. --list-methods)
  --pid <pid>       внедрить в уже запущенный процесс
  --process <exe>   найти процесс по имени (например, notepad.exe)
  --dll <path>      какую DLL внедрять (по умолчанию lab_plugin рядом)
  --seconds <n>     сколько секунд живёт lab_target (по умолчанию 8)
  --list-methods    показать все способы
  --help            справка
```

Способы (`--method`):

| Имя | Механизм | Windows | POSIX |
|-----|----------|---------|-------|
| `loadlibrary` | `CreateRemoteThread(LoadLibraryW)` | ✅ | — |
| `ntcreatethreadex` | `NtCreateThreadEx(LoadLibraryW)` | ✅ | — |
| `apc` | `QueueUserAPC(LoadLibraryW)` в alertable-поток | ✅ | — |
| `earlybird` | `CreateProcess(CREATE_SUSPENDED)` + APC + `ResumeThread` | ✅ | — |
| `threadhijack` | `SuspendThread` + `SetThreadContext(RIP=shellcode)` + `ResumeThread` | ✅ | — |
| `manualmap` | Ручное отображение PE-образа в память цели | ✅ | — |
| `ld_preload` | `LD_PRELOAD` / `DYLD_INSERT_LIBRARIES` при запуске child | — | ✅ |

Примеры (Windows):

```powershell
# Классика: инжектор сам запускает lab_target и внедряет lab_plugin
.\lab_injector.exe
.\lab_injector.exe --method manualmap
.\lab_injector.exe --method threadhijack --seconds 8
.\lab_injector.exe --method earlybird

# Внедрение в уже запущенный процесс (свой тестовый процесс)
.\lab_injector.exe --method loadlibrary --pid 1234 --dll C:\path\my.dll
.\lab_injector.exe --method manualmap --process myapp.exe --dll C:\path\my.dll
```

Без `--pid`/`--process` инжектор ждёт marker-файл от `lab_plugin` (у
`lab_target` файл создаётся в папке сборки) и завершает дочерний процесс
сразу после проверки. Для внешнего процесса marker не проверяется: для
методов с `LoadLibrary` успех определяется по появлению DLL в списке
модулей процесса, для `manualmap` — по ненулевому коду возврата точки
входа.

Сборка и тесты из корня курса:

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build -R injection_lab --output-on-failure
```

На Windows CTest запускает 6 тестов: `injection_lab_loadlibrary`,
`injection_lab_ntcreatethreadex`, `injection_lab_apc`,
`injection_lab_earlybird`, `injection_lab_threadhijack`,
`injection_lab_manualmap`. На Linux/macOS — один тест
`injection_lab` (`ld_preload`).

---

## 🧠 Способы внедрения: как работают и когда нужны

### 1. `CreateRemoteThread` + `LoadLibraryW` (`--method loadlibrary`)

Классическая схема:

1. `OpenProcess` с правами `PROCESS_CREATE_THREAD | PROCESS_VM_OPERATION |
   PROCESS_VM_WRITE | PROCESS_VM_READ | PROCESS_QUERY_INFORMATION`.
2. `VirtualAllocEx` + `WriteProcessMemory` — кладём в цель
   wide-строку с путём к DLL.
3. `CreateRemoteThread(..., LoadLibraryW, remotePath, ...)` — создаём в цели
   поток, который начинает выполнение с `LoadLibraryW(путь)`. Адрес
   `LoadLibraryW` берётся из `kernel32.dll` текущего процесса: системные
   DLL одной разрядности в пределах сессии Windows отображаются по одним и
   тем же адресам.
4. Ждём завершения потока; `GetExitCodeThread` возвращает HMODULE
   (0 — ошибка). `LoadLibrary` сам вызывает `DllMain` и статические
   конструкторы, после чего DLL появляется в PEB (списке модулей).

**Когда нужен:** самый простой и универсальный способ загрузить обычную
DLL в процесс, где разрешено создание потоков и `LoadLibrary` не
перехвачен/не заблокирован (отладка, моды, оверлеи, плагины).

**Ограничения/детект:** создаётся новый поток (`PsSetCreateThreadNotifyRoutine`
в ядре это видит), DLL видна в списке модулей, `LoadLibraryW` легко
перехватить/заблокировать. EDR/античиты часто ловят именно этот метод.

### 2. `NtCreateThreadEx` + `LoadLibraryW` (`ntcreatethreadex`)

То же самое, но поток создаётся напрямую через нативную функцию
`ntdll!NtCreateThreadEx` (динамически через `GetProcAddress`), минуя
user-mode обёртку `kernel32!CreateRemoteThread`. Полезно, если
`CreateRemoteThread` перехвачен (хук/детур) в целевом или своём процессе
или нужно передать флаги создания потока.

**Когда нужен:** когда user-mode хук на `CreateRemoteThread` мешает
отладке/внедрению, либо для более «чистого» вызова нативного API.

**Ограничения:** суть та же — новый поток + модуль в списке; работают
те же kernel-mode коллбэки и сканирование PEB. `NtCreateThreadEx` может
быть недоступна/запрещена в будущих версиях Windows.

### 3. `QueueUserAPC` (`apc`)

Вместо создания нового потока в очередь одного из потоков цели ставится
APC (асинхронный вызов процедуры): `QueueUserAPC((PAPCFUNC)LoadLibraryW,
hThread, (ULONG_PTR)remotePath)`. APC выполнится, только когда поток
окажется в **alertable-ожидании**: `SleepEx(..., TRUE)`,
`WaitForSingleObjectEx(..., TRUE)`, `MsgWaitForMultipleObjectsEx(...,
TRUE)`, `SignalObjectAndWait` и т.п.

В лаборатории `lab_target` специально создаёт потоки с именем
`lab_alertable_worker`, которые крутят `SleepEx(200, TRUE)` — инжектор
ставит APC во все потоки цели, и рабочие потоки его выполняют. (Потоки
пула/системные потоки не годятся: перехват или APC в них ведёт себя
непредсказуемо — мы это увидели на практике при отладке thread hijacking.)

**Когда нужен:** когда создание нового потока подозрительно/запрещено, а в
цели есть поток в alertable-ожидании; часто применяется вместе с Early
Bird (до старта процесса) и для «тихих» инъекций без нового потока.

**Ограничения:** зависит от поведения цели (наличие alertable wait);
APC может выполниться не сразу; если поток никогда не входит в alertable-
ожидание — не сработает. Память с путём нельзя освобождать до выполнения
APC.

### 4. Early Bird APC (`earlybird`)

`CreateProcess` с флагом `CREATE_SUSPENDED` создаёт процесс, но его главный
поток ещё не начал выполнение. Инжектор:

1. `VirtualAllocEx` + `WriteProcessMemory` — путь к DLL в адресном
   пространстве нового процесса;
2. `QueueUserAPC(LoadLibraryW, process.hThread, remotePath)` — APC в
   главный поток;
3. `ResumeThread` — при старте потока ядро доставляет APC **до** точки
   входа процесса (до `main`/`DllMain` exe).

**Когда нужен:** инъекция до инициализации приложения: перехват ранних
вызовов, подмена/хуки API, инструментация, отладка загрузки; в
безопасности — классический приём малвари и приём для раннего мониторинга.

**Ограничения:** работает только для процесса, который вы сами создаёте
(`CREATE_SUSPENDED`), т.е. не для уже запущенного чужого процесса. Многие
AV/EDR помечают `CREATE_SUSPENDED + QueueUserAPC + ResumeThread` как
подозрительный паттерн.

### 5. Thread hijacking (`threadhijack`)

Новый поток не создаётся. Инжектор:

1. находит подходящий поток цели (в лаборатории — поток с именем
   `lab_alertable_worker`);
2. `SuspendThread`, `GetThreadContext` — сохраняет исходный контекст;
3. пишет в цель shellcode:
   ```asm
   mov rcx, remotePath      ; указатель на wide-строку с путём к DLL
   mov rax, LoadLibraryW
   and rsp, -16             ; выравниваем стек под x64 ABI
   sub rsp, 0x20            ; shadow space
   call rax
   jmp $                    ; ждём, пока инжектор восстановит контекст
   ```
4. `SetThreadContext`: `Rip = shellcode`, `ResumeThread` — поток выполняет
   shellcode и вызывает `LoadLibraryW`;
5. после проверки загрузки — `SuspendThread`, `SetThreadContext` с
   исходным контекстом, `ResumeThread` — поток продолжает свою работу как
   ни в чём не бывало.

**Когда нужен:** когда создание нового потока блокируется/палится, а нужно
выполнить код в контексте уже существующего потока (например, shellcode в
потоке цели). Часто используется для запуска shellcode без DLL.

**Ограничения и грабли (проверено на практике):**

* нельзя перехватывать поток, который держит loader lock (например, главный
  поток во время загрузки DLL/CRT) — вызов `LoadLibraryW` из того же потока
  приведёт к вечному ожиданию; дождитесь инициализации цели;
* нельзя выбирать случайный поток из пула (thread pool): у таких потоков
  контекст/состояние может привести к странным ошибкам (`LoadLibraryW`
  возвращает 0 с `ERROR_INVALID_PARAMETER`), а только что созданный поток
  может ещё не успеть выполниться — перехват до его первого запуска не
  сработает;
* нужно сохранять и восстанавливать контекст (иначе поток улетит в
  `jmp $`), выравнивать стек под x64 ABI и помнить, что `syscall`
  использует `RCX`/`R11`;
* код x64-специфичен (в примере — только x64).

### 6. Manual map (`manualmap`)

Ручное отображение PE-образа (DLL) в память процесса **без**
`LoadLibrary`/`LdrLoadDll`:

1. читаем DLL-файл в буфер;
2. проверяем `MZ`, `PE\0\0`, `OptionalHeader.Magic == PE32+` (x64),
   `Machine == AMD64`;
3. создаём локальную копию образа `SizeOfImage` байт: копируем заголовки
   (`SizeOfHeaders`) и каждую секцию (`PointerToRawData` → `VirtualAddress`);
4. `VirtualAllocEx` в цели под `SizeOfImage` (сначала пробуем
   предпочтительную `ImageBase`, иначе — любое место);
5. если база отличается — применяем **релокации**
   (`IMAGE_DIRECTORY_ENTRY_BASERELOC`: `DIR64`, `HIGHLOW`);
6. разрешаем **импорты** (`IMAGE_DIRECTORY_ENTRY_IMPORT`): для каждой
   библиотеки `LoadLibraryA` в инжекторе + `GetProcAddress` по имени или
   ординалу, адрес пишем в IAT локальной копии;
7. `WriteProcessMemory` готового образа в цель;
8. `VirtualProtectEx` по секциям: `PAGE_EXECUTE_READ` для кода,
   `PAGE_READWRITE` для данных, `PAGE_READONLY` для `.rdata`/заголовков;
9. вызываем **точку входа** (`AddressOfEntryPoint + remoteBase`) с
   аргументами `(hinst = remoteBase, fdwReason = DLL_PROCESS_ATTACH,
   lpvReserved = nullptr)`.

Пункт 9 в `manual_map.cpp` сделан через маленький shellcode-стаб
(потому что `CreateRemoteThread` передаёт в `RCX` только один параметр, а
`DllMainCRTStartup`/`_DllMainCRTStartup` ждёт три):

```asm
mov rcx, remoteBase
mov edx, 1               ; DLL_PROCESS_ATTACH
xor r8d, r8d
sub rsp, 0x28
mov rax, entryPoint
call rax                 ; возвращает BOOL в RAX
add rsp, 0x28
ret
```

После этого `LoadLibrary`/CRT инициализируют DLL, выполняются статические
конструкторы (в `lab_plugin` — запись marker-файла), а сама DLL **не
попадает в список модулей процесса** (PEB `Ldr`): `GetModuleHandle` её не
видит, `EnumProcessModules` тоже.

**Когда нужен:** когда нельзя/не хочется регистрировать DLL в PEB и
вызывать `LoadLibrary` (хуки на `LoadLibrary`/`LdrLoadDll`, file-based
детект, желание не светить модуль в списке). Классика для внешних
оверлеев/читов и для исследовательских нагрузок; manual map — основа
reflective DLL (у которой ещё есть собственный загрузчик).

**Ограничения нашей реализации (честно):**

* только x64 PE;
* **TLS-колбэки не выполняются** (если DLL использует TLS — их нужно
  вызвать отдельно);
* **delay-load импорты не обрабатываются** (`IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT`);
* импорты резолвятся через `LoadLibraryA/GetProcAddress` **инжектора**,
  поэтому корректно работает для системных DLL (kernel32, msvcrt, ...) —
  для пользовательских DLL с особыми зависимостями может понадобиться
  резолв в контексте цели;
* экспорты отображённой DLL не регистрируются, `GetProcAddress` по имени
  модуля её не найдёт; `DllMain(DLL_PROCESS_DETACH)` при выгрузке не
  вызывается (нужно освобождать память и вызывать Detach вручную);
* права страниц выставляются по `Characteristics` секций; некоторые
  протекторы/упаковщики требуют большего;
* всё ещё создаётся поток для вызова точки входа (его видно kernel-mode
  коллбэками), а память с `PAGE_EXECUTE_READWRITE`/необычными регионами
  можно найти сканированием (MEM_PRIVATE + RWX и т.п.).

---

## 📋 Другие способы инъекции (когда и зачем)

| Способ | Как работает | Когда нужен | Замечания |
|--------|--------------|-------------|-----------|
| `SetWindowsHookEx` | Хук на окно/поток чужого GUI-процесса заставляет `user32` загрузить вашу DLL в процесс, где есть message loop | GUI-приложения, оверлеи, хуки ввода; не нужен `CreateRemoteThread` | Работает только с GUI-потоками того же рабочего стола; DLL должна экспортировать hook-процедуру (`WH_GETMESSAGE`, `WH_KEYBOARD`, `WH_CBT`); зависит от разрядности и integrity level (UIPI); глобальные хуки давно ограничены |
| `AppInit_DLLs` + `LoadAppInit_DLLs` | Запись в `HKLM\...\Windows\CurrentVersion\Windows`; `user32` грузит DLL во все GUI-процессы при старте | Глобальная инъекция при старте (легаси, тесты совместимости) | Требует прав администратора и перезагрузки/перелогина; в современных Windows отключено по умолчанию, требует подписи; тривиально детектится |
| DLL hijacking / planting | Подмена DLL, которую программа ищет по неполному пути (`LoadLibrary("foo.dll")` без каталога), или подмена рядом с exe | Когда у цели есть уязвимость поиска DLL и есть доступ к каталогу/`PATH` | Зависит от конкретной программы; защита — `SetDefaultDllDirectories`, `LOAD_LIBRARY_SEARCH_SYSTEM32`, полный путь + подпись |
| IFEO (Image File Execution Options) | `Debugger`/`VerifierDlls` в реестре для имени exe — отладчик или verifier DLL стартует вместе с процессом | Отладка запуска, перехват старта, тестирование | Нужны права администратора; легко обнаружить в реестре; `Debugger` заменяет запуск, а не только добавляет DLL |
| COM hijacking | Подмена CLSID в `HKCU\Software\Classes` — DLL грузится как COM-сервер при обращении приложения | Персистентность/инъекция в момент загрузки COM-объекта | Требует, чтобы приложение создавало конкретный COM-объект; детектится проверкой реестра |
| Process hollowing / ghosting / doppelgänging | Создать процесс приостановленным, распаковать/заменить его образ (секцию/PEB), возобновить | Запуск произвольного PE под видом доверенного процесса, обход allowlist | Очень шумно для EDR; сложно; в курсе только обзор |
| Reflective DLL injection | DLL сама содержит загрузчик (рефлексивный PE-лоадер), который отображает её из памяти | Хочет свою DLL без файла на диске и без `LoadLibrary` | Частный случай manual map; нужен рефлексивный лоадер (например, sRDI) |
| `ptrace` + shellcode (Linux) | `PTRACE_ATTACH`, запись shellcode с вызовом `dlopen`/syscall в память, `PTRACE_SETREGS`/`PTRACE_CONT` | Linux-процессы, отладка/инъекции | Нужны права (`kernel.yama.ptrace_scope`), архитектурозависимый код (x86_64/aarch64); в курсе не реализовано |
| `LD_PRELOAD` / `DYLD_INSERT_LIBRARIES` | Переменная окружения — динамический загрузчик подключает библиотеку **при запуске** процесса | Свои дочерние процессы, тесты, подмена функций на старте | Не инъекция в уже запущенный процесс; на macOS блокируется SIP/hardened runtime; в лаборатории используется для POSIX |
| `/etc/ld.so.preload`, `memfd` + `dlopen` | Глобальная подгрузка на Linux / выполнение кода из памяти | Свои системы, исследования | Требуют root / особых условий |

### Почему на POSIX в лаборатории только `LD_PRELOAD`

`lab_injector` на Linux/macOS запускает дочерний `lab_target` с
переменной `LD_PRELOAD` (Linux) или `DYLD_INSERT_LIBRARIES` (macOS) — это
наглядно показывает подключение библиотеки динамическим загрузчиком. Для
внедрения в уже работающий процесс на Linux нужен `ptrace` + машинный код
вызова `dlopen` (или записи в GOT/PLT); на macOS — Mach API с
`task_for_pid`/`thread_create_running` и entitlements. Эти техники
архитектурозависимы и оставлены для самостоятельного изучения.

---

## 🛡️ Как от этого защищаться

* **Проверка модулей:** `EnumProcessModulesEx`, `/proc/self/maps`,
  `_dyld_image_count` — искать неожиданные DLL/SO вне системных каталогов и
  неподписанные модули.
* **Контроль целостности памяти:** сверка диапазонов исполняемых страниц с
  картой легитимных модулей; поиск `MEM_PRIVATE` + `PAGE_EXECUTE_*`
  регионов (manual map, shellcode).
* **Проверка потоков:** новые потоки, стартующие не из адресов
  загруженных модулей (`CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD)` +
  `NtQueryInformationThread(ThreadQuerySetWin32StartAddress)`), подозрительны.
* **Хуки/коллбэки ядра:** `PsSetCreateThreadNotifyRoutineEx`,
  `PsSetLoadImageNotifyRoutine` (для загрузки образов), `ObRegisterCallbacks`
  (защита handle), ETW/EDR-телеметрия.
* **Безопасная загрузка DLL:** полные пути, `LoadLibraryEx` с
  `LOAD_LIBRARY_SEARCH_SYSTEM32`, `SetDefaultDllDirectories`, проверка
  подписи.
* **Минимизация прав:** запуск не от администратора, AppContainer,
  песочницы, PPL для критичных процессов, на Linux — `ptrace_scope`,
  seccomp, AppArmor/SELinux; на macOS — SIP, hardened runtime, нотаризация.
* **Античиты** используют драйверы ядра, сканирование памяти и эвристики;
  для мультиплеера это отдельная гонка вооружений, и в учебном курсе она
  не рассматривается.

---

## 📝 Задания

1. **Свой shellcode:** в `threadhijack` замените вызов `LoadLibraryW` на
   вызов `lab_plugin_magic()` после `LoadLibraryW` (или на `MessageBoxW`) —
   не забудьте про стек и восстановление контекста.
2. **Manual map + экспорт:** добавьте в `manual_map.cpp` вызов
   `DllMain(DLL_PROCESS_DETACH)`/освобождение памяти по команде и проверьте,
   что `lab_plugin` не появляется в `EnumProcessModules`.
3. **TLS-колбэки:** реализуйте вызов TLS-callback'ов для manual map
   (`IMAGE_DIRECTORY_ENTRY_TLS` → `AddressOfCallbacks`) и проверьте на DLL с
   `thread_local` объектом.
4. **Определение инъекции:** напишите утилиту, которая для заданного PID
   выводит список потоков с их стартовыми адресами и список модулей;
   проверьте, какие из 6 методов какие следы оставляют.
5. **APC без alertable-потока:** уберите `SleepEx(..., TRUE)` в
   `lab_target` и объясните, почему `--method apc` перестаёт работать;
   предложите, как заставить поток войти в alertable-состояние без изменения
   цели (подсказка: `QueueUserAPC` + `NtAlertThread`? подумайте, что это
   даёт).
6. **32-битный manual map:** обсудите отличия (релокации `HIGHLOW`,
   вызов `DllMain` через `stdcall`, адресное пространство WOW64).
