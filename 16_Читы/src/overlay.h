#pragma once

#include "game.h"

namespace cheat {

struct OverlayConfig {
    bool esp = true;
    bool aimbot = true;
    bool triggerbot = true;
    bool showTeammates = false;
    bool drawSnaplines = true;
    bool drawNames = true;
    bool drawDistance = true;

    // Виртуальные коды клавиш Windows (0x05 = XBUTTON1, 0x06 = XBUTTON2).
    int aimKey = 0x05;
    int triggerKey = 0x06;

    float fovPixels = 140.0f;
    float smooth = 4.0f;
    float maxAimDistance = 1500.0f;
};

// Создаёт прозрачный оверлей поверх окна игры и крутит цикл:
// чтение снимка игры -> отрисовка ESP -> аимбот/триггербот по горячим клавишам.
// Возвращает код выхода процесса.
int runOverlay(Game &game, const OverlayConfig &config);

}  // namespace cheat
