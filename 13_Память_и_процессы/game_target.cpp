/*
 * ============================================================================
 * Раздел 13: Учебная одиночная игра «Кузница Героя» (target для трейнера)
 * ============================================================================
 * Это НЕ настоящая игра, а маленький полигон для изучения работы с памятью
 * процесса. Все характеристики персонажа лежат в обычной глобальной структуре
 * в памяти процесса — трейнер сможет найти их сканированием и изменить.
 *
 * ⚠️ Только для одиночных офлайн-игр и собственных процессов!
 *    Читерство в многопользовательских играх запрещено и не поддерживается.
 *
 * Запуск:
 *   game_target                 — обычный интерактивный режим
 *   game_target --stay 30       — «зависнуть» на 30 секунд (для тестов/сканера)
 * ============================================================================
 */

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

#ifdef _WIN32
#  include <windows.h>
#else
#  include <unistd.h>
#  ifdef __linux__
#    include <sys/prctl.h>
#  endif
#endif

static void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

static std::uint32_t currentPid() {
#ifdef _WIN32
    return static_cast<std::uint32_t>(GetCurrentProcessId());
#else
    return static_cast<std::uint32_t>(getpid());
#endif
}

// ---------------------------------------------------------------------------
// Состояние игрока. volatile не даёт компилятору «закэшировать» значения
// в регистрах и выбросить запись — так поля гарантированно живут в памяти.
// ---------------------------------------------------------------------------
struct PlayerState {
    volatile int hp;
    volatile int maxHp;
    volatile int gold;
    volatile int level;
    volatile int potions;
};

static PlayerState g_player = {
    100,   // hp
    100,   // maxHp
    137,   // gold (стартовые монеты — удобно искать сканером)
    1,     // level
    3      // potions
};

static void printStatus() {
    std::cout << "\n--- Герой ---\n"
              << "Здоровье: " << g_player.hp << "/" << g_player.maxHp << "\n"
              << "Золото:   " << g_player.gold << "\n"
              << "Уровень:  " << g_player.level << "\n"
              << "Зелья:    " << g_player.potions << "\n\n";
}

static void printHelp() {
    std::cout << "Команды:\n"
              << "  status — показать состояние героя\n"
              << "  work   — работать в шахте (+25 золота)\n"
              << "  fight  — сразиться с монстром (тратит здоровье)\n"
              << "  heal   — выпить зелье (+30 здоровья)\n"
              << "  buy    — купить зелье за 50 золота\n"
              << "  help   — эта справка\n"
              << "  quit   — выход\n";
}

static void runStayMode(int seconds) {
    std::cout << "Кузница Героя (режим ожидания " << seconds << " с)\n";
    std::cout << "PID: " << currentPid() << "\n";
    std::cout << "Золото героя: " << g_player.gold << " (ищите это значение сканером)\n";
    std::cout.flush();

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    while (std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

int main(int argc, char *argv[]) {
    setupConsole();
    std::cout.setf(std::ios::unitbuf);  // не буферизовать вывод

#ifdef __linux__
    // Разрешаем родительскому/учебному процессу (ptrace) читать нашу память,
    // чтобы трейнер работал без root и без ослабления ядра.
    // Для реальных игр так никогда не делают — это только учебный полигон.
#  ifdef PR_SET_PTRACER
    prctl(PR_SET_PTRACER, PR_SET_PTRACER_ANY, 0, 0, 0);
#  endif
#endif

    int staySeconds = -1;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--stay") == 0 && i + 1 < argc) {
            staySeconds = std::atoi(argv[++i]);
        }
    }

    if (staySeconds >= 0) {
        runStayMode(staySeconds);
        return 0;
    }

    std::cout << "==================================================\n"
              << "  Кузница Героя — учебная одиночная игра\n"
              << "==================================================\n"
              << "PID процесса: " << currentPid() << "\n"
              << "Только для обучения работе с памятью в одиночных играх!\n\n";
    printHelp();
    printStatus();

    std::string line;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) {
            break;  // EOF
        }

        // Убираем пробелы по краям
        const auto first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            continue;
        }
        const auto last = line.find_last_not_of(" \t\r\n");
        const std::string command = line.substr(first, last - first + 1);

        if (command == "quit" || command == "exit" || command == "q") {
            std::cout << "До встречи в кузнице!\n";
            break;
        } else if (command == "status" || command == "s") {
            printStatus();
        } else if (command == "work" || command == "w") {
            g_player.gold = g_player.gold + 25;
            std::cout << "Вы добыли руду: +25 золота. Теперь золота: " << g_player.gold << "\n";
        } else if (command == "fight" || command == "f") {
            if (g_player.hp <= 10) {
                std::cout << "Слишком мало здоровья для боя! Выпейте зелье.\n";
            } else {
                const int damage = 5 + static_cast<int>(g_player.gold % 16);
                g_player.hp = (g_player.hp > damage) ? (g_player.hp - damage) : 1;
                g_player.gold = g_player.gold + 10;
                std::cout << "Монстр нанёс " << damage << " урона. Здоровье: " << g_player.hp
                          << ", золото: " << g_player.gold << "\n";
            }
        } else if (command == "heal" || command == "h") {
            if (g_player.potions > 0) {
                g_player.potions = g_player.potions - 1;
                const int healed = std::min(static_cast<int>(g_player.maxHp),
                                            static_cast<int>(g_player.hp) + 30);
                std::cout << "Вы выпили зелье: здоровье " << g_player.hp << " -> " << healed << "\n";
                g_player.hp = healed;
            } else {
                std::cout << "Зелий нет! Купите зелье за 50 золота.\n";
            }
        } else if (command == "buy" || command == "b") {
            if (g_player.gold >= 50) {
                g_player.gold = g_player.gold - 50;
                g_player.potions = g_player.potions + 1;
                std::cout << "Куплено зелье. Золото: " << g_player.gold
                          << ", зелий: " << g_player.potions << "\n";
            } else {
                std::cout << "Недостаточно золота (нужно 50, есть " << g_player.gold << ").\n";
            }
        } else if (command == "help" || command == "?") {
            printHelp();
        } else {
            std::cout << "Неизвестная команда: " << command << ". Введите help.\n";
        }
    }

    return 0;
}
