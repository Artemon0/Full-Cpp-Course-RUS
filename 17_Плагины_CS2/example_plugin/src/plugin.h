// ============================================================================
// 17_Плагины_CS2 — учебный пример Metamod:Source плагина для CS2
// Основан на официальном samples/s2_sample_mm из alliedmodders/metamod-source
// (public domain) и дополнен комментариями на русском.
// ============================================================================

#ifndef _INCLUDE_CS2_COURSE_PLUGIN_H_
#define _INCLUDE_CS2_COURSE_PLUGIN_H_

#include <ISmmPlugin.h>
#include <engine2/isource2server.h>
#include <engine2/ivengineserver2.h>
#include <igameevents.h>
#include "version_gen.h"

class CoursePlugin : public ISmmPlugin, public IMetamodListener {
public:
    CoursePlugin();

    // --- ISmmPlugin -------------------------------------------------------
    bool Load(PluginId id, ISmmAPI *ismm, char *error, size_t maxlen, bool late) override;
    bool Unload(char *error, size_t maxlen) override;
    void AllPluginsLoaded() override;

    // --- IMetamodListener -------------------------------------------------
    void OnLevelInit(char const *pMapName, char const *pMapEntities,
                     char const *pOldLevel, char const *pLandmarkName,
                     bool loadGame, bool background) override;
    void OnLevelShutdown() override;

    // --- KHook обработчики ------------------------------------------------
    KHook::Return<void> Hook_GameFrame(IServerGameDLL *, bool simulating, bool bFirstTick,
                                       bool bLastTick);
    KHook::Return<void> Hook_OnClientConnected(IServerGameClients *, CPlayerSlot slot,
                                               const char *pszName, uint64 xuid,
                                               const char *pszNetworkID,
                                               const char *pszAddress, bool bFakePlayer);
    KHook::Return<void> Hook_ClientPutInServer(IServerGameClients *, CPlayerSlot slot,
                                               char const *pszName, int type, uint64 xuid);
    KHook::Return<void> Hook_ClientDisconnect(IServerGameClients *, CPlayerSlot slot,
                                              ENetworkDisconnectionReason reason,
                                              const char *pszName, uint64 xuid,
                                              const char *pszNetworkID);

    // --- Метаданные для `meta list` ---------------------------------------
    const char *GetAuthor() override { return PLUGIN_AUTHOR; }
    const char *GetName() override { return PLUGIN_DISPLAY_NAME; }
    const char *GetDescription() override { return PLUGIN_DESCRIPTION; }
    const char *GetURL() override { return PLUGIN_URL; }
    const char *GetLicense() override { return PLUGIN_LICENSE; }
    const char *GetVersion() override { return PLUGIN_FULL_VERSION; }
    const char *GetDate() override { return __DATE__; }
    const char *GetLogTag() override { return PLUGIN_LOGTAG; }

protected:
    // KHook::Virtual<Интерфейс, ТипВозврата, ТипыАргументов...>.
    // Хук ставится в Load() через .Add(interface) и снимается в Unload().
    KHook::Virtual<IServerGameDLL, void, bool, bool, bool> m_GameFrame;
    KHook::Virtual<IServerGameClients, void, CPlayerSlot, const char *, uint64,
                   const char *, const char *, bool> m_OnClientConnected;
    KHook::Virtual<IServerGameClients, void, CPlayerSlot, char const *, int, uint64>
        m_ClientPutInServer;
    KHook::Virtual<IServerGameClients, void, CPlayerSlot, ENetworkDisconnectionReason,
                   const char *, uint64, const char *> m_ClientDisconnect;
};

extern CoursePlugin g_ThisPlugin;

PLUGIN_GLOBALVARS();

#endif  // _INCLUDE_CS2_COURSE_PLUGIN_H_
