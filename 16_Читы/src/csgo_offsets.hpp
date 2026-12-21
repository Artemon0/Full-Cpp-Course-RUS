/*
 * ============================================================================
 * CS:GO Legacy — статические оффсеты (отдельный файл, как и просили)
 * ============================================================================
 * Ветка CS:GO Legacy больше не обновляется, поэтому оффсеты клиента
 * зафиксированы здесь и не зависят от внешнего дампера.
 *
 * Источник значений: hazedumper-совместимый дамп для CS:GO Legacy
 * (timestamp 1727190914, 2024-09-24, "still works").
 *
 * Все смещения — от базы client.dll (для сигнатур/нетваров) или от
 * указателя на сущность (для netvars). Если вы обновляете файл под
 * конкретный билд игры — меняйте только этот заголовок.
 * ============================================================================
 */

#pragma once

#include <cstdint>

namespace cheat::csgo {

// Версия дампа (unix time), просто для информации в логе.
inline constexpr std::int64_t kDumpTimestamp = 1727190914;

// Смещения в client.dll (сигнатуры / глобальные указатели).
namespace signatures {

inline constexpr std::uintptr_t dwLocalPlayer = 0xDEF97C;
inline constexpr std::uintptr_t dwEntityList = 0x4E051DC;
inline constexpr std::uintptr_t dwViewMatrix = 0x4DF6024;
inline constexpr std::uintptr_t dwClientState = 0x59F19C;
inline constexpr std::uintptr_t dwClientState_ViewAngles = 0x4D90;
inline constexpr std::uintptr_t dwClientState_GetLocalPlayer = 0x180;
inline constexpr std::uintptr_t dwGlowObjectManager = 0x535FCB8;
inline constexpr std::uintptr_t dwForceJump = 0x52C0F50;
inline constexpr std::uintptr_t dwForceAttack = 0x3233024;
inline constexpr std::uintptr_t dwForceAttack2 = 0x3233030;
inline constexpr std::uintptr_t dwPlayerResource = 0x3231380;
inline constexpr std::uintptr_t dwGameRulesProxy = 0x5334764;
inline constexpr std::uintptr_t dwSensitivity = 0xDF3B98;

}  // namespace signatures

// Смещения полей внутри объектов игры (netvars).
namespace netvars {

inline constexpr std::uintptr_t m_iHealth = 0x100;
inline constexpr std::uintptr_t m_iTeamNum = 0xF4;
inline constexpr std::uintptr_t m_lifeState = 0x25F;
inline constexpr std::uintptr_t m_fFlags = 0x104;
inline constexpr std::uintptr_t m_vecOrigin = 0x138;
inline constexpr std::uintptr_t m_vecViewOffset = 0x108;
inline constexpr std::uintptr_t m_dwBoneMatrix = 0x26A8;
inline constexpr std::uintptr_t m_bDormant = 0xED;
inline constexpr std::uintptr_t m_bSpotted = 0x93D;
inline constexpr std::uintptr_t m_bSpottedByMask = 0x980;
inline constexpr std::uintptr_t m_iGlowIndex = 0x10488;
inline constexpr std::uintptr_t m_iCrosshairId = 0x11838;
inline constexpr std::uintptr_t m_iShotsFired = 0x103E0;
inline constexpr std::uintptr_t m_aimPunchAngle = 0x303C;
inline constexpr std::uintptr_t m_bIsScoped = 0x9974;
inline constexpr std::uintptr_t m_bHasDefuser = 0x117DC;
inline constexpr std::uintptr_t m_bHasHelmet = 0x117C0;
inline constexpr std::uintptr_t m_flFlashDuration = 0x10470;
inline constexpr std::uintptr_t m_hActiveWeapon = 0x2F08;
inline constexpr std::uintptr_t m_iFOV = 0x31F4;
inline constexpr std::uintptr_t m_szLastPlaceName = 0x35C4;

}  // namespace netvars

}  // namespace cheat::csgo
