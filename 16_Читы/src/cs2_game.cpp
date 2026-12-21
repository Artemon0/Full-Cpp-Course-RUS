#include "cs2_game.h"

#ifdef _WIN32

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace cheat {

namespace {

constexpr std::uint32_t kMaxEntityIndex = 64;
constexpr std::uintptr_t kEntityChunkStride = 0x78;
constexpr std::uintptr_t kEntityChunkArrayOffset = 0x10;

}  // namespace

Cs2Game::Cs2Game(const std::filesystem::path &dumperDir) : dumperDir_(dumperDir) {}

bool Cs2Game::attach(std::string *error) {
    if (!process_.openByName(L"cs2.exe", error)) {
        return false;
    }
    clientBase_ = process_.moduleBase(L"client.dll", error);
    if (clientBase_ == 0) {
        process_.close();
        return false;
    }

    // Оффсеты: сначала пробуем папку вывода a2x/cs2-dumper (перечитываются
    // при каждом запуске), при неудаче остаются скомпилированные значения.
    if (!dumperDir_.empty()) {
        std::string dumperError;
        if (!cs2::loadCs2Offsets(dumperDir_, offsets_, &dumperError)) {
            offsets_.loadedFromDumper = false;
            offsets_.source = "compiled defaults (" + dumperError + ")";
        }
    } else {
        offsets_.loadedFromDumper = false;
        offsets_.source = "compiled defaults (a2x/cs2-dumper)";
    }
    return true;
}

std::string Cs2Game::offsetsInfo() const {
    char buffer[256];
    std::snprintf(buffer, sizeof(buffer),
                  "%s | build %llu | %s | dumper=%s",
                  offsets_.source.c_str(),
                  static_cast<unsigned long long>(offsets_.buildNumber),
                  offsets_.timestamp.c_str(),
                  offsets_.loadedFromDumper ? "yes" : "no");
    return buffer;
}

// CS2: CGameEntitySystem -> чанки по 512 сущностей. Указатель на чанк лежит
// в массиве по +0x10, шаг между чанками 8 байт, шаг внутри чанка 0x78.
// index/handle маскируются до 15 бит (младшие биты — серийный номер).
std::uintptr_t Cs2Game::entityFromIndex(std::uintptr_t entityList,
                                        std::uint32_t index) const {
    const std::uint32_t masked = index & 0x7FFF;
    std::uintptr_t chunk = 0;
    if (!process_.read(entityList + 8 * (masked >> 9) + kEntityChunkArrayOffset, chunk) ||
        chunk == 0) {
        return 0;
    }
    std::uintptr_t entity = 0;
    if (!process_.read(chunk + kEntityChunkStride * (masked & 0x1FF), entity)) {
        return 0;
    }
    return entity;
}

bool Cs2Game::update(GameSnapshot &out) {
    out.players.clear();
    out.inGame = false;
    out.triggerTarget = false;
    if (!process_.isOpen() || clientBase_ == 0) {
        return false;
    }
    out.attached = true;

    const auto &o = offsets_;

    // Локальный игрок: контроллер и пешка (pawn).
    std::uintptr_t localPawn = 0;
    if (!process_.read(clientBase_ + o.dwLocalPlayerPawn, localPawn) || localPawn == 0) {
        localPawn_ = 0;
        return true;
    }
    localPawn_ = localPawn;

    int localHealth = 0;
    int localTeam = 0;
    std::uint8_t localLifeState = 0;
    process_.read(localPawn + o.m_iHealth, localHealth);
    process_.read(localPawn + o.m_iTeamNum, localTeam);
    process_.read(localPawn + o.m_lifeState, localLifeState);
    out.localHealth = localHealth;
    out.localTeam = localTeam;

    std::uintptr_t localSceneNode = 0;
    process_.read(localPawn + o.m_pGameSceneNode, localSceneNode);
    localSceneNode_ = localSceneNode;
    if (localSceneNode != 0) {
        process_.read(localSceneNode + o.m_vecAbsOrigin, out.localOrigin);
    }

    // Если локальный игрок мёртв/в меню — ESP всё ещё может быть полезен
    // (наблюдение), поэтому inGame выставляем по наличию пешки.
    out.inGame = localHealth > 0 && localLifeState == 0;

    ViewMatrix viewMatrix{};
    if (!process_.read(clientBase_ + o.dwViewMatrix, viewMatrix)) {
        return true;
    }

    std::uintptr_t entityList = 0;
    if (!process_.read(clientBase_ + o.dwEntityList, entityList) || entityList == 0) {
        return true;
    }

    const float width = out.viewportWidth;
    const float height = out.viewportHeight;

    for (std::uint32_t i = 1; i <= kMaxEntityIndex; ++i) {
        const std::uintptr_t controller = entityFromIndex(entityList, i);
        if (controller == 0) {
            continue;
        }

        std::uint32_t pawnHandle = 0;
        if (!process_.read(controller + o.m_hPlayerPawn, pawnHandle) || pawnHandle == 0 ||
            pawnHandle == 0xFFFFFFFFu) {
            continue;
        }

        const std::uintptr_t pawn = entityFromIndex(entityList, pawnHandle);
        if (pawn == 0 || pawn == localPawn) {
            continue;
        }

        int health = 0;
        int team = 0;
        std::uint8_t lifeState = 1;
        process_.read(pawn + o.m_iHealth, health);
        process_.read(pawn + o.m_iTeamNum, team);
        process_.read(pawn + o.m_lifeState, lifeState);

        if (team != 2 && team != 3) {
            continue;
        }

        std::uintptr_t sceneNode = 0;
        if (!process_.read(pawn + o.m_pGameSceneNode, sceneNode) || sceneNode == 0) {
            continue;
        }

        std::uint8_t dormant = 1;
        process_.read(sceneNode + o.m_bDormant, dormant);

        Vec3 origin{};
        if (!process_.read(sceneNode + o.m_vecAbsOrigin, origin)) {
            continue;
        }
        Vec3 viewOffset{};
        process_.read(pawn + o.m_vecViewOffset, viewOffset);
        const Vec3 head = origin + viewOffset;

        PlayerSnapshot player;
        player.index = static_cast<int>(i);
        player.health = health;
        player.team = team;
        player.dormant = dormant != 0;
        player.alive = health > 0 && lifeState == 0;
        player.origin = origin;
        player.head = head;
        player.distance = distance3d(out.localOrigin, origin);

        char nameBuffer[64] = {};
        process_.readBytes(controller + o.m_sSanitizedPlayerName, nameBuffer,
                           sizeof(nameBuffer) - 1);
        if (nameBuffer[0] != '\0') {
            player.name = nameBuffer;
        } else {
            player.name = "player " + std::to_string(i);
        }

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

    // Триггербот: m_iIDEntIndex — индекс сущности под прицелом.
    if (out.inGame && out.localTeam != 0) {
        std::int32_t crosshairEntity = 0;
        if (process_.read(localPawn + o.m_iIDEntIndex, crosshairEntity) &&
            crosshairEntity > 0 && crosshairEntity < 0x8000) {
            const std::uintptr_t target =
                entityFromIndex(entityList, static_cast<std::uint32_t>(crosshairEntity));
            if (target != 0 && target != localPawn) {
                int targetHealth = 0;
                int targetTeam = 0;
                process_.read(target + o.m_iHealth, targetHealth);
                process_.read(target + o.m_iTeamNum, targetTeam);
                if ((targetTeam == 2 || targetTeam == 3) && targetTeam != out.localTeam &&
                    targetHealth > 0 && targetHealth <= 100) {
                    out.triggerTarget = true;
                }
            }
        }
    }

    return true;
}

}  // namespace cheat

#endif  // _WIN32
