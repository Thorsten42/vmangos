// mod-hardcore: the status of a character and what the rules keep per character.
#include "mod_hardcore_internal.h"
#include <mutex>
#include <unordered_map>

namespace mod_hardcore
{
    namespace
    {
        // Read from any map thread (a creature checks the player it would attack, an announcement reads every
        // player's message level), so one lock over every character's entry.
        struct Entry
        {
            time_t immuneUntil = 0;
        };

        std::mutex g_lock;
        std::unordered_map<uint32, Entry> g_entries;
    }

    uint8 StatusOf(Player const* player)
    {
        return player ? player->GetHardcoreStatus() : uint8(HARDCORE_STATUS_NONE);
    }

    uint8 StatusOfGuid(uint32 guidLow)
    {
        if (Player const* player = sObjectMgr.GetPlayer(ObjectGuid(HIGHGUID_PLAYER, guidLow)))
            return player->GetHardcoreStatus();
        PlayerCacheData const* data = sObjectMgr.GetPlayerDataByGUID(guidLow);
        return data ? data->uiHardcoreStatus : uint8(HARDCORE_STATUS_NONE);
    }

    void ChangeStatus(Player* player, uint8 status)
    {
        player->SetHardcoreStatus(status);
    }

    void SetImmunity(Player const* player, uint32 seconds)
    {
        std::lock_guard<std::mutex> guard(g_lock);
        g_entries[player->GetGUIDLow()].immuneUntil = time(nullptr) + seconds;
    }

    bool HasImmunity(Unit const* unit)
    {
        if (!unit || !unit->IsPlayer())
            return false;
        std::lock_guard<std::mutex> guard(g_lock);
        auto itr = g_entries.find(unit->GetGUIDLow());
        if (itr == g_entries.end() || !itr->second.immuneUntil)
            return false;
        if (itr->second.immuneUntil >= time(nullptr))
            return true;
        itr->second.immuneUntil = 0;
        return false;
    }
}
