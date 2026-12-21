#include "overlay.h"

#ifdef _WIN32

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>

#ifndef NOMINMAX
#  define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <timeapi.h>

namespace cheat {

namespace {

struct OverlayState {
    Game *game = nullptr;
    OverlayConfig config;
    HWND overlay = nullptr;
    HWND gameWindow = nullptr;
    bool running = true;

    int width = 0;
    int height = 0;
    HDC screenDc = nullptr;
    HDC memDc = nullptr;
    HBITMAP bitmap = nullptr;
    HBITMAP oldBitmap = nullptr;
    HFONT font = nullptr;

    HPEN penEnemyT = nullptr;
    HPEN penEnemyCT = nullptr;
    HPEN penTeammate = nullptr;
    HPEN penSnapline = nullptr;
    HPEN penFov = nullptr;
    HBRUSH brushBackground = nullptr;

    bool prevEsp = false;
    bool prevAimbot = false;
    bool prevTrigger = false;
    bool prevTeammates = false;
    bool prevSnaplines = false;
    bool prevNames = false;
    bool prevDistance = false;

    std::chrono::steady_clock::time_point lastTrigger{};
};

bool keyDown(int virtualKey) {
    return (GetAsyncKeyState(virtualKey) & 0x8000) != 0;
}

void handleToggle(int virtualKey, bool &previous, bool &flag) {
    const bool down = keyDown(virtualKey);
    if (down && !previous) {
        flag = !flag;
    }
    previous = down;
}

struct WindowSearch {
    DWORD pid = 0;
    HWND best = nullptr;
    LONG bestArea = 0;
};

BOOL CALLBACK enumWindowsProc(HWND hwnd, LPARAM lParam) {
    auto *search = reinterpret_cast<WindowSearch *>(lParam);
    DWORD windowPid = 0;
    GetWindowThreadProcessId(hwnd, &windowPid);
    if (windowPid != search->pid || !IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER) != nullptr) {
        return TRUE;
    }
    RECT rc{};
    if (!GetClientRect(hwnd, &rc)) {
        return TRUE;
    }
    const LONG area = (rc.right - rc.left) * (rc.bottom - rc.top);
    if (area > search->bestArea) {
        search->bestArea = area;
        search->best = hwnd;
    }
    return TRUE;
}

HWND findGameWindow(DWORD pid) {
    WindowSearch search;
    search.pid = pid;
    EnumWindows(enumWindowsProc, reinterpret_cast<LPARAM>(&search));
    return search.best;
}

COLORREF colorForTeam(int team, bool teammate) {
    if (teammate) return RGB(120, 255, 130);
    if (team == 2) return RGB(255, 165, 0);    // Terrorists
    if (team == 3) return RGB(90, 160, 255);   // Counter-Terrorists
    return RGB(255, 255, 80);
}

// Цвет полоски здоровья: зелёный при 100 HP -> жёлтый -> красный при малом HP.
COLORREF healthColor(int health) {
    const int hp = std::clamp(health, 0, 100);
    const int red = std::min(255, 255 - hp * 2 + 60);
    const int green = std::min(255, hp * 2 + 40);
    return RGB(red, green, 40);
}

void sendRelativeMouseMove(float dx, float dy) {
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dx = static_cast<LONG>(dx);
    input.mi.dy = static_cast<LONG>(dy);
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &input, sizeof(input));
}

void sendLeftClick() {
    INPUT inputs[2]{};
    inputs[0].type = INPUT_MOUSE;
    inputs[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    inputs[1].type = INPUT_MOUSE;
    inputs[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    SendInput(1, &inputs[0], sizeof(INPUT));
    std::this_thread::sleep_for(std::chrono::milliseconds(12));
    SendInput(1, &inputs[1], sizeof(INPUT));
}

void releaseBackbuffer(OverlayState &state) {
    if (state.memDc && state.oldBitmap) {
        SelectObject(state.memDc, state.oldBitmap);
        state.oldBitmap = nullptr;
    }
    if (state.bitmap) {
        DeleteObject(state.bitmap);
        state.bitmap = nullptr;
    }
    if (state.memDc) {
        DeleteDC(state.memDc);
        state.memDc = nullptr;
    }
}

bool ensureBackbuffer(OverlayState &state, int width, int height) {
    if (state.memDc && state.bitmap && state.width == width && state.height == height) {
        return true;
    }
    releaseBackbuffer(state);
    state.width = width;
    state.height = height;
    state.memDc = CreateCompatibleDC(state.screenDc);
    if (!state.memDc) {
        return false;
    }
    state.bitmap = CreateCompatibleBitmap(state.screenDc, width, height);
    if (!state.bitmap) {
        releaseBackbuffer(state);
        return false;
    }
    state.oldBitmap = static_cast<HBITMAP>(SelectObject(state.memDc, state.bitmap));
    return true;
}

void drawTextCentered(HDC hdc, float x, float y, COLORREF color, const std::string &text,
                      UINT align) {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, color);
    SetTextAlign(hdc, align | TA_CENTER);
    TextOutA(hdc, static_cast<int>(x), static_cast<int>(y), text.c_str(),
             static_cast<int>(text.size()));
}

void drawEsp(OverlayState &state, GameSnapshot &snapshot) {
    HDC hdc = state.memDc;
    RECT full{0, 0, state.width, state.height};
    FillRect(hdc, &full, state.brushBackground);

    const float width = static_cast<float>(state.width);
    const float height = static_cast<float>(state.height);
    const float centerX = width * 0.5f;
    const float centerY = height * 0.5f;
    const auto &cfg = state.config;

    if (cfg.aimbot) {
        const int radius = static_cast<int>(cfg.fovPixels);
        SelectObject(hdc, state.penFov);
        SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Ellipse(hdc, static_cast<int>(centerX) - radius, static_cast<int>(centerY) - radius,
                static_cast<int>(centerX) + radius, static_cast<int>(centerY) + radius);
    }

    if (cfg.esp) {
        for (const PlayerSnapshot &player : snapshot.players) {
            if (player.dormant || !player.alive || player.health <= 0 || !player.onScreen) {
                continue;
            }
            if (player.team != 2 && player.team != 3) {
                continue;
            }
            const bool teammate = snapshot.localTeam != 0 && player.team == snapshot.localTeam;
            if (teammate && !cfg.showTeammates) {
                continue;
            }

            const float top = std::min(player.screenHead.y, player.screenOrigin.y);
            const float bottom = std::max(player.screenHead.y, player.screenOrigin.y);
            const float boxHeight = bottom - top;
            if (boxHeight < 3.0f) {
                continue;
            }
            const float boxWidth = boxHeight / 2.4f;
            const float midX = (player.screenHead.x + player.screenOrigin.x) * 0.5f;
            const float left = midX - boxWidth * 0.5f;
            const float right = midX + boxWidth * 0.5f;

            const COLORREF color = colorForTeam(player.team, teammate);

            if (cfg.drawSnaplines) {
                SelectObject(hdc, state.penSnapline);
                MoveToEx(hdc, static_cast<int>(centerX), state.height - 1, nullptr);
                LineTo(hdc, static_cast<int>(midX), static_cast<int>(bottom));
            }

            HPEN pen = teammate ? state.penTeammate
                                : (player.team == 2 ? state.penEnemyT : state.penEnemyCT);
            SelectObject(hdc, pen);
            SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Rectangle(hdc, static_cast<int>(left), static_cast<int>(top),
                      static_cast<int>(right), static_cast<int>(bottom));

            // Полоска здоровья слева от бокса.
            const float barLeft = left - 5.0f;
            const float barRight = left - 2.0f;
            const RECT barBg{static_cast<int>(barLeft), static_cast<int>(top),
                             static_cast<int>(barRight), static_cast<int>(bottom)};
            FillRect(hdc, &barBg, static_cast<HBRUSH>(GetStockObject(DKGRAY_BRUSH)));
            const int hp = std::clamp(player.health, 0, 100);
            const float filled = boxHeight * (static_cast<float>(hp) / 100.0f);
            RECT barFg{static_cast<int>(barLeft),
                       static_cast<int>(bottom - filled),
                       static_cast<int>(barRight),
                       static_cast<int>(bottom)};
            const HBRUSH hpBrush = CreateSolidBrush(healthColor(hp));
            FillRect(hdc, &barFg, hpBrush);
            DeleteObject(hpBrush);

            if (cfg.drawNames) {
                drawTextCentered(hdc, midX, top - 4.0f, color, player.name, TA_BOTTOM);
            }
            if (cfg.drawDistance) {
                char distanceText[32];
                std::snprintf(distanceText, sizeof(distanceText), "[%.0f m]",
                              player.distance / 39.37f);
                drawTextCentered(hdc, midX, bottom + 4.0f, color, distanceText, TA_TOP);
            }
        }
    }

    // Небольшая служебная строка состояния.
    char status[160];
    std::snprintf(status, sizeof(status), "ESP:%s AIM:%s TRIG:%s | F1 F2 F3 F4 F5 F6 | END - exit",
                  cfg.esp ? "on" : "off", cfg.aimbot ? "on" : "off",
                  cfg.triggerbot ? "on" : "off");
    SetTextAlign(hdc, TA_LEFT | TA_TOP);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(230, 230, 230));
    TextOutA(hdc, 10, 8, status, static_cast<int>(std::strlen(status)));
}

void runAimbot(const OverlayState &state, const GameSnapshot &snapshot) {
    const auto &cfg = state.config;
    if (!cfg.aimbot || !snapshot.inGame || !keyDown(cfg.aimKey)) {
        return;
    }
    const float centerX = static_cast<float>(state.width) * 0.5f;
    const float centerY = static_cast<float>(state.height) * 0.5f;

    const PlayerSnapshot *best = nullptr;
    float bestDistance = std::max(cfg.fovPixels, 1.0f);

    for (const PlayerSnapshot &player : snapshot.players) {
        if (!player.onScreen || player.dormant || !player.alive || player.health <= 0) {
            continue;
        }
        if (player.team != 2 && player.team != 3) {
            continue;
        }
        if (snapshot.localTeam != 0 && player.team == snapshot.localTeam) {
            continue;
        }
        if (player.distance > cfg.maxAimDistance) {
            continue;
        }
        const float dx = player.screenHead.x - centerX;
        const float dy = player.screenHead.y - centerY;
        const float distance = std::sqrt(dx * dx + dy * dy);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = &player;
        }
    }

    if (!best) {
        return;
    }

    const float smooth = std::max(cfg.smooth, 1.0f);
    const float dx = (best->screenHead.x - centerX) / smooth;
    const float dy = (best->screenHead.y - centerY) / smooth;
    if (std::fabs(dx) >= 0.5f || std::fabs(dy) >= 0.5f) {
        sendRelativeMouseMove(dx, dy);
    }
}

void runTriggerbot(OverlayState &state, const GameSnapshot &snapshot) {
    const auto &cfg = state.config;
    if (!cfg.triggerbot || !snapshot.inGame || !snapshot.triggerTarget ||
        !keyDown(cfg.triggerKey)) {
        return;
    }
    const auto now = std::chrono::steady_clock::now();
    const auto elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(now - state.lastTrigger).count();
    if (elapsed < 120) {
        return;
    }
    state.lastTrigger = now;
    sendLeftClick();
}

LRESULT CALLBACK overlayWindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCCREATE) {
        auto *create = reinterpret_cast<CREATESTRUCTA *>(lParam);
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        return TRUE;
    }
    auto *state = reinterpret_cast<OverlayState *>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    switch (message) {
        case WM_ERASEBKGND:
            return 1;
        case WM_DESTROY:
            if (state) {
                state->running = false;
            }
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, message, wParam, lParam);
    }
}

}  // namespace

int runOverlay(Game &game, const OverlayConfig &config) {
    OverlayState state;
    state.game = &game;
    state.config = config;

    state.gameWindow = findGameWindow(static_cast<DWORD>(game.pid()));
    if (!state.gameWindow) {
        std::fprintf(stderr, "Не найдено окно игры для PID %u\n", game.pid());
        return 1;
    }

    state.screenDc = GetDC(nullptr);
    if (!state.screenDc) {
        std::fprintf(stderr, "GetDC(NULL) failed\n");
        return 1;
    }

    state.font = CreateFontA(-13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    state.penEnemyT = CreatePen(PS_SOLID, 1, RGB(255, 165, 0));
    state.penEnemyCT = CreatePen(PS_SOLID, 1, RGB(90, 160, 255));
    state.penTeammate = CreatePen(PS_SOLID, 1, RGB(120, 255, 130));
    state.penSnapline = CreatePen(PS_SOLID, 1, RGB(180, 160, 255));
    state.penFov = CreatePen(PS_DOT, 1, RGB(200, 200, 200));
    state.brushBackground = CreateSolidBrush(RGB(0, 0, 0));

    const char *className = "FullCppCourseCheatOverlay";
    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = overlayWindowProc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = className;
    if (!RegisterClassExA(&wc)) {
        std::fprintf(stderr, "RegisterClassExA failed: %lu\n", GetLastError());
        ReleaseDC(nullptr, state.screenDc);
        return 1;
    }

    state.overlay = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        className, "FullCppCourse overlay", WS_POPUP, 0, 0, 100, 100, nullptr, nullptr,
        wc.hInstance, &state);
    if (!state.overlay) {
        std::fprintf(stderr, "CreateWindowExA failed: %lu\n", GetLastError());
        ReleaseDC(nullptr, state.screenDc);
        return 1;
    }
    SetLayeredWindowAttributes(state.overlay, RGB(0, 0, 0), 255, LWA_COLORKEY);

    timeBeginPeriod(1);
    GameSnapshot snapshot;
    bool visible = false;

    while (state.running) {
        MSG msg;
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                state.running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (!state.running) {
            break;
        }
        if (!IsWindow(state.gameWindow) || IsIconic(state.gameWindow)) {
            break;
        }

        const HWND foreground = GetForegroundWindow();
        const bool active =
            foreground == state.gameWindow ||
            GetAncestor(foreground, GA_ROOT) == GetAncestor(state.gameWindow, GA_ROOT);

        if (!active) {
            if (visible) {
                ShowWindow(state.overlay, SW_HIDE);
                visible = false;
            }
            Sleep(10);
            continue;
        }

        // Горячие клавиши (срабатывают только когда игра в фокусе).
        handleToggle(VK_F1, state.prevEsp, state.config.esp);
        handleToggle(VK_F2, state.prevAimbot, state.config.aimbot);
        handleToggle(VK_F3, state.prevTrigger, state.config.triggerbot);
        handleToggle(VK_F4, state.prevTeammates, state.config.showTeammates);
        handleToggle(VK_F5, state.prevSnaplines, state.config.drawSnaplines);
        handleToggle(VK_F6, state.prevNames, state.config.drawNames);
        handleToggle(VK_F7, state.prevDistance, state.config.drawDistance);
        if (keyDown(VK_END)) {
            break;
        }

        RECT client{};
        GetClientRect(state.gameWindow, &client);
        POINT origin{0, 0};
        ClientToScreen(state.gameWindow, &origin);
        const int width = client.right - client.left;
        const int height = client.bottom - client.top;
        if (width <= 0 || height <= 0) {
            Sleep(10);
            continue;
        }

        if (visible) {
            SetWindowPos(state.overlay, HWND_TOPMOST, origin.x, origin.y, width, height,
                         SWP_NOACTIVATE | SWP_SHOWWINDOW);
        } else {
            ShowWindow(state.overlay, SW_SHOWNOACTIVATE);
            SetWindowPos(state.overlay, HWND_TOPMOST, origin.x, origin.y, width, height,
                         SWP_NOACTIVATE | SWP_SHOWWINDOW);
            visible = true;
        }

        if (!ensureBackbuffer(state, width, height)) {
            break;
        }

        SelectObject(state.memDc, state.font);

        snapshot.viewportWidth = static_cast<float>(width);
        snapshot.viewportHeight = static_cast<float>(height);
        game.update(snapshot);

        drawEsp(state, snapshot);
        runAimbot(state, snapshot);
        runTriggerbot(state, snapshot);

        HDC windowDc = GetDC(state.overlay);
        if (windowDc) {
            BitBlt(windowDc, 0, 0, width, height, state.memDc, 0, 0, SRCCOPY);
            ReleaseDC(state.overlay, windowDc);
        }

        Sleep(1);
    }

    timeEndPeriod(1);
    releaseBackbuffer(state);
    if (state.overlay && IsWindow(state.overlay)) {
        DestroyWindow(state.overlay);
    }
    UnregisterClassA(className, wc.hInstance);

    if (state.font) DeleteObject(state.font);
    if (state.penEnemyT) DeleteObject(state.penEnemyT);
    if (state.penEnemyCT) DeleteObject(state.penEnemyCT);
    if (state.penTeammate) DeleteObject(state.penTeammate);
    if (state.penSnapline) DeleteObject(state.penSnapline);
    if (state.penFov) DeleteObject(state.penFov);
    if (state.brushBackground) DeleteObject(state.brushBackground);
    if (state.screenDc) ReleaseDC(nullptr, state.screenDc);
    return 0;
}

}  // namespace cheat

#endif  // _WIN32
