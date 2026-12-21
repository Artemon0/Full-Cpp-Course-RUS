/*
 * ============================================================================
 * Раздел 13: Мини-трейнер «Поиск и изменение значений в памяти»
 * ============================================================================
 * Учебный аналог простейшего сканера памяти (как в Cheat Engine):
 *   - находит в памяти процесса 4-байтовые целые числа;
 *   - фильтрует кандидатов после изменения значения;
 *   - читает и записывает значения по адресу.
 *
 * ⚠️ ОТКАЗ ОТ ОТВЕТСТВЕННОСТИ
 * Инструмент создан исключительно для обучения и разрешён только для:
 *   1) собственных процессов (режим demo / self-test и свои программы);
 *   2) одиночных офлайн-игр (например, учебной игры game_target).
 * Использование для многопользовательских игр, обхода античитов, чужих
 * сервисов и любых систем без разрешения владельца ЗАПРЕЩЕНО. В программе
 * есть список заблокированных многопользовательских процессов (CS2, CS:GO,
 * Dota 2, Valorant и др.), но он не является защитой — не пытайтесь его
 * обходить. Ответственность за использование целиком лежит на пользователе.
 *
 * Использование:
 *   trainer            — интерактивный режим (с подтверждением согласия)
 *   trainer --demo     — автоматический самотест на собственном процессе
 * ============================================================================
 */

#include "process_memory.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#  include <windows.h>
#endif

static void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

static std::string trim(const std::string &text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

static std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

static std::string hexAddress(std::uintptr_t address) {
    std::ostringstream ss;
    ss << "0x" << std::hex << std::uppercase << address;
    return ss.str();
}

static bool parseAddress(const std::string &text, std::uintptr_t &out) {
    std::string s = trim(text);
    if (s.size() > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s = s.substr(2);
    }
    if (s.empty()) {
        return false;
    }
    try {
        std::size_t pos = 0;
        const unsigned long long value = std::stoull(s, &pos, 16);
        if (pos != s.size()) {
            return false;
        }
        out = static_cast<std::uintptr_t>(value);
        return true;
    } catch (...) {
        return false;
    }
}

static bool parseInteger(const std::string &text, int &out) {
    try {
        std::size_t pos = 0;
        const long long value = std::stoll(trim(text), &pos, 0);
        if (pos != trim(text).size() || value < -2147483648LL || value > 2147483647LL) {
            return false;
        }
        out = static_cast<int>(value);
        return true;
    } catch (...) {
        return false;
    }
}

// Поиск 4-байтовых целых (int) в читаемых и записываемых регионах процесса.
static std::vector<std::uintptr_t> scanForInt(const ProcessMemory &memory, int target,
                                              std::string *error) {
    std::vector<std::uintptr_t> found;
    const std::vector<MemoryRegion> regions = memory.regions(error);
    if (!error->empty()) {
        return found;
    }

    constexpr std::size_t kChunkSize = 1u << 20;  // 1 МиБ
    constexpr std::size_t kMaxCandidates = 200000;
    std::vector<unsigned char> buffer(kChunkSize);

    for (const MemoryRegion &region : regions) {
        if (!region.readable || !region.writable) {
            continue;
        }
        const std::uintptr_t regionSize = region.end - region.start;
        if (regionSize == 0 || regionSize > (std::uintptr_t{512} << 20)) {
            continue;  // пропускаем гигантские регионы
        }

        for (std::uintptr_t offset = 0; offset < regionSize; offset += kChunkSize) {
            const std::size_t toRead = static_cast<std::size_t>(
                std::min<std::uintptr_t>(kChunkSize, regionSize - offset));
            std::string readError;
            if (!memory.read(region.start + offset, buffer.data(), toRead, &readError)) {
                continue;
            }
            for (std::size_t i = 0; i + sizeof(int) <= toRead; i += sizeof(int)) {
                int value = 0;
                std::memcpy(&value, buffer.data() + i, sizeof(value));
                if (value == target) {
                    found.push_back(region.start + offset + i);
                    if (found.size() >= kMaxCandidates) {
                        return found;
                    }
                }
            }
        }
    }
    return found;
}

static void printCandidates(const ProcessMemory &memory,
                            const std::vector<std::uintptr_t> &candidates,
                            std::size_t limit = 16) {
    const std::size_t count = std::min(limit, candidates.size());
    for (std::size_t i = 0; i < count; ++i) {
        int value = 0;
        std::string error;
        const bool ok = memory.readValue(candidates[i], value, &error);
        std::cout << "  [" << i << "] " << hexAddress(candidates[i]) << " = ";
        if (ok) {
            std::cout << value << "\n";
        } else {
            std::cout << "? (" << error << ")\n";
        }
    }
    if (candidates.size() > count) {
        std::cout << "  ... и ещё " << (candidates.size() - count) << " адресов\n";
    }
}

// ---------------------------------------------------------------------------
// Автоматический самотест на собственном процессе
// ---------------------------------------------------------------------------
static bool runSelfTest() {
    static volatile int demoGold = 1337;
    static volatile int demoHp = 100;

    std::cout << "=== Самотест: сканирование и изменение собственной памяти ===\n\n";

    ProcessMemory memory;
    std::string error;
    if (!memory.open(ProcessMemory::selfPid(), AccessMode::ReadWrite, &error)) {
        std::cerr << "Не удалось открыть собственный процесс: " << error << "\n";
        return false;
    }

    std::cout << "1) Сканируем память на значение demoGold = " << demoGold << "...\n";
    std::vector<std::uintptr_t> candidates = scanForInt(memory, demoGold, &error);
    if (!error.empty()) {
        std::cerr << "Ошибка сканирования: " << error << "\n";
        return false;
    }
    std::cout << "   Найдено кандидатов: " << candidates.size() << "\n";
    if (candidates.empty()) {
        std::cerr << "   ОШИБКА: значение не найдено (оптимизация компилятора?)\n";
        return false;
    }

    // «Игра» изменила значение — отфильтровываем кандидатов.
    const int changedValue = 4242;
    demoGold = changedValue;
    (void)demoHp;

    std::cout << "2) Значение изменилось на " << changedValue
              << ". Фильтруем кандидатов...\n";
    std::vector<std::uintptr_t> filtered;
    for (std::uintptr_t address : candidates) {
        int value = 0;
        if (memory.readValue(address, value) && value == changedValue) {
            filtered.push_back(address);
        }
    }
    std::cout << "   Осталось кандидатов: " << filtered.size() << "\n";
    printCandidates(memory, filtered, 8);

    // При сканировании собственного процесса в памяти могут остаться временные
    // копии значения (буфер сканера, стек). Меняем значение ещё раз и снова
    // фильтруем, чтобы отсечь такие копии.
    const int finalScanValue = 5555;
    demoGold = finalScanValue;
    std::cout << "3) Значение изменилось на " << finalScanValue
              << ". Фильтруем ещё раз...\n";
    std::vector<std::uintptr_t> finalCandidates;
    for (std::uintptr_t address : filtered) {
        int value = 0;
        if (memory.readValue(address, value) && value == finalScanValue) {
            finalCandidates.push_back(address);
        }
    }
    std::cout << "   Осталось кандидатов: " << finalCandidates.size() << "\n";
    printCandidates(memory, finalCandidates, 8);

    if (finalCandidates.empty()) {
        std::cerr << "   ОШИБКА: после фильтрации не осталось адресов\n";
        return false;
    }

    // Адрес настоящей переменной (на случай, если кандидатов всё ещё несколько).
    const auto realAddress =
        reinterpret_cast<std::uintptr_t>(const_cast<int *>(&demoGold));
    std::uintptr_t address = finalCandidates.front();
    for (std::uintptr_t candidate : finalCandidates) {
        if (candidate == realAddress) {
            address = candidate;
            break;
        }
    }

    // Записываем новое значение по найденному адресу.
    const int newValue = 9001;
    std::cout << "4) Выбран адрес " << hexAddress(address)
              << (address == realAddress ? " (совпадает с &demoGold)" : "")
              << ". Записываем " << newValue << "...\n";

    int before = 0;
    if (!memory.readValue(address, before, &error)) {
        std::cerr << "   Ошибка чтения: " << error << "\n";
        return false;
    }
    if (!memory.writeValue(address, newValue, &error)) {
        std::cerr << "   Ошибка записи: " << error << "\n";
        return false;
    }

    int after = 0;
    const bool readBack = memory.readValue(address, after, &error);
    const bool actualChanged = (demoGold == newValue);

    std::cout << "   Было: " << before << " -> записано: " << newValue
              << " -> прочитано: " << (readBack ? after : -1) << "\n";
    std::cout << "   Переменная demoGold в программе теперь равна: " << demoGold << "\n";
    std::cout << "   Адрес &demoGold = " << hexAddress(realAddress) << "\n";

    const bool ok = readBack && after == newValue && actualChanged;
    std::cout << (ok ? "\n✅ Самотест пройден: память читается и изменяется корректно.\n"
                     : "\n❌ Самотест НЕ пройден.\n");
    return ok;
}

// ---------------------------------------------------------------------------
// Интерактивный режим работы с выбранным процессом
// ---------------------------------------------------------------------------
static void printProcessCommands() {
    std::cout << "Команды:\n"
              << "  scan <число>          — найти все int со значением <число>\n"
              << "  filter <число>        — оставить кандидатов с новым значением <число>\n"
              << "  list                  — показать текущих кандидатов\n"
              << "  read <hex-адрес>      — прочитать int по адресу\n"
              << "  write <hex-адрес> <n> — записать int по адресу\n"
              << "  regions               — показать регионы памяти\n"
              << "  detach                — отключиться от процесса\n"
              << "  quit                  — выход из программы\n";
}

// Возвращает true, если пользователь попросил выйти из программы целиком.
static bool interactiveProcessLoop(ProcessMemory &memory) {
    std::vector<std::uintptr_t> candidates;

    std::cout << "\nПодключено к PID " << memory.pid() << " ("
              << ProcessMemory::processName(memory.pid()) << ")\n";
    printProcessCommands();

    std::string line;
    while (true) {
        std::cout << "\ntr> ";
        if (!std::getline(std::cin, line)) {
            return true;
        }
        line = trim(line);
        if (line.empty()) {
            continue;
        }

        std::istringstream input(line);
        std::string command;
        input >> command;
        command = toLower(command);

        if (command == "help" || command == "?") {
            printProcessCommands();
        } else if (command == "scan") {
            std::string valueText;
            input >> valueText;
            int target = 0;
            if (!parseInteger(valueText, target)) {
                std::cout << "Нужно целое число: scan <число>\n";
                continue;
            }
            std::string error;
            std::cout << "Сканирование памяти (это может занять несколько секунд)...\n";
            candidates = scanForInt(memory, target, &error);
            if (!error.empty()) {
                std::cout << "Ошибка: " << error << "\n";
                continue;
            }
            std::cout << "Найдено адресов: " << candidates.size() << "\n";
            printCandidates(memory, candidates);
            if (!candidates.empty()) {
                std::cout << "Измените значение в игре командой (например, work), затем выполните:\n"
                          << "  filter <новое значение>\n";
            }
        } else if (command == "filter") {
            std::string valueText;
            input >> valueText;
            int target = 0;
            if (!parseInteger(valueText, target)) {
                std::cout << "Нужно целое число: filter <число>\n";
                continue;
            }
            if (candidates.empty()) {
                std::cout << "Сначала выполните scan <число>.\n";
                continue;
            }
            std::vector<std::uintptr_t> filtered;
            for (std::uintptr_t address : candidates) {
                int value = 0;
                if (memory.readValue(address, value) && value == target) {
                    filtered.push_back(address);
                }
            }
            std::cout << "Кандидатов: " << candidates.size() << " -> " << filtered.size() << "\n";
            candidates.swap(filtered);
            printCandidates(memory, candidates);
        } else if (command == "list") {
            std::cout << "Кандидатов: " << candidates.size() << "\n";
            printCandidates(memory, candidates, 32);
        } else if (command == "read") {
            std::string addressText;
            input >> addressText;
            std::uintptr_t address = 0;
            if (!parseAddress(addressText, address)) {
                std::cout << "Нужен hex-адрес: read 0x1234ABCD\n";
                continue;
            }
            int value = 0;
            std::string error;
            if (!memory.readValue(address, value, &error)) {
                std::cout << "Ошибка чтения: " << error << "\n";
            } else {
                std::cout << hexAddress(address) << " = " << value << " (0x" << std::hex
                          << static_cast<unsigned int>(value) << std::dec << ")\n";
            }
        } else if (command == "write") {
            std::string addressText;
            std::string valueText;
            input >> addressText >> valueText;
            std::uintptr_t address = 0;
            int value = 0;
            if (!parseAddress(addressText, address) || !parseInteger(valueText, value)) {
                std::cout << "Формат: write <hex-адрес> <целое число>\n";
                continue;
            }
            int oldValue = 0;
            std::string error;
            const bool hadOld = memory.readValue(address, oldValue, &error);
            if (!memory.writeValue(address, value, &error)) {
                std::cout << "Ошибка записи: " << error << "\n";
                continue;
            }
            int check = 0;
            const bool verified = memory.readValue(address, check, &error);
            std::cout << "Записано по " << hexAddress(address) << ": ";
            if (hadOld) {
                std::cout << oldValue << " -> ";
            }
            std::cout << value;
            if (verified) {
                std::cout << " (проверка чтением: " << check << ")";
            }
            std::cout << "\n";
        } else if (command == "regions") {
            std::string error;
            const auto regions = memory.regions(&error);
            if (!error.empty()) {
                std::cout << "Ошибка: " << error << "\n";
                continue;
            }
            std::size_t shown = 0;
            std::size_t writableCount = 0;
            for (const auto &region : regions) {
                if (region.writable) {
                    ++writableCount;
                }
                if (shown < 25) {
                    std::cout << "  " << hexAddress(region.start) << " - " << hexAddress(region.end)
                              << "  " << (region.readable ? 'r' : '-') << (region.writable ? 'w' : '-')
                              << (region.executable ? 'x' : '-');
                    const auto sizeKb = (region.end - region.start) / 1024;
                    std::cout << "  " << sizeKb << " KB";
                    if (!region.name.empty()) {
                        std::cout << "  " << region.name;
                    }
                    std::cout << "\n";
                    ++shown;
                }
            }
            std::cout << "Всего регионов: " << regions.size() << ", из них записываемых: "
                      << writableCount << "\n";
        } else if (command == "detach" || command == "back" || command == "close") {
            memory.close();
            std::cout << "Отключено от процесса.\n";
            return false;
        } else if (command == "quit" || command == "exit" || command == "q") {
            return true;
        } else {
            std::cout << "Неизвестная команда. Введите help.\n";
        }
    }
}

static void printDisclaimer() {
    std::cout << "============================================================\n"
              << "  Мини-трейнер для одиночных игр и собственных процессов\n"
              << "============================================================\n\n"
              << "⚠️  ОТКАЗ ОТ ОТВЕТСТВЕННОСТИ\n"
              << "  * Программа предназначена ТОЛЬКО для обучения.\n"
              << "  * Разрешено использовать только на собственных процессах и в\n"
              << "    одиночных офлайн-играх (например, в учебной игре game_target).\n"
              << "  * Использование в многопользовательских играх (CS2, CS:GO, Dota 2,\n"
              << "    Valorant и др.), обход античитов и вмешательство в чужие\n"
              << "    программы без разрешения владельца ЗАПРЕЩЕНЫ.\n"
              << "  * Многопользовательские процессы заблокированы в коде, но списки\n"
              << "    не дают гарантии — не пытайтесь обходить защиту.\n"
              << "  * Вся ответственность за использование лежит на пользователе.\n\n"
              << "Подтвердите согласие: введите «да» (или yes).\n> ";
}

static bool askConsent() {
    std::string answer;
    if (!std::getline(std::cin, answer)) {
        return false;
    }
    answer = toLower(trim(answer));
    return answer == "да" || answer == "д" || answer == "yes" || answer == "y" ||
           answer == "согласен";
}

int main(int argc, char *argv[]) {
    setupConsole();

    // Автоматический самотест (для CI и быстрой проверки) — без диалога.
    if (argc > 1 && std::strcmp(argv[1], "--demo") == 0) {
        return runSelfTest() ? 0 : 1;
    }

    printDisclaimer();
    if (!askConsent()) {
        std::cout << "Согласие не получено — выход.\n";
        return 0;
    }

    std::string line;
    while (true) {
        std::cout << "\nГлавное меню:\n"
                  << "  demo        — самотест на собственном процессе\n"
                  << "  open <pid>  — подключиться к процессу (например, game_target)\n"
                  << "  quit        — выход\n"
                  << "> ";
        if (!std::getline(std::cin, line)) {
            break;
        }
        const std::string commandLine = trim(line);
        if (commandLine.empty()) {
            continue;
        }

        std::istringstream input(commandLine);
        std::string command;
        input >> command;
        command = toLower(command);

        if (command == "quit" || command == "exit" || command == "q") {
            break;
        } else if (command == "demo") {
            runSelfTest();
        } else if (command == "open") {
            std::string pidText;
            input >> pidText;
            long pidValue = -1;
            try {
                std::size_t pos = 0;
                pidValue = std::stol(pidText, &pos, 10);
                if (pos != pidText.size()) {
                    pidValue = -1;
                }
            } catch (...) {
                pidValue = -1;
            }
            if (pidValue <= 0) {
                std::cout << "Формат: open <pid> (PID выводит game_target при запуске)\n";
                continue;
            }

            ProcessMemory memory;
            std::string error;
            if (!memory.open(static_cast<std::uint32_t>(pidValue), AccessMode::ReadWrite, &error)) {
                std::cout << "Не удалось открыть процесс: " << error << "\n";
                continue;
            }
            const bool quitRequested = interactiveProcessLoop(memory);
            if (quitRequested) {
                break;
            }
        } else if (command == "help" || command == "?") {
            std::cout << "Команды главного меню: demo, open <pid>, quit\n";
        } else {
            std::cout << "Неизвестная команда. Доступно: demo, open <pid>, quit\n";
        }
    }

    return 0;
}
