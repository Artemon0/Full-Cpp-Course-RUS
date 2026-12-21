#include "csgo_game.h"

#ifdef _WIN32

#include "csgo_offsets.hpp"

#include <cstdio>

namespace cheat {

namespace {

namespace sig = csgo::signatures;
namespace net = csgo::netvars;

constexpr std::uint32_t kMaxEntityIndex = 64;

}  // namespace

bool CsgoGame::attach(std::string *error) {
    if (!process_.openByName(L"csgo.exe", error)) {
        return false;
    }
    clientBase_ = process_.moduleBase(L"client.dll", error);
    if (clientBase_ == 0) {
        process_.close();
        return false;
    }
    return true;
}

std::string CsgoGame::offsetsInfo() const {
    return "static csgo_offsets.hpp | dump timestamp " +
           std::to_string(csgo::kDumpTimestamp);
}

bool CsgoGame::update(GameSnapshot &out) {
    out.players.clear();
    out.inGame = false;
    out.triggerTarget = false;
    if (!process_.isOpen() || clientBase_ == 0) {
        return false;
    }
    out.attached = true;

    std::uintptr_t localPlayer = 0;
    if (!process_.read(clientBase_ + sig::dwLocalPlayer, localPlayer) || localPlayer == 0) {
        localPlayer_ = 0;
        return true;
    }
    localPlayer_ = localPlayer;

    int localHealth = 0;
    int localTeam = 0;
    std::uint8_t localLifeState = 1;
    process_.read(localPlayer + net::m_iHealth, localHealth);
    process_.read(localPlayer + net::m_iTeamNum, localTeam);
    process_.read(localPlayer + net::m_lifeState, localLifeState);
    out.localHealth = localHealth;
    out.localTeam = localTeam;

    Vec3 localOrigin{};
    process_.read(localPlayer + net::m_vecOrigin, localOrigin);
    out.localOrigin = localOrigin;
    out.inGame = localHealth > 0 && localLifeState == 0;

    ViewMatrix viewMatrix{};
    if (!process_.read(clientBase_ + sig::dwViewMatrix, viewMatrix)) {
        return true;
    }

    const float width = out.viewportWidth;
    const float height = out.viewportHeight;

    // В CS:GO список сущностей лежит прямо по client.dll + dwEntityList,
    // шаг между слотами — 0x10 байт.
    for (std::uint32_t i = 1; i <= kMaxEntityIndex; ++i) {
        std::uintptr_t entity = 0;
        if (!process_.read(clientBase_ + sig::dwEntityList + i * 0x10, entity) ||
            entity == 0 || entity == localPlayer) {
            continue;
        }

        std::uint8_t dormant = 1;
        process_.read(entity + net::m_bDormant, dormant);

        int health = 0;
        int team = 0;
        std::uint8_t lifeState = 1;
        process_.read(entity + net::m_iHealth, health);
        process_.read(entity + net::m_iTeamNum, team);
        process_.read(entity + net::m_lifeState, lifeState);
        if (team != 2 && team != 3) {
            continue;
        }

        Vec3 origin{};
        if (!process_.read(entity + net::m_vecOrigin, origin)) {
            continue;
        }
        Vec3 viewOffset{};
        process_.read(entity + net::m_vecViewOffset, viewOffset);
        const Vec3 head = origin + viewOffset;

        PlayerSnapshot player;
        player.index = static_cast<int>(i);
        player.health = health;
        player.team = team;
        player.dormant = dormant != 0;
        player.alive = health > 0 && health <= 100 && lifeState == 0;
        player.origin = origin;
        player.head = head;
        player.distance = distance3d(localOrigin, origin);
        player.name = "player " + std::to_string(i);

        if (width > 0.0f && height > 0.0f) {
            Vec2 foot{};
            Vec2 headScreen{};
            const bool footOk = worldToScreen(origin, viewMatrix, width, height, foot);
            const bool headOk = worldToScreen(head, viewMatrix, width, height, headScreen);
            if (footOk && headOk) {
                player.screenOrigin = foot;
                player.screenHead = headScreen;
                player.onScreen = true;
            }
        }

        out.players.push_back(std::move(player));
    }

    // Триггербот CS:GO: m_iCrosshairId — 1-based индекс сущности под прицелом.
    if (out.inGame && out.localTeam != 0) {
        int crosshairId = 0;
        if (process_.read(localPlayer + net::m_iCrosshairId, crosshairId) && crosshairId > 0 &&
            crosshairId <= 64) {
            // В разных сборках crosshairId трактуется как индекс или индекс-1;
            // проверяем оба варианта по уже прочитанному списку игроков.
            for (const PlayerSnapshot &player : out.players) {
                if (player.index != crosshairId && player.index != crosshairId - 1) {
                    continue;
                }
                if (!player.dormant && player.alive && player.team != out.localTeam &&
                    player.team != 0) {
                    out.triggerTarget = true;
                    break;
                }
            }
        }
    }

    return true;
}

}  // namespace cheat

#endif  // _WIN32
