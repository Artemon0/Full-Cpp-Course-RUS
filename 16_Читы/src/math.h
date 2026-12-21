#pragma once

#include <cmath>
#include <cstdint>

namespace cheat {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    Vec3 operator+(const Vec3 &other) const { return {x + other.x, y + other.y, z + other.z}; }
    Vec3 operator-(const Vec3 &other) const { return {x - other.x, y - other.y, z - other.z}; }
    Vec3 operator*(float scale) const { return {x * scale, y * scale, z * scale}; }
};

inline float distance3d(const Vec3 &a, const Vec3 &b) {
    const Vec3 d = a - b;
    return std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
}

inline float length2d(const Vec2 &v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

// Source-подобная view matrix (16 float). Элементы читаются из
// client.dll + dwViewMatrix (CS2) / client.dll + dwViewMatrix (CS:GO).
struct ViewMatrix {
    float m[16] = {};
};

// Переводит мировую точку в координаты клиентской области окна игры.
// Возвращает false, если точка за камерой (w <= 0) или матрица вырождена.
inline bool worldToScreen(const Vec3 &pos, const ViewMatrix &vm, float width, float height,
                          Vec2 &out) {
    const float *m = vm.m;
    const float w = m[3] * pos.x + m[7] * pos.y + m[11] * pos.z + m[15];
    if (w < 0.01f) {
        return false;
    }

    const float x = m[0] * pos.x + m[4] * pos.y + m[8] * pos.z + m[12];
    const float y = m[1] * pos.x + m[5] * pos.y + m[9] * pos.z + m[13];

    const float ndcX = x / w;
    const float ndcY = y / w;

    out.x = width * 0.5f + ndcX * width * 0.5f;
    out.y = height * 0.5f - ndcY * height * 0.5f;
    return true;
}

}  // namespace cheat
