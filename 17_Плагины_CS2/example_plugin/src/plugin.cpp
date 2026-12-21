// ============================================================================
// 17_Плагины_CS2 — учебный пример Metamod:Source плагина для CS2
//
// Что демонстрирует:
//   - загрузку интерфейсов движка/сервера через GET_V_IFACE_*;
//   - регистрацию ConVar'ов (CConVar<T>) и консольных команд (CON_COMMAND_F);
//   - хуки GameFrame и клиентских событий через KHook;
//   - IMetamodListener (OnLevelInit / OnLevelShutdown);
//   - корректное снятие хуков в Unload.
// ============================================================================

#include <cstdio>
#include <cstring>

#include "plugin.h"
#include "engine2/networkgameserverbase.h"
#include "engine2/inetworkserverservice.h"
#include "icvar.h"

CoursePlugin g_ThisPlugin;

IServerGameDLL *server = nullptr;
IServerGameClients *gameclients = nullptr;
IVEngineServer *engine = nullptr;
IGameEventManager2 *gameevents = nullptr;
ICvar *icvar = nullptr;

namespace {

constexpr int kMaxPlayers = 64;
bool g_connected[kMaxPlayers] = {};
int g_connectedCount = 0;
std::uint64_t g_frameCount = 0;
char g_currentMap[128] = "(no map)";

int connectedPlayers() {
    int count = 0;
    for (bool connected : g_connected) {
        if (connected) {
            ++count;
        }
    }
    return count;
}

}  // namespace

// Только во время активной игры (карта загружена), иначе nullptr.
CGlobalVars *GetGameGlobals() {
    if (!g_pNetworkServerService) {
        return nullptr;
    }
    INetworkGameServer *serverPtr = g_pNetworkServerService->GetIGameServer();
    if (!serverPtr) {
        return nullptr;
    }
    return serverPtr->GetGlobals();
}

// ---------------------------------------------------------------------------
// ConVar'ы: доступны в консоли сервера как mm_course_enabled и
// mm_course_frame_log_interval.
// ---------------------------------------------------------------------------
CConVar<bool> g_courseEnabled("mm_course_enabled", FCVAR_NONE,
                              "Включён ли учебный плагин 17_Плагины_CS2", true);
CConVar<int> g_courseFrameInterval("mm_course_frame_log_interval", FCVAR_NONE,
                                   "Как часто печатать счётчик тиков (0 — никогда)",
                                   0, true, 0, true, 100000);

// ---------------------------------------------------------------------------
// Консольные команды. CON_COMMAND_F определяет функцию с сигнатурой
// (const CCommandContext &context, const CCommand &args).
// ---------------------------------------------------------------------------
CON_COMMAND_F(mm_course_hello, "Поздороваться из учебного Metamod-плагина", FCVAR_NONE) {
    META_CONPRINTF("[COURSE] Привет! Слот вызвавшего: %d, команда: %s\n",
                   context.GetPlayerSlot(), args.GetCommandString());
}

CON_COMMAND_F(mm_course_status, "Показать состояние учебного плагина", FCVAR_NONE) {
    META_CONPRINTF("[COURSE] Карта: %s\n", g_currentMap);
    META_CONPRINTF("[COURSE] enabled=%d, frame_interval=%d, кадров обработано: %llu\n",
                   g_courseEnabled.Get() ? 1 : 0, g_courseFrameInterval.Get(),
                   static_cast<unsigned long long>(g_frameCount));
    META_CONPRINTF("[COURSE] Подключено игроков (по хукам): %d (массив: %d)\n",
                   g_connectedCount, connectedPlayers());
}

CoursePlugin::CoursePlugin()
    : m_GameFrame(&IServerGameDLL::GameFrame, this, nullptr, &CoursePlugin::Hook_GameFrame),
      m_OnClientConnected(&IServerGameClients::OnClientConnected, this,
                          &CoursePlugin::Hook_OnClientConnected, nullptr),
      m_ClientPutInServer(&IServerGameClients::ClientPutInServer, this,
                          &CoursePlugin::Hook_ClientPutInServer, nullptr),
      m_ClientDisconnect(&IServerGameClients::ClientDisconnect, this, nullptr,
                         &CoursePlugin::Hook_ClientDisconnect) {}

PLUGIN_EXPOSE(CoursePlugin, g_ThisPlugin);

bool CoursePlugin::Load(PluginId id, ISmmAPI *ismm, char *error, size_t maxlen, bool late) {
    // PLUGIN_SAVEVARS() заполняет g_SMAPI, g_PLAPI, g_PLID и т.д.
    PLUGIN_SAVEVARS();

    GET_V_IFACE_CURRENT(GetEngineFactory, engine, IVEngineServer, INTERFACEVERSION_VENGINESERVER);
    GET_V_IFACE_CURRENT(GetEngineFactory, icvar, ICvar, CVAR_INTERFACE_VERSION);
    GET_V_IFACE_ANY(GetServerFactory, server, IServerGameDLL, INTERFACEVERSION_SERVERGAMEDLL);
    GET_V_IFACE_ANY(GetServerFactory, gameclients, IServerGameClients,
                    INTERFACEVERSION_SERVERGAMECLIENTS);
    GET_V_IFACE_ANY(GetEngineFactory, g_pNetworkServerService, INetworkServerService,
                    NETWORKSERVERSERVICE_INTERFACE_VERSION);

    // Подписываемся на события Metamod (OnLevelInit / OnLevelShutdown и др.).
    g_SMAPI->AddListener(this, this);

    // Ставим хуки. Каждый KHook::Virtual привязывается к объекту интерфейса.
    m_GameFrame.Add(server);
    m_OnClientConnected.Add(gameclients);
    m_ClientPutInServer.Add(gameclients);
    m_ClientDisconnect.Add(gameclients);

    // Без этой строки CConVar/CON_COMMAND_F не будут знать о ICvar.
    g_pCVar = icvar;
    META_CONVAR_REGISTER(FCVAR_RELEASE | FCVAR_GAMEDLL);

    META_CONPRINTF("[COURSE] Плагин загружен (late=%s). Команды: mm_course_hello, "
                   "mm_course_status\n",
                   late ? "true" : "false");
    (void)error;
    (void)maxlen;
    return true;
}

bool CoursePlugin::Unload(char *error, size_t maxlen) {
    // Снимаем хуки до выгрузки DLL — иначе движок вызовет код выгруженной
    // библиотеки и сервер упадёт.
    m_GameFrame.Remove(server);
    m_OnClientConnected.Remove(gameclients);
    m_ClientPutInServer.Remove(gameclients);
    m_ClientDisconnect.Remove(gameclients);

    // Если вы регистрировали слушателей IGameEventManager2 (урок 7) —
    // снимите их здесь через RemoveListener до выгрузки плагина.

    META_CONPRINTF("[COURSE] Плагин выгружен.\n");
    (void)error;
    (void)maxlen;
    return true;
}

void CoursePlugin::AllPluginsLoaded() {
    // Здесь удобно искать другие плагины (например, через ISmmAPI) и
    // регистрировать события, когда все плагины уже загружены.
}

void CoursePlugin::OnLevelInit(char const *pMapName, char const * /*pMapEntities*/,
                               char const * /*pOldLevel*/, char const * /*pLandmarkName*/,
                               bool /*loadGame*/, bool /*background*/) {
    std::snprintf(g_currentMap, sizeof(g_currentMap), "%s",
                  pMapName ? pMapName : "(unknown)");
    std::memset(g_connected, 0, sizeof(g_connected));
    g_connectedCount = 0;
    g_frameCount = 0;
    META_CONPRINTF("[COURSE] OnLevelInit: %s\n", g_currentMap);
}

void CoursePlugin::OnLevelShutdown() {
    g_connectedCount = 0;
    std::memset(g_connected, 0, sizeof(g_connected));
    META_CONPRINTF("[COURSE] OnLevelShutdown\n");
}

// Возврат KHook::Return<T>{KHook::Action::Ignore} означает «не вмешиваться,
// передать вызов дальше». Action::Supercede/Override позволяют подменить
// результат — см. README курса, урок 6.
KHook::Return<void> CoursePlugin::Hook_GameFrame(IServerGameDLL *, bool simulating,
                                                 bool /*bFirstTick*/, bool /*bLastTick*/) {
    ++g_frameCount;
    const int interval = g_courseFrameInterval.Get();
    if (g_courseEnabled.Get() && interval > 0 &&
        g_frameCount % static_cast<std::uint64_t>(interval) == 0) {
        META_CONPRINTF("[COURSE] tick=%llu simulating=%d map=%s players=%d\n",
                       static_cast<unsigned long long>(g_frameCount), simulating ? 1 : 0,
                       g_currentMap, g_connectedCount);
    }
    return {KHook::Action::Ignore};
}

KHook::Return<void> CoursePlugin::Hook_OnClientConnected(IServerGameClients *, CPlayerSlot slot,
                                                         const char *pszName, uint64 xuid,
                                                         const char * /*pszNetworkID*/,
                                                         const char * /*pszAddress*/,
                                                         bool bFakePlayer) {
    META_CONPRINTF("[COURSE] OnClientConnected(slot=%d, name=%s, xuid=%llu, fake=%d)\n",
                   slot.Get(), pszName, static_cast<unsigned long long>(xuid),
                   bFakePlayer ? 1 : 0);
    return {KHook::Action::Ignore};
}

KHook::Return<void> CoursePlugin::Hook_ClientPutInServer(IServerGameClients *, CPlayerSlot slot,
                                                         char const *pszName, int type,
                                                         uint64 /*xuid*/) {
    const int index = slot.Get();
    if (index >= 0 && index < kMaxPlayers && !g_connected[index]) {
        g_connected[index] = true;
        ++g_connectedCount;
    }
    META_CONPRINTF("[COURSE] ClientPutInServer(slot=%d, name=%s, type=%d)\n", index,
                   pszName, type);
    return {KHook::Action::Ignore};
}

KHook::Return<void> CoursePlugin::Hook_ClientDisconnect(IServerGameClients *, CPlayerSlot slot,
                                                        ENetworkDisconnectionReason reason,
                                                        const char *pszName, uint64 /*xuid*/,
                                                        const char * /*pszNetworkID*/) {
    const int index = slot.Get();
    if (index >= 0 && index < kMaxPlayers && g_connected[index]) {
        g_connected[index] = false;
        --g_connectedCount;
    }
    META_CONPRINTF("[COURSE] ClientDisconnect(slot=%d, name=%s, reason=%d)\n", index, pszName,
                   static_cast<int>(reason));
    return {KHook::Action::Ignore};
}
