// Портативный самотест: JSON-парсер, загрузка оффсетов a2x/cs2-dumper,
// статические оффсеты CS:GO Legacy и математика world-to-screen.
// Собирается и запускается на Windows, Linux и macOS (в отличие от самого чита).

#include "cs2_offsets.h"
#include "csgo_offsets.hpp"
#include "json.h"
#include "cheat_math.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

int g_failures = 0;

void check(bool condition, const std::string &what) {
    if (condition) {
        std::cout << "  [OK] " << what << "\n";
    } else {
        std::cerr << "  [FAIL] " << what << "\n";
        ++g_failures;
    }
}

fs::path executableDir(const char *argv0) {
    std::error_code ec;
    const fs::path exe = fs::weakly_canonical(fs::absolute(argv0, ec), ec);
    if (!ec) {
        return exe.parent_path();
    }
    return fs::current_path();
}

void testJson() {
    std::cout << "JSON parser:\n";
    const std::string text =
        R"({"number": 123, "negative": -4.5e1, "flag": true, "nothing": null,)"
        R"( "text": "a\nb\u0041", "array": [1, 2, 3], "nested": {"key": "value"}})";

    cheat::json::Value root;
    std::string error;
    check(cheat::json::Value::parse(text, root, &error), "parse valid document");
    check(root.isObject(), "root is object");
    const auto *number = root.find("number");
    check(number && number->asInt() == 123, "integer value");
    const auto *negative = root.find("negative");
    check(negative && std::fabs(negative->asNumber() - (-45.0)) < 1e-9, "float exponent");
    const auto *flag = root.find("flag");
    check(flag && flag->asBool(), "bool value");
    const auto *nothing = root.find("nothing");
    check(nothing && nothing->isNull(), "null value");
    const auto *textValue = root.find("text");
    check(textValue && textValue->asString() == "a\nbA", "string escapes");
    const auto *array = root.find("array");
    check(array && array->isArray() && array->asArray().size() == 3, "array");
    const auto *nested = root.find("nested");
    check(nested && nested->find("key") &&
              nested->find("key")->asString() == "value",
          "nested object lookup");

    cheat::json::Value invalid;
    std::string invalidError;
    check(!cheat::json::Value::parse("{bad json", invalid, &invalidError) &&
              !invalidError.empty(),
          "reject malformed JSON");
}

void testCs2Offsets(const fs::path &dataDir) {
    std::cout << "CS2 offsets (a2x/cs2-dumper):\n";
    std::error_code ec;
    const bool dataExists = fs::is_directory(dataDir, ec);
    check(dataExists, "dumper data directory exists: " + dataDir.string());
    if (!dataExists) {
        return;
    }

    cheat::cs2::Cs2Offsets offsets;
    // До загрузки должны действовать значения из cs2_dumper_defaults.hpp.
    check(offsets.dwEntityList == cheat::cs2::dumper::client_dll::dwEntityList,
          "default dwEntityList matches generated header");
    check(offsets.m_iHealth == cheat::cs2::dumper::netvars::m_iHealth,
          "default m_iHealth matches generated header");
    check(offsets.buildNumber == cheat::cs2::dumper::kBuildNumber,
          "default build number matches generated header");

    std::string error;
    const bool loaded = cheat::cs2::loadCs2Offsets(dataDir, offsets, &error);
    check(loaded, "load offsets.json + client_dll.json: " + error);
    if (!loaded) {
        return;
    }
    check(offsets.loadedFromDumper, "loadedFromDumper flag");
    check(offsets.dwEntityList == cheat::cs2::dumper::client_dll::dwEntityList,
          "dumper dwEntityList matches generated header");
    check(offsets.dwLocalPlayerController ==
              cheat::cs2::dumper::client_dll::dwLocalPlayerController,
          "dumper dwLocalPlayerController matches generated header");
    check(offsets.dwLocalPlayerPawn == cheat::cs2::dumper::client_dll::dwLocalPlayerPawn,
          "dumper dwLocalPlayerPawn matches generated header");
    check(offsets.dwViewMatrix == cheat::cs2::dumper::client_dll::dwViewMatrix,
          "dumper dwViewMatrix matches generated header");
    check(offsets.m_iHealth == cheat::cs2::dumper::netvars::m_iHealth, "netvar m_iHealth");
    check(offsets.m_iTeamNum == cheat::cs2::dumper::netvars::m_iTeamNum, "netvar m_iTeamNum");
    check(offsets.m_lifeState == cheat::cs2::dumper::netvars::m_lifeState, "netvar m_lifeState");
    check(offsets.m_pGameSceneNode == cheat::cs2::dumper::netvars::m_pGameSceneNode,
          "netvar m_pGameSceneNode");
    check(offsets.m_vecViewOffset == cheat::cs2::dumper::netvars::m_vecViewOffset,
          "netvar m_vecViewOffset");
    check(offsets.m_bDormant == cheat::cs2::dumper::netvars::m_bDormant, "netvar m_bDormant");
    check(offsets.m_vecAbsOrigin == cheat::cs2::dumper::netvars::m_vecAbsOrigin,
          "netvar m_vecAbsOrigin");
    check(offsets.m_iIDEntIndex == cheat::cs2::dumper::netvars::m_iIDEntIndex,
          "netvar m_iIDEntIndex");
    check(offsets.m_hPlayerPawn == cheat::cs2::dumper::netvars::m_hPlayerPawn,
          "netvar m_hPlayerPawn");
    check(offsets.m_sSanitizedPlayerName ==
              cheat::cs2::dumper::netvars::m_sSanitizedPlayerName,
          "netvar m_sSanitizedPlayerName");

    // Отсутствующая папка не должна ломать дефолтные значения.
    cheat::cs2::Cs2Offsets fallback;
    std::string fallbackError;
    const bool missingLoaded = cheat::cs2::loadCs2Offsets(
        dataDir / "does-not-exist", fallback, &fallbackError);
    check(!missingLoaded && !fallbackError.empty(), "missing dumper dir reports error");
    check(fallback.dwEntityList == cheat::cs2::dumper::client_dll::dwEntityList,
          "defaults survive failed load");
}

void testCsgoOffsets() {
    std::cout << "CS:GO Legacy offsets (csgo_offsets.hpp):\n";
    namespace sig = cheat::csgo::signatures;
    namespace net = cheat::csgo::netvars;
    check(cheat::csgo::kDumpTimestamp == 1727190914, "dump timestamp constant");
    check(sig::dwLocalPlayer == 0xDEF97C, "dwLocalPlayer");
    check(sig::dwEntityList == 0x4E051DC, "dwEntityList");
    check(sig::dwViewMatrix == 0x4DF6024, "dwViewMatrix");
    check(sig::dwClientState == 0x59F19C, "dwClientState");
    check(sig::dwClientState_ViewAngles == 0x4D90, "dwClientState_ViewAngles");
    check(net::m_iHealth == 0x100, "m_iHealth");
    check(net::m_iTeamNum == 0xF4, "m_iTeamNum");
    check(net::m_vecOrigin == 0x138, "m_vecOrigin");
    check(net::m_vecViewOffset == 0x108, "m_vecViewOffset");
    check(net::m_dwBoneMatrix == 0x26A8, "m_dwBoneMatrix");
    check(net::m_bDormant == 0xED, "m_bDormant");
    check(net::m_iCrosshairId == 0x11838, "m_iCrosshairId");
}

void testMath() {
    std::cout << "World-to-screen math:\n";
    cheat::ViewMatrix identity{};
    identity.m[0] = 1.0f;
    identity.m[5] = 1.0f;
    identity.m[10] = 1.0f;
    identity.m[15] = 1.0f;

    cheat::Vec2 screen{};
    check(cheat::worldToScreen({0.0f, 0.0f, 0.0f}, identity, 800.0f, 600.0f, screen),
          "center point is visible");
    check(std::fabs(screen.x - 400.0f) < 0.01f && std::fabs(screen.y - 300.0f) < 0.01f,
          "center maps to screen center");

    check(cheat::worldToScreen({1.0f, 0.0f, 0.0f}, identity, 800.0f, 600.0f, screen),
          "right point is visible");
    check(std::fabs(screen.x - 800.0f) < 0.01f && std::fabs(screen.y - 300.0f) < 0.01f,
          "positive X maps to right edge");

    check(cheat::worldToScreen({0.0f, 1.0f, 0.0f}, identity, 800.0f, 600.0f, screen),
          "up point is visible");
    check(std::fabs(screen.x - 400.0f) < 0.01f && std::fabs(screen.y - 0.0f) < 0.01f,
          "positive Y maps to top edge");

    cheat::ViewMatrix behind{};
    behind.m[15] = -1.0f;
    check(!cheat::worldToScreen({0.0f, 0.0f, 0.0f}, behind, 800.0f, 600.0f, screen),
          "point behind camera rejected");

    check(std::fabs(cheat::distance3d({0, 0, 0}, {3, 4, 12}) - 13.0f) < 0.001f,
          "distance3d");
    check(std::fabs(cheat::length2d({3.0f, 4.0f}) - 5.0f) < 0.001f, "length2d");
}

}  // namespace

int main(int argc, char *argv[]) {
    std::cout << "=== Cheat core self-test ===\n";
    testJson();
    testCs2Offsets(argc > 1 ? fs::path(argv[1]) : executableDir(argv[0]) / "cs2dumper");
    testCsgoOffsets();
    testMath();

    if (g_failures == 0) {
        std::cout << "\nAll cheat core tests passed.\n";
        return 0;
    }
    std::cerr << "\nCheat core tests failed: " << g_failures << "\n";
    return 1;
}
