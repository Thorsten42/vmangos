// SPDX-License-Identifier: GPL-2.0-or-later
// Daily quests: every quest with SpecialFlags & 4 that a player has finished is made available again when the stored reset time
// (`daily_quest_timer.nextResetTime`, one row) has passed; the next reset is the coming midnight (database clock). Checked every 60 s.
// Offline players' finished dailies are removed from character_queststatus.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "World.h"
#include "WorldSession.h"
#include <memory>

#include <ctime>
#include <string>
#include <vector>

namespace
{
    std::vector<uint32> g_dailies;
    uint64 g_nextReset = 0;
    uint32 g_check = 0;

    void Load()
    {
        g_dailies.clear();
        for (auto const& itr : sObjectMgr.GetQuestTemplates())
            if (itr.second->HasSpecialFlag(QUEST_SPECIAL_FLAG_DAILY))
                g_dailies.push_back(itr.first);

        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `nextResetTime` FROM `daily_quest_timer` LIMIT 1"));
        if (!result)
        {
            // an empty table would reset every minute: seed the coming midnight
            WorldDatabase.DirectExecute("INSERT INTO `daily_quest_timer` (`nextResetTime`) VALUES (UNIX_TIMESTAMP(CURDATE() + INTERVAL 1 DAY))");
            result = WorldDatabase.Query("SELECT `nextResetTime` FROM `daily_quest_timer` LIMIT 1");
        }
        g_nextReset = result ? result->Fetch()[0].GetUInt64() : 0;
        sLog.outString("Loaded %u daily quests, next reset at %u.", uint32(g_dailies.size()), uint32(g_nextReset));
    }

    void Reset()
    {
        for (auto const& sessionItr : sWorld.GetAllSessions())
        {
            Player* player = sessionItr.second ? sessionItr.second->GetPlayer() : nullptr;
            if (!player)
                continue;
            for (uint32 questId : g_dailies)
            {
                // Only turned-in dailies reset: a quest finished but not handed in must stay in the log, and repeatable dailies are rewarded with status NONE.
                if (!player->GetQuestRewardStatus(questId))
                    continue;
                player->RemoveQuest(questId);
                player->SetQuestStatus(questId, QUEST_STATUS_NONE);
                auto& map = player->GetQuestStatusMap();
                auto found = map.find(questId);
                if (found != map.end())
                    found->second.m_rewarded = false;
            }
        }

        if (!g_dailies.empty())
        {
            std::string ids;
            for (uint32 questId : g_dailies)
                ids += (ids.empty() ? "" : ",") + std::to_string(questId);
            CharacterDatabase.PExecute("DELETE FROM `character_queststatus` WHERE `rewarded` = 1 AND `quest` IN (%s)", ids.c_str());
        }
        WorldDatabase.DirectExecute("UPDATE `daily_quest_timer` SET `nextResetTime` = UNIX_TIMESTAMP(CURDATE() + INTERVAL 1 DAY)");
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `nextResetTime` FROM `daily_quest_timer` LIMIT 1"));
        g_nextReset = result ? result->Fetch()[0].GetUInt64() : uint64(time(nullptr)) + 3600;
        sLog.outString("Daily quests reset; next reset at %u.", uint32(g_nextReset));
    }

    class ModDailyQuestTimerWorld : public WorldScript
    {
    public:
        ModDailyQuestTimerWorld() : WorldScript("mod-daily-quest-timer_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE, WORLDHOOK_ON_UPDATE }) {}

        void OnLoadCustomDatabaseTable() override { Load(); }

        void OnUpdate(uint32 diff) override
        {
            g_check += diff;
            if (g_check < 60 * IN_MILLISECONDS)
                return;
            g_check = 0;
            if (g_nextReset && uint64(time(nullptr)) >= g_nextReset)
                Reset();
        }
    };
}

void Addmod_daily_quest_timerScripts()
{
    new ModDailyQuestTimerWorld();
}
