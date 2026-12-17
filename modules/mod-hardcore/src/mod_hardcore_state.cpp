// mod-hardcore: the status of a character and what the rules keep per character.
#include "mod_hardcore_internal.h"
#include "Config/Config.h"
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
            uint32 kickTimer = 0;           // a dead character is logged out when it runs out
            uint32 saveTimer = 0;           // the inventory of a fresh hardcore character is saved when it runs out
        };

        std::mutex g_lock;
        std::unordered_map<uint32, Entry> g_entries;

        // a slow world update counts for the next few; hardcore characters do not die meanwhile
        std::mutex g_diffLock;
        uint32 g_diffProtection = 1100;
        uint32 g_diffHits = 0;
        uint32 g_diffTick = 0;
        bool g_diffCounted = false;
    }

    void LoadStateConfig()
    {
        std::lock_guard<std::mutex> guard(g_diffLock);
        g_diffProtection = sConfig.GetIntDefault("Hardcore.DiffProtection", 1100);
    }

    // Counted once per world tick, before anything of the tick asks: the first question of a tick or the
    // world update hook at its end, whichever comes first.
    static void CountTick()
    {
        uint32 const tick = World::GetCurrentMSTime();
        if (g_diffCounted && tick == g_diffTick)
            return;
        g_diffCounted = true;
        g_diffTick = tick;
        if (World::GetCurrentDiff() > g_diffProtection && g_diffHits < 20)
            g_diffHits += 5;
        if (g_diffHits > 0)
            --g_diffHits;
    }

    void OnWorldTick()
    {
        std::lock_guard<std::mutex> guard(g_diffLock);
        CountTick();
    }

    bool HitsDiffThreshold()
    {
        std::lock_guard<std::mutex> guard(g_diffLock);
        CountTick();
        return g_diffHits > 0;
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

    uint32 MessageLevel(Player const* player, uint32 defaultLevel)
    {
        return player->GetHardcoreMessageLevel(defaultLevel);
    }

    void SetMessageLevel(Player const* player, int32 level)
    {
        const_cast<Player*>(player)->SetHardcoreMessageLevel(level);
    }

    void SetKickTimer(Player const* player, uint32 ms)
    {
        std::lock_guard<std::mutex> guard(g_lock);
        g_entries[player->GetGUIDLow()].kickTimer = ms;
    }

    void ScheduleItemSave(Player const* player)
    {
        std::lock_guard<std::mutex> guard(g_lock);
        Entry& entry = g_entries[player->GetGUIDLow()];
        if (!entry.saveTimer)
            entry.saveTimer = 1 * IN_MILLISECONDS;
    }

    // Player::Update of the character, on its map thread
    void UpdateTimers(Player* player, uint32 diff)
    {
        bool kick = false;
        bool save = false;
        bool const dead = StatusOf(player) == HARDCORE_STATUS_DEAD;
        bool const hardcore = IsHc(player);
        {
            std::lock_guard<std::mutex> guard(g_lock);
            auto itr = g_entries.find(player->GetGUIDLow());
            if (itr == g_entries.end())
                return;
            Entry& entry = itr->second;
            if (dead && entry.kickTimer)
            {
                if (diff >= entry.kickTimer)
                {
                    entry.kickTimer = 0;
                    kick = true;
                }
                else
                    entry.kickTimer -= diff;
            }
            if (!kick && entry.saveTimer && hardcore)
            {
                if (diff >= entry.saveTimer)
                {
                    entry.saveTimer = 0;
                    save = true;
                }
                else
                    entry.saveTimer -= diff;
            }
        }
        if (kick)
            player->GetSession()->LogoutRequest(time(nullptr) - 20);
        else if (save)
            player->SaveInventoryAndGoldToDB();
    }

    // the character left the world: its timers and its immunity end with it
    void Forget(Player const* player)
    {
        std::lock_guard<std::mutex> guard(g_lock);
        auto itr = g_entries.find(player->GetGUIDLow());
        if (itr == g_entries.end())
            return;
        itr->second.immuneUntil = 0;
        itr->second.kickTimer = 0;
        itr->second.saveTimer = 0;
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
