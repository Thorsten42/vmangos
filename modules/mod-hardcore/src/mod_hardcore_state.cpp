// mod-hardcore: the status of a character and what the rules keep per character.
#include "mod_hardcore_internal.h"
#include "Config/Config.h"
#include <mutex>
#include <shared_mutex>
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
            int32 messageLevel = -1;        // .hcmessages, negative while unset
        };

        std::mutex g_lock;
        std::unordered_map<uint32, Entry> g_entries;

        // a slow world update counts for the next few; hardcore characters do not die meanwhile
        std::mutex g_diffLock;
        uint32 g_diffProtection = 1100;
        uint32 g_diffHits = 0;
        uint32 g_diffTick = 0;
        bool g_diffCounted = false;

        // `characters`.`mortality_status` of every character that has one, read at startup and kept here; the
        // characters row is written with the character (MCM_HOOK_PLAYER_SAVE). Read from any thread.
        std::shared_mutex g_statusLock;
        std::unordered_map<uint32, uint8> g_status;
    }

    void LoadStatuses()
    {
        // the columns and the death log the mode needs (also made by the core's characters migration of 2026-12-10)
        std::unique_ptr<QueryResult> column(CharacterDatabase.Query("SELECT 1 FROM `information_schema`.`COLUMNS` WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'characters' AND `COLUMN_NAME` = 'mortality_status'"));
        if (!column)
            CharacterDatabase.DirectExecute("ALTER TABLE `characters` ADD COLUMN `mortality_status` tinyint(3) unsigned NOT NULL DEFAULT 0 AFTER `world_phase_mask`");
        CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS `hardcore_deaths` (`guid` int(10) unsigned NOT NULL COMMENT 'Character Global Unique Identifier', `race` tinyint(3) unsigned NOT NULL DEFAULT 0, `class` tinyint(3) unsigned NOT NULL DEFAULT 0, `level` tinyint(3) unsigned NOT NULL DEFAULT 0, `attacker_entry` int(10) unsigned NOT NULL DEFAULT 0 COMMENT 'creature that attacked first, 0 for none or a player', `position_x` float NOT NULL DEFAULT 0, `position_y` float NOT NULL DEFAULT 0, `position_z` float NOT NULL DEFAULT 0, `map` int(10) unsigned NOT NULL DEFAULT 0, PRIMARY KEY (`guid`)) ENGINE=InnoDB DEFAULT CHARSET=utf8 ROW_FORMAT=DYNAMIC");

        std::unique_lock<std::shared_mutex> guard(g_statusLock);
        g_status.clear();
        std::unique_ptr<QueryResult> result(CharacterDatabase.Query("SELECT `guid`, `mortality_status` FROM `characters` WHERE `mortality_status` <> 0"));
        if (result)
        {
            do
            {
                Field* fields = result->Fetch();
                g_status[fields[0].GetUInt32()] = fields[1].GetUInt8();
            } while (result->NextRow());
        }
        sLog.outString("[mod-hardcore] %u characters with a hardcore status", uint32(g_status.size()));
    }

    // the characters row is a REPLACE: the status goes back into it in the same transaction
    void SaveStatus(Player const* player)
    {
        CharacterDatabase.PExecute("UPDATE `characters` SET `mortality_status` = %u WHERE `guid` = %u", uint32(StatusOfGuid(player->GetGUIDLow())), player->GetGUIDLow());
    }

    // a new character has none (its row has the column's default)
    void ClearStatus(uint32 guidLow)
    {
        std::unique_lock<std::shared_mutex> guard(g_statusLock);
        g_status.erase(guidLow);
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

    void DiffVetoLog(Unit const* victim)
    {
        static uint32 lastLog = 0;
        uint32 const now = World::GetCurrentMSTime();
        uint32 hits;
        {
            std::lock_guard<std::mutex> guard(g_diffLock);
            hits = g_diffHits;
        }
        if (now - lastLog < 1000)
            return;
        lastLog = now;
        sLog.outString("[mod-hardcore] %s: a lethal hit refused, slow-world counter %u, last diff %u ms, limit %u ms", victim->GetName(), hits, World::GetCurrentDiff(), g_diffProtection);
    }

    uint8 StatusOf(Player const* player)
    {
        return player ? StatusOfGuid(player->GetGUIDLow()) : uint8(HARDCORE_STATUS_NONE);
    }

    uint8 StatusOfGuid(uint32 guidLow)
    {
        std::shared_lock<std::shared_mutex> guard(g_statusLock);
        auto itr = g_status.find(guidLow);
        return itr == g_status.end() ? uint8(HARDCORE_STATUS_NONE) : itr->second;
    }

    // written to the database with the character, as the status always was
    void ChangeStatus(Player* player, uint8 status)
    {
        uint8 oldStatus;
        {
            std::unique_lock<std::shared_mutex> guard(g_statusLock);
            uint8& entry = g_status[player->GetGUIDLow()];
            oldStatus = entry;
            entry = status;
        }
        if (oldStatus != status)
            OnStatusChanged(player, oldStatus, status);
    }

    void SetImmunity(Player const* player, uint32 seconds)
    {
        std::lock_guard<std::mutex> guard(g_lock);
        g_entries[player->GetGUIDLow()].immuneUntil = time(nullptr) + seconds;
    }

    uint32 MessageLevel(Player const* player, uint32 defaultLevel)
    {
        std::lock_guard<std::mutex> guard(g_lock);
        auto itr = g_entries.find(player->GetGUIDLow());
        if (itr == g_entries.end() || itr->second.messageLevel < 0)
            return defaultLevel;
        return uint32(itr->second.messageLevel);
    }

    void SetMessageLevel(Player const* player, int32 level)
    {
        std::lock_guard<std::mutex> guard(g_lock);
        g_entries[player->GetGUIDLow()].messageLevel = level;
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
        itr->second.messageLevel = -1;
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

    namespace
    {
        // The status in the database. Registered also with mod-hardcore.Enable = 0: the characters row is a
        // REPLACE, and without this the first save of a hardcore character would reset its status.
        class HardcoreStatusStore : public WorldScript
        {
        public:
            explicit HardcoreStatusStore(bool enabled) : WorldScript("mod-hardcore_status", {}), m_enabled(enabled) {}

            bool OnMcmHook(uint32 id, McmHookArgs const* args) override
            {
                if (id == MCM_HOOK_PLAYER_SAVE)
                {
                    if (auto* hook = HookArgs<McmHookPlayerSave>(args))
                        if (Player const* player = static_cast<Player const*>(hook->player))
                            SaveStatus(player);
                }
                else if (id == MCM_HOOK_CHAR_CREATE_EXTRA)
                {
                    if (auto* hook = HookArgs<McmHookCharCreateExtra>(args))
                        ClearStatus(hook->guid_low);
                }
                // a dead hardcore character shows as locked in the character list
                else if (id == MCM_HOOK_CHAR_ENUM_FLAGS && m_enabled)
                {
                    if (auto* hook = HookArgs<McmHookCharEnumFlags>(args))
                        if (StatusOfGuid(hook->guid_low) == HARDCORE_STATUS_DEAD)
                            hook->flags |= CHARACTER_FLAG_LOCKED_FOR_TRANSFER;
                }
                return false;
            }

        private:
            bool m_enabled;
        };
    }

    void RegisterStatusStore(bool enabled)
    {
        LoadStatuses();
        McmWantHook(MCM_HOOK_PLAYER_SAVE);
        if (enabled)
            McmWantHook(MCM_HOOK_CHAR_ENUM_FLAGS);
        new HardcoreStatusStore(enabled);
    }
}
