#pragma once

#include "cs2_dumper_defaults.hpp"

#include <cstdint>
#include <filesystem>
#include <string>

namespace cheat::cs2 {

// Оффсеты CS2. По умолчанию заполнены значениями, сгенерированными
// tools/update_cs2_offsets.py из вывода a2x/cs2-dumper. Если рядом лежит
// папка cs2dumper с offsets.json/client_dll.json/info.json — значения
// перечитываются из неё во время запуска (loadCs2Offsets).
struct Cs2Offsets {
    bool loadedFromDumper = false;
    std::string source = "compiled defaults (a2x/cs2-dumper)";
    std::uint64_t buildNumber = dumper::kBuildNumber;
    std::string timestamp = dumper::kTimestamp;

    // client.dll
    std::uintptr_t dwEntityList = dumper::client_dll::dwEntityList;
    std::uintptr_t dwGameEntitySystem = dumper::client_dll::dwGameEntitySystem;
    std::uintptr_t dwLocalPlayerController = dumper::client_dll::dwLocalPlayerController;
    std::uintptr_t dwLocalPlayerPawn = dumper::client_dll::dwLocalPlayerPawn;
    std::uintptr_t dwViewMatrix = dumper::client_dll::dwViewMatrix;
    std::uintptr_t dwGameRules = dumper::client_dll::dwGameRules;
    std::uintptr_t dwPlantedC4 = dumper::client_dll::dwPlantedC4;
    std::uintptr_t dwGlowManager = dumper::client_dll::dwGlowManager;
    std::uintptr_t dwCSGOInput = dumper::client_dll::dwCSGOInput;

    // netvars (client_dll.json -> classes)
    std::uintptr_t m_iHealth = dumper::netvars::m_iHealth;
    std::uintptr_t m_iTeamNum = dumper::netvars::m_iTeamNum;
    std::uintptr_t m_lifeState = dumper::netvars::m_lifeState;
    std::uintptr_t m_pGameSceneNode = dumper::netvars::m_pGameSceneNode;
    std::uintptr_t m_vecViewOffset = dumper::netvars::m_vecViewOffset;
    std::uintptr_t m_bDormant = dumper::netvars::m_bDormant;
    std::uintptr_t m_vecAbsOrigin = dumper::netvars::m_vecAbsOrigin;
    std::uintptr_t m_iIDEntIndex = dumper::netvars::m_iIDEntIndex;
    std::uintptr_t m_hPlayerPawn = dumper::netvars::m_hPlayerPawn;
    std::uintptr_t m_sSanitizedPlayerName = dumper::netvars::m_sSanitizedPlayerName;
};

// Загружает offsets.json + client_dll.json (+ info.json) из папки вывода
// a2x/cs2-dumper. При ошибке возвращает false, out остаётся скомпилированными
// значениями по умолчанию, а error получает описание проблемы.
bool loadCs2Offsets(const std::filesystem::path &dumperDir, Cs2Offsets &out,
                    std::string *error = nullptr);

}  // namespace cheat::cs2
