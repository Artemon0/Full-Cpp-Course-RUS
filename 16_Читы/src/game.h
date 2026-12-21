#pragma once

#include "cheat_math.h"

#include <cstdint>
#include <string>
#include <vector>

namespace cheat {

struct PlayerSnapshot {
    int index = 0;
    int health = 0;
    int team = 0;
    bool dormant = false;
    bool alive = false;

    Vec3 origin{};  // ноги / центр сущности
    Vec3 head{};    // глаза (origin + m_vecViewOffset)
    float distance = 0.0f;
    std::string name;

    Vec2 screenOrigin{};
    Vec2 screenHead{};
    bool onScreen = false;
};

struct GameSnapshot {
    bool attached = false;
    bool inGame = false;
    int localTeam = 0;
    int localHealth = 0;
    Vec3 localOrigin{};

    // Цель под прицелом для триггербота (враг, живой, не спящий).
    bool triggerTarget = false;

    // Размер клиентской области окна игры — заполняет оверлей перед update().
    float viewportWidth = 0.0f;
    float viewportHeight = 0.0f;

    std::vector<PlayerSnapshot> players;
};

// Общий интерфейс для CS2 и CS:GO Legacy. Конкретная игра знает свои
// оффсеты и способ обхода списка сущностей, а оверлей и аимбот работают
// с уже готовым снимком (GameSnapshot).
class Game {
public:
    virtual ~Game() = default;

    virtual const char *name() const = 0;
    virtual bool attach(std::string *error = nullptr) = 0;
    virtual bool update(GameSnapshot &out) = 0;
    virtual std::uint32_t pid() const = 0;
    virtual std::string offsetsInfo() const = 0;
};

}  // namespace cheat
