#include "cs2_game.h"
#include "csgo_game.h"
#include "overlay.h"

#ifdef _WIN32

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

#ifndef NOMINMAX
#  define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace fs = std::filesystem;

namespace {

void setupConsole() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

fs::path executableDir() {
    char buffer[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    if (length > 0) {
        return fs::path(std::string(buffer, length)).parent_path();
    }
    return fs::current_path();
}

void printUsage(const char *argv0) {
    std::cout
        << "Внешний чит для CS2 (оффсеты a2x/cs2dumper) и CS:GO Legacy (csgo_offsets.hpp)\n\n"
        << "Использование:\n"
        << "  " << argv0 << " [cs2|csgo|auto] [опции]\n\n"
        << "Опции:\n"
        << "  --dumper <dir>   папка output от a2x/cs2-dumper (offsets.json, client_dll.json)\n"
        << "  --fov <px>       радиус FOV аимбота в пикселях (по умолчанию 140)\n"
        << "  --smooth <n>     сглаживание аимбота, >= 1 (по умолчанию 4)\n"
        << "  --no-esp         запустить без ESP\n"
        << "  --no-aimbot      отключить аимбот\n"
        << "  --no-triggerbot  отключить триггербот\n"
        << "  --teammates      рисовать союзников\n"
        << "  --help           эта справка\n\n"
        << "Управление в игре (окно игры должно быть в фокусе):\n"
        << "  XBUTTON1 (боковая кнопка мыши) — удерживать для аимбота\n"
        << "  XBUTTON2 (боковая кнопка мыши) — удерживать для триггербота\n"
        << "  F1 ESP | F2 аимбот | F3 триггербот | F4 союзники\n"
        << "  F5 снаплайны | F6 ники | F7 дистанция | END выход\n";
}

fs::path resolveDumperDir(const fs::path &explicitDir) {
    if (!explicitDir.empty()) {
        return explicitDir;
    }
    std::error_code ec;
    const fs::path nearExe = executableDir() / "cs2dumper";
    if (fs::is_directory(nearExe, ec)) {
        return nearExe;
    }
    const fs::path nearCwd = fs::current_path() / "cs2dumper";
    if (fs::is_directory(nearCwd, ec)) {
        return nearCwd;
    }
    return {};
}

}  // namespace

int main(int argc, char *argv[]) {
    setupConsole();

    std::string gameChoice = "auto";
    fs::path dumperDir;
    cheat::OverlayConfig config;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        } else if (arg == "--dumper" && i + 1 < argc) {
            dumperDir = fs::path(argv[++i]);
        } else if (arg == "--fov" && i + 1 < argc) {
            config.fovPixels = std::strtof(argv[++i], nullptr);
        } else if (arg == "--smooth" && i + 1 < argc) {
            config.smooth = std::strtof(argv[++i], nullptr);
        } else if (arg == "--no-esp") {
            config.esp = false;
        } else if (arg == "--no-aimbot") {
            config.aimbot = false;
        } else if (arg == "--no-triggerbot") {
            config.triggerbot = false;
        } else if (arg == "--teammates") {
            config.showTeammates = true;
        } else if (!arg.empty() && arg[0] != '-') {
            gameChoice = arg;
        } else {
            std::cerr << "Неизвестный аргумент: " << arg << "\n";
            printUsage(argv[0]);
            return 2;
        }
    }

    if (config.smooth < 1.0f) config.smooth = 1.0f;
    if (config.fovPixels < 1.0f) config.fovPixels = 1.0f;

    std::unique_ptr<cheat::Game> game;
    std::string attachError;

    if (gameChoice == "cs2" || gameChoice == "auto") {
        const fs::path resolved = resolveDumperDir(dumperDir);
        auto candidate = std::make_unique<cheat::Cs2Game>(resolved);
        if (candidate->attach(&attachError)) {
            game = std::move(candidate);
        } else if (gameChoice == "cs2") {
            std::cerr << "Не удалось подключиться к CS2: " << attachError << "\n";
            return 1;
        }
    }
    if (!game && (gameChoice == "csgo" || gameChoice == "auto")) {
        auto candidate = std::make_unique<cheat::CsgoGame>();
        if (candidate->attach(&attachError)) {
            game = std::move(candidate);
        } else if (gameChoice == "csgo") {
            std::cerr << "Не удалось подключиться к CS:GO Legacy: " << attachError << "\n";
            return 1;
        }
    }
    if (!game) {
        std::cerr << "Не найдена запущенная игра (cs2.exe или csgo.exe). Последняя ошибка: "
                  << attachError << "\n";
        return 1;
    }

    std::cout << "Игра: " << game->name() << " (PID " << game->pid() << ")\n"
              << "Оффсеты: " << game->offsetsInfo() << "\n"
              << "ESP: " << (config.esp ? "on" : "off")
              << " | Aimbot: " << (config.aimbot ? "on" : "off")
              << " | Triggerbot: " << (config.triggerbot ? "on" : "off")
              << " | FOV: " << config.fovPixels << " px | smooth: " << config.smooth << "\n"
              << "Запускаю оверлей. Окно игры должно быть в фокусе. Выход — END.\n";

    return cheat::runOverlay(*game, config);
}

#else

#include <iostream>

int main() {
    std::cerr << "external_cheat поддерживает только Windows (CS2/CS:GO Legacy).\n";
    return 1;
}

#endif
