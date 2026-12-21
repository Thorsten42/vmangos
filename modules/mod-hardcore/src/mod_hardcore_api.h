// SPDX-License-Identifier: GPL-2.0-or-later
// The hardcore mode of mod-hardcore for other modules: the status of a character and the way into the mode.
// Header-only. It reaches mod-hardcore through its WorldScript (a private hook id answered with a table of
// functions), so a module that includes it links nothing of mod-hardcore. Without mod-hardcore, or with
// mod-hardcore.Enable = 0, every character is HARDCORE_STATUS_NONE and the setters do nothing.
#pragma once

#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptObjects.h"
#include "Mcm/McmHooks.h"

namespace mod_hardcore
{

// `characters`.`mortality_status`
enum HardcoreStatus : uint8
{
    HARDCORE_STATUS_NONE     = 0,
    HARDCORE_STATUS_ALIVE    = 1,
    HARDCORE_STATUS_IMMORTAL = 2,   // reached the top level alive: the hardcore rules no longer apply
    HARDCORE_STATUS_DEAD     = 3,
    HARDCORE_STATUS_INFERNO  = 4,   // hardcore for good, also at the top level
};

// The statuses under the hardcore rules.
inline bool IsHardcoreStatus(uint8 status)
{
    return status == HARDCORE_STATUS_ALIVE || status == HARDCORE_STATUS_DEAD || status == HARDCORE_STATUS_INFERNO;
}

// A hook id above MCM_HOOK_WANT_LIMIT: never fired by the core, only by this header.
constexpr uint32 MOD_HARDCORE_API_HOOK = 0x48430001;

struct ApiTable
{
    uint32 size;
    uint8 (*statusOf)(uint32 guidLow);              // any character, online or not
    void (*setStatus)(Player* player, uint8 status);
    bool (*setup)(Player* player);                  // false when the character is hardcore already
};

struct ApiQuery : McmHookArgs
{
    ApiTable const* table;                          // out
};

inline ApiTable const* Api()
{
    // the modules register before the world starts, so the first call (a player's action) finds mod-hardcore
    static ApiTable const* const table = []()
    {
        ApiQuery query;
        query.size = sizeof(query);
        query.id = MOD_HARDCORE_API_HOOK;
        query.table = nullptr;
        ScriptRegistry<WorldScript>::ForEach([&](WorldScript* script)
        {
            if (!query.table)
                script->OnMcmHook(query.id, &query);
        });
        return query.table;
    }();
    return table;
}

inline uint8 GetStatusByGuid(uint32 guidLow)
{
    ApiTable const* api = Api();
    return api ? api->statusOf(guidLow) : uint8(HARDCORE_STATUS_NONE);
}

inline uint8 GetStatus(Player const* player)
{
    return player ? GetStatusByGuid(player->GetGUIDLow()) : uint8(HARDCORE_STATUS_NONE);
}

inline bool IsHardcore(Player const* player)
{
    return IsHardcoreStatus(GetStatus(player));
}

inline bool IsInferno(Player const* player)
{
    return GetStatus(player) == HARDCORE_STATUS_INFERNO;
}

inline void SetStatus(Player* player, uint8 status)
{
    if (ApiTable const* api = Api())
        api->setStatus(player, status);
}

// The way into the mode (money, items, bank, buyback, received mail and group are dropped).
inline bool SetupHardcoreMode(Player* player)
{
    ApiTable const* api = Api();
    return api && player ? api->setup(player) : false;
}

}
