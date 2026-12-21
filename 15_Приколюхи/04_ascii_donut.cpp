/*
 * ============================================================================
 * Урок 15.4: Вращающийся ASCII-бублик (3D-графика в терминале)
 * ============================================================================
 * Классический «donut»: математика тора, перспективная проекция, z-буфер и
 * ANSI-escape последовательности для очистки экрана и цвета.
 * Работает в Windows 10+ (включаем виртуальный терминал), Linux и macOS.
 *
 * Запуск:
 *   fun_04_donut                 — 120 кадров (примерно 4 секунды)
 *   fun_04_donut --frames 300    — больше кадров
 *   fun_04_donut --fps 60        — плавнее
 *   fun_04_donut --frames 2 --fps 1000   — быстро для автотестов
 * ============================================================================
 */

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif

static void enableAnsiColors() {
#ifdef _WIN32
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(output, &mode)) {
        SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

struct CursorGuard {
    ~CursorGuard() {
        // Показать курсор и сбросить цвет.
        std::cout << "\x1b[0m\x1b[?25h\n";
        std::cout.flush();
    }
};

int main(int argc, char *argv[]) {
    enableAnsiColors();

    int frames = 120;
    int fps = 30;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            frames = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--fps") == 0 && i + 1 < argc) {
            fps = std::atoi(argv[++i]);
        }
    }
    if (frames < 1) frames = 1;
    if (fps < 1) fps = 1;

    constexpr int kWidth = 80;
    constexpr int kHeight = 22;

    float A = 0.0f;  // угол поворота вокруг X
    float B = 0.0f;  // угол поворота вокруг Z
    const char *shades = ".,-~:;=!*#$@";

    std::vector<float> zbuffer(kWidth * kHeight);
    std::vector<char> screen(kWidth * kHeight);

    std::cout << "\x1b[2J\x1b[?25l";  // очистить экран и спрятать курсор
    CursorGuard guard;

    const auto frameDuration = std::chrono::microseconds(1000000 / fps);

    for (int frame = 0; frame < frames; ++frame) {
        std::fill(zbuffer.begin(), zbuffer.end(), 0.0f);
        std::fill(screen.begin(), screen.end(), ' ');

        const float sinA = std::sin(A), cosA = std::cos(A);
        const float sinB = std::sin(B), cosB = std::cos(B);

        // Классический алгоритм «donut.c»: обходим тор двумя углами,
        // проецируем точки на экран и храним глубину в z-буфере.
        for (float j = 0.0f; j < 6.2831853f; j += 0.07f) {
            const float d = std::cos(j);
            const float f = std::sin(j);
            for (float i = 0.0f; i < 6.2831853f; i += 0.02f) {
                const float c = std::sin(i);
                const float l = std::cos(i);
                const float h = d + 2.0f;
                const float depth = 1.0f / (c * h * sinA + f * cosA + 5.0f);
                const float t = c * h * cosA - f * sinA;

                const int x = static_cast<int>(kWidth / 2 + 30.0f * depth *
                                                             (l * h * cosB - t * sinB));
                const int y = static_cast<int>(kHeight / 2 + 15.0f * depth *
                                                                    (l * h * sinB + t * cosB));

                if (x > 0 && x < kWidth && y > 0 && y < kHeight) {
                    const int index = x + kWidth * y;
                    const float normal = 8.0f *
                        ((f * sinA - c * d * cosA) * cosB - c * d * sinA - f * cosA -
                         l * d * sinB);
                    if (depth > zbuffer[static_cast<std::size_t>(index)]) {
                        zbuffer[static_cast<std::size_t>(index)] = depth;
                        int shadeIndex = static_cast<int>(normal);
                        if (shadeIndex < 0) shadeIndex = 0;
                        if (shadeIndex > 11) shadeIndex = 11;
                        screen[static_cast<std::size_t>(index)] = shades[shadeIndex];
                    }
                }
            }
        }

        A += 0.04f;
        B += 0.02f;

        std::string output;
        output.reserve(kWidth * kHeight + kHeight * 16 + 32);
        output += "\x1b[H\x1b[96m";  // курсор в начало + ярко-голубой цвет
        for (int row = 0; row < kHeight; ++row) {
            output.append(screen.data() + row * kWidth, kWidth);
            output += '\n';
        }
        output += "\x1b[0m";
        std::cout << output << std::flush;

        std::this_thread::sleep_for(frameDuration);
    }

    return 0;
}
