#include "cs2_offsets.h"

#include "json.h"

#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

namespace cheat::cs2 {

namespace {

bool readTextFile(const std::filesystem::path &path, std::string &out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return false;
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    out = ss.str();
    return true;
}

bool readOffset(const json::Value &obj, std::string_view key, std::uintptr_t &dest,
                bool required, const char *moduleName) {
    const json::Value *value = obj.find(key);
    if (!value || !value->isNumber()) {
        if (required) {
            return false;
        }
        return true;
    }
    dest = static_cast<std::uintptr_t>(value->asInt());
    (void)moduleName;
    return true;
}

std::uintptr_t resolveField(const json::Value &classes, std::string_view className,
                            std::string_view field, bool &found) {
    found = false;
    std::string current(className);
    for (int depth = 0; depth < 32 && !current.empty(); ++depth) {
        const json::Value *cls = classes.find(current);
        if (!cls) {
            return 0;
        }
        const json::Value *fields = cls->find("fields");
        if (fields) {
            const json::Value *value = fields->find(field);
            if (value && value->isNumber()) {
                found = true;
                return static_cast<std::uintptr_t>(value->asInt());
            }
        }
        const json::Value *parent = cls->find("parent");
        if (!parent || !parent->isString()) {
            break;
        }
        current = parent->asString();
    }
    return 0;
}

}  // namespace

bool loadCs2Offsets(const std::filesystem::path &dumperDir, Cs2Offsets &out,
                    std::string *error) {
    const auto fail = [&](const std::string &message) {
        if (error) {
            *error = message;
        }
        return false;
    };

    std::string offsetsText;
    const auto offsetsPath = dumperDir / "offsets.json";
    if (!readTextFile(offsetsPath, offsetsText)) {
        return fail("не удалось прочитать " + offsetsPath.string());
    }

    json::Value root;
    std::string parseError;
    if (!json::Value::parse(offsetsText, root, &parseError)) {
        return fail("offsets.json: " + parseError);
    }
    const json::Value *client = root.find("client.dll");
    if (!client || !client->isObject()) {
        return fail("offsets.json: нет объекта client.dll");
    }

    Cs2Offsets parsed = out;
    if (!readOffset(*client, "dwEntityList", parsed.dwEntityList, true, "client.dll") ||
        !readOffset(*client, "dwLocalPlayerController", parsed.dwLocalPlayerController, true,
                    "client.dll") ||
        !readOffset(*client, "dwLocalPlayerPawn", parsed.dwLocalPlayerPawn, true, "client.dll") ||
        !readOffset(*client, "dwViewMatrix", parsed.dwViewMatrix, true, "client.dll")) {
        return fail("offsets.json: отсутствуют обязательные смещения client.dll");
    }
    readOffset(*client, "dwGameEntitySystem", parsed.dwGameEntitySystem, false, "client.dll");
    readOffset(*client, "dwGameRules", parsed.dwGameRules, false, "client.dll");
    readOffset(*client, "dwPlantedC4", parsed.dwPlantedC4, false, "client.dll");
    readOffset(*client, "dwGlowManager", parsed.dwGlowManager, false, "client.dll");
    readOffset(*client, "dwCSGOInput", parsed.dwCSGOInput, false, "client.dll");

    // info.json — необязателен, но полезен для лога.
    std::string infoText;
    if (readTextFile(dumperDir / "info.json", infoText)) {
        json::Value info;
        std::string infoError;
        if (json::Value::parse(infoText, info, &infoError)) {
            if (const auto *build = info.find("build_number"); build && build->isNumber()) {
                parsed.buildNumber = static_cast<std::uint64_t>(build->asInt());
            }
            if (const auto *ts = info.find("timestamp"); ts && ts->isString()) {
                parsed.timestamp = ts->asString();
            }
        }
    }

    // client_dll.json — netvars классов. Если файла нет, остаются значения
    // из cs2_dumper_defaults.hpp (сгенерированы из того же вывода dumper'а).
    std::string classesText;
    if (readTextFile(dumperDir / "client_dll.json", classesText)) {
        json::Value classesRoot;
        std::string classesError;
        if (json::Value::parse(classesText, classesRoot, &classesError)) {
            const json::Value *clientModule = classesRoot.find("client.dll");
            const json::Value *classes =
                clientModule ? clientModule->find("classes") : nullptr;
            if (classes && classes->isObject()) {
                const auto load = [&](std::string_view className, std::string_view field,
                                      std::uintptr_t &dest) {
                    bool found = false;
                    const auto value = resolveField(*classes, className, field, found);
                    if (found) {
                        dest = value;
                    }
                };
                load("C_BaseEntity", "m_iHealth", parsed.m_iHealth);
                load("C_BaseEntity", "m_iTeamNum", parsed.m_iTeamNum);
                load("C_BaseEntity", "m_lifeState", parsed.m_lifeState);
                load("C_BaseEntity", "m_pGameSceneNode", parsed.m_pGameSceneNode);
                load("C_BaseModelEntity", "m_vecViewOffset", parsed.m_vecViewOffset);
                load("CGameSceneNode", "m_bDormant", parsed.m_bDormant);
                load("CGameSceneNode", "m_vecAbsOrigin", parsed.m_vecAbsOrigin);
                load("C_CSPlayerPawn", "m_iIDEntIndex", parsed.m_iIDEntIndex);
                load("CCSPlayerController", "m_hPlayerPawn", parsed.m_hPlayerPawn);
                load("CCSPlayerController", "m_sSanitizedPlayerName",
                     parsed.m_sSanitizedPlayerName);
            }
        }
    }

    parsed.loadedFromDumper = true;
    parsed.source = "a2x/cs2-dumper output: " + dumperDir.string();
    out = parsed;
    if (error) {
        error->clear();
    }
    return true;
}

}  // namespace cheat::cs2
