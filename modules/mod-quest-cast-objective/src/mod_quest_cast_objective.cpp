// SPDX-License-Identifier: GPL-2.0-or-later
#include "ScriptObjects.h"
#include "Log.h"
#include "Database/DatabaseEnv.h"
#include "ObjectMgr.h"
#include "SpellMgr.h"
#include "Player.h"
#include "Mcm/McmHooks.h"
#include <cstdio>
#include <memory>

#include <map>
#include <string>
#include <vector>

// Quest objectives met by casting a spell on another player (the Tortoise quest_cast_objective table):
// player_guid > 0 a given player, 0 any player that is not a GM, < 0 any GM; player_class 0 = any class.
// The objective takes a slot of the quest (ReqCreatureOrGOId) with a synthetic id; the hit is told by MCM_HOOK_SPELL_HIT_UNIT.
namespace
{
    struct CastObjective
    {
        uint32 questId;
        uint8 idx;
        int32 playerGuid;
        uint8 playerClass;
    };

    std::map<uint32, std::vector<CastObjective>> Objectives; // by spell id

    void LoadObjectives()
    {
        Objectives.clear();
        std::unique_ptr<QueryResult> tables(WorldDatabase.PQuery("SHOW TABLES LIKE 'quest_cast_objective'"));
        if (!tables)
            return;
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `entry`, `idx`, `spell_id`, `player_guid`, `player_class`, `objective_text` FROM `quest_cast_objective`"));
        if (!result)
            return;
        uint32 count = 0;
        do
        {
            Field* fields = result->Fetch();
            uint32 questId = fields[0].GetUInt32();
            uint8 idx = fields[1].GetUInt8();
            uint32 spellId = fields[2].GetUInt32();
            int32 playerGuid = fields[3].GetInt32();
            uint8 playerClass = fields[4].GetUInt8();

            if (idx >= QUEST_OBJECTIVES_COUNT)
            {
                sLog.outErrorDb("quest_cast_objective: invalid objective index for quest %u.", questId);
                continue;
            }
            SpellEntry const* spell = sSpellMgr.GetSpellEntry(spellId);
            if (!spell)
            {
                sLog.outErrorDb("quest_cast_objective: spell %u of quest %u does not exist.", spellId, questId);
                continue;
            }
            Quest* quest = const_cast<Quest*>(sObjectMgr.GetQuestTemplate(questId));
            if (!quest)
            {
                sLog.outErrorDb("quest_cast_objective: quest %u does not exist.", questId);
                continue;
            }

            std::string playerName = "Any Player";
            if (playerGuid > 0)
            {
                if (PlayerCacheData* data = sObjectMgr.GetPlayerDataByGUID(uint32(playerGuid)))
                    playerName = data->sName;
            }
            else if (playerGuid < 0)
                playerName = "a Gamemaster";

            char buffer[256] = {};
            char const* text = fields[5].GetString();
            if (text && *text)
            {
                // objective_text comes from the database: only %s (the player name) and %% are honoured, never other printf conversions.
                std::size_t used = 0;
                for (char const* c = text; *c && used < sizeof(buffer) - 1; ++c)
                {
                    if (*c == '%' && c[1] == 's')
                    {
                        for (char const* n = playerName.c_str(); *n && used < sizeof(buffer) - 1; ++n)
                            buffer[used++] = *n;
                        ++c;
                    }
                    else if (*c == '%' && c[1] == '%')
                    {
                        buffer[used++] = '%';
                        ++c;
                    }
                    else
                        buffer[used++] = *c;
                }
            }
            else
                snprintf(buffer, sizeof(buffer) - 1, "Cast %s on %s", spell->SpellName[0].c_str(), playerName.c_str());

            quest->SetModuleObjective(idx, playerGuid > 0 ? playerGuid : int32(questId + idx * 10), 1, buffer);
            Objectives[spellId].push_back({ questId, idx, playerGuid, playerClass });
            ++count;
        } while (result->NextRow());
        sLog.outString("Loaded %u quest cast objectives.", count);
    }

    class ModQuestCastObjectiveWorldScript : public WorldScript
    {
    public:
        ModQuestCastObjectiveWorldScript()
            : WorldScript("mod-quest-cast-objective_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE })
        {
        }

        void OnLoadCustomDatabaseTable() override { LoadObjectives(); }

        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            if (id != MCM_HOOK_SPELL_HIT_UNIT || !args || args->size < sizeof(McmHookSpellHitUnit))
                return false;
            auto const* hit = static_cast<McmHookSpellHitUnit const*>(args);
            SpellEntry const* spell = static_cast<SpellEntry const*>(hit->spell_info);
            Player* caster = static_cast<Unit*>(hit->caster)->ToPlayer();
            Player* target = static_cast<Unit*>(hit->target)->ToPlayer();
            if (!spell || !caster || !target)
                return false;
            auto found = Objectives.find(spell->Id);
            if (found == Objectives.end())
                return false;
            for (CastObjective const& o : found->second)
            {
                if (caster->GetQuestStatus(o.questId) != QUEST_STATUS_INCOMPLETE)
                    continue;
                if (o.playerClass && target->GetClass() != o.playerClass)
                    continue;
                uint32 credit = 0;
                if (o.playerGuid <= 0)
                {
                    if ((o.playerGuid < 0) == target->IsGameMaster())
                        credit = o.questId + o.idx * 10;
                }
                else if (uint32(o.playerGuid) == target->GetGUIDLow())
                    credit = uint32(o.playerGuid);
                if (credit)
                    caster->KilledMonsterCredit(credit);
            }
            return true;
        }
    };
}

void Addmod_quest_cast_objectiveScripts()
{
    new ModQuestCastObjectiveWorldScript();
}
