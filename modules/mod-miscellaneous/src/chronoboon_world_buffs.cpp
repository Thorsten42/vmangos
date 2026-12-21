// SPDX-License-Identifier: GPL-2.0-or-later
// Chronoboon Displacer (item 83000) and Supercharged Chronoboon Displacer (item 83001): the world buffs of a
// character are saved in `character_aura_suspended` (owned by this module) and taken off; the supercharged item
// applies them again. While a set is suspended the same buffs are stripped from the character every 3 minutes.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Database/CharacterDatabaseCache.h"
#include "Mcm/McmStore.h"
#include "chronoboon_world_buffs.h"
#include <memory>
#include <string>
#include <vector>

namespace mod_miscellaneous
{
    // World buffs the Chronoboon Displacer suspends (and the Supercharged one restores).
    static constexpr uint32 MAX_WORLD_BUFFS = 15;
    static constexpr uint32 WorldBuffs[MAX_WORLD_BUFFS]
    {
        22888, // Rallying Cry of the Dragonslayer
        24425, // Spirit of Zandalar
        22818, // Mol'dar's Moxie
        22817, // Fengus' Ferocity
        22820, // Slip'kik's Savvy
        15366, // Songflower Serenade
        23768, // Sayge's Dark Fortune of Damage (base points 0 = % damage)
        23736, // Sayge's Dark Fortune of Agility
        23767, // Sayge's Dark Fortune of Armor
        23766, // Sayge's Dark Fortune of Intelligence
        23769, // Sayge's Dark Fortune of Resistance
        23738, // Sayge's Dark Fortune of Spirit
        23737, // Sayge's Dark Fortune of Stamina
        23735, // Sayge's Dark Fortune of Strength
        16609, // Warchief's Blessing
    };

    static constexpr uint32 ITEM_CHRONOBOON_DISPLACER = 83000;
    static constexpr uint32 ITEM_SUPERCHARGED_CHRONOBOON_DISPLACER = 83001;
    static constexpr uint32 SPELL_CHRONOBOON_VISUAL = 14867;
    static constexpr uint32 SPELL_SAYGE_DARK_FORTUNE_OF_DAMAGE = 23768;
    static constexpr uint32 WORLD_BUFF_CHECK_INTERVAL = 3 * MINUTE * IN_MILLISECONDS;

    static bool IsWorldBuff(uint32 spellId)
    {
        for (uint32 buff : WorldBuffs)
            if (buff == spellId)
                return true;
        return false;
    }

    static char const* GetWorldBuffName(uint32 spellId)
    {
        SpellEntry const* spellInfo = sSpellMgr.GetSpellEntry(spellId);
        return spellInfo ? spellInfo->SpellName[0].c_str() : "";
    }

    // Saves the world buffs of the player in character_aura_suspended and removes them from him.
    bool SuspendWorldBuffs(Player* player)
    {
        if (player->HasItemCount(ITEM_SUPERCHARGED_CHRONOBOON_DISPLACER, 1, true))
        {
            ChatHandler(player).SendSysMessage("You already have suspended world effects.");
            return false;
        }

        if (player->IsInCombat())
        {
            player->GetSession()->SendNotification("You can't use that while in combat.");
            return false;
        }
        if (player->InArena())
        {
            player->GetSession()->SendNotification("You can't use that while in the Arena.");
            return false;
        }
        if (player->InBattleGround())
        {
            player->GetSession()->SendNotification("You can't use that while in a Battleground.");
            return false;
        }

        Unit::SpellAuraHolderMap const& auraHolders = player->GetSpellAuraHolderMap();
        if (auraHolders.empty())
            return false;

        std::string suspendMessage;
        bool suspendedCleared = false;
        AuraSaveStruct s;
        for (auto const& itr : auraHolders)
        {
            if (!player->SaveAura(itr.second, s) || !IsWorldBuff(s.spellId))
                continue;

            if (!suspendedCleared)
            {
                // at least one world buff: the earlier suspended set is dropped
                CharacterDatabase.DirectPExecute("DELETE FROM `character_aura_suspended` WHERE `guid` = '%u'", player->GetGUIDLow());
                ChatHandler(player).SendSysMessage("All previously suspended world effects have been cleared.");
                suspendedCleared = true;
            }

            // %.9g gives back the exact float the aura holds
            CharacterDatabase.PExecute("INSERT INTO `character_aura_suspended` (`guid`, `caster_guid`, `item_guid`, `spell`, `stacks`, `charges`, "
                "`base_points0`, `base_points1`, `base_points2`, `periodic_time0`, `periodic_time1`, `periodic_time2`, `max_duration`, `duration`, `effect_index_mask`) "
                "VALUES (%u, " UI64FMTD ", %u, %u, %u, %u, %.9g, %.9g, %.9g, %u, %u, %u, %d, %d, %u)",
                player->GetGUIDLow(), s.casterGuid.GetRawValue(), s.itemLowGuid, s.spellId, s.stacks, uint32(uint8(s.charges)),
                double(s.damage[0]), double(s.damage[1]), double(s.damage[2]),
                s.periodicTime[0], s.periodicTime[1], s.periodicTime[2], s.maxDuration, s.duration, uint32(s.effIndexMask));

            suspendMessage += std::string("Suspended ") + GetWorldBuffName(s.spellId);
            if (s.spellId == SPELL_SAYGE_DARK_FORTUNE_OF_DAMAGE)
                suspendMessage += " " + std::to_string(int32(s.damage[0])) + "%";
            suspendMessage += " (" + std::to_string(int32(s.duration / MINUTE / IN_MILLISECONDS)) + "m).\n";
        }

        if (suspendMessage.empty())
        {
            ChatHandler(player).SendSysMessage("No world effects found.");
            return false;
        }

        for (uint32 buff : WorldBuffs)
            player->RemoveAurasDueToSpell(buff);

        ChatHandler(player).SendSysMessage(suspendMessage.c_str());
        ChatHandler(player).SendSysMessage("While a world effect is suspended, you cannot benefit from it.");

        // the Chronoboon Displacer becomes the Supercharged one that restores them
        player->DestroyItemCount(ITEM_CHRONOBOON_DISPLACER, 1, true);
        player->SaveInventoryAndGoldToDB();
        player->AddItem(ITEM_SUPERCHARGED_CHRONOBOON_DISPLACER);

        player->CastSpell(player, SPELL_CHRONOBOON_VISUAL, true);
        return true;
    }

    // The world buffs saved in character_aura_suspended are applied again and deleted from the table.
    bool RestoreSuspendedWorldBuffs(Player* player)
    {
        if (player->IsInCombat())
        {
            player->GetSession()->SendNotification("You can't use that while in combat.");
            return false;
        }
        if (player->InArena())
        {
            player->GetSession()->SendNotification("You can't use that while in the Arena.");
            return false;
        }
        if (player->InBattleGround())
        {
            player->GetSession()->SendNotification("You can't use that while in a Battleground.");
            return false;
        }
        if (player->GetMap() && player->GetMap()->IsRaid())
        {
            player->GetSession()->SendNotification("You can't use that in raid dungeons.");
            return false;
        }

        std::unique_ptr<QueryResult> auras = CharacterDatabase.PQuery("SELECT `caster_guid`, `item_guid`, `spell`, `stacks`, `charges`, `base_points0`, `base_points1`, `base_points2`, "
                "`periodic_time0`, `periodic_time1`, `periodic_time2`, `max_duration`, `duration`, `effect_index_mask` FROM `character_aura_suspended` WHERE `guid` = '%u'", player->GetGUIDLow());

        if (!auras)
        {
            ChatHandler(player).SendSysMessage("No suspended world effects found.");
            player->DestroyItemCount(ITEM_SUPERCHARGED_CHRONOBOON_DISPLACER, 1, true);
            player->SaveInventoryAndGoldToDB();
            return true;
        }

        do
        {
            Field* fields = auras->Fetch();
            AuraSaveStruct s;
            s.casterGuid = ObjectGuid(fields[0].GetUInt64());
            s.itemLowGuid = fields[1].GetUInt32();
            s.spellId = fields[2].GetUInt32();
            s.stacks = fields[3].GetUInt32();
            s.charges = fields[4].GetUInt32();
            for (uint8 i = 0; i < MAX_EFFECT_INDEX; ++i)
            {
                s.damage[i] = fields[i + 5].GetFloat();
                s.periodicTime[i] = fields[i + 8].GetUInt32();
            }
            s.maxDuration = fields[11].GetInt32();
            s.duration = fields[12].GetInt32();
            s.effIndexMask = fields[13].GetUInt8();

            player->LoadAura(s, 0);

            CharacterDatabase.PExecute("DELETE FROM `character_aura_suspended` WHERE `guid` = %u AND `spell` = %u", player->GetGUIDLow(), s.spellId);

            std::string fortunePercent;
            if (s.spellId == SPELL_SAYGE_DARK_FORTUNE_OF_DAMAGE)
                fortunePercent = " " + std::to_string(int32(s.damage[0])) + "%";

            ChatHandler(player).PSendSysMessage("Restored %s%s (%sm).", GetWorldBuffName(s.spellId), fortunePercent.c_str(),
                std::to_string(int32(s.duration / MINUTE / IN_MILLISECONDS)).c_str());
        }
        while (auras->NextRow());

        player->DestroyItemCount(ITEM_SUPERCHARGED_CHRONOBOON_DISPLACER, 1, true);
        player->SaveInventoryAndGoldToDB();

        player->CastSpell(player, SPELL_CHRONOBOON_VISUAL, true);
        return true;
    }

    // A player with the Supercharged Chronoboon Displacer loses the world buffs he got while they are still suspended.
    static void RemoveWorldBuffsIfAlreadySuspended(Player* player)
    {
        if (!player->HasItemCount(ITEM_SUPERCHARGED_CHRONOBOON_DISPLACER, 1, true))
            return;

        std::vector<uint32> toRemove;
        for (uint32 buff : WorldBuffs)
        {
            if (!player->HasAura(buff))
                continue;
            std::unique_ptr<QueryResult> suspended = CharacterDatabase.PQuery("SELECT `spell` FROM `character_aura_suspended` WHERE `guid` = '%u' AND `spell` = '%u'", player->GetGUIDLow(), buff);
            if (suspended)
                toRemove.push_back(buff);
        }

        for (uint32 buff : toRemove)
        {
            player->RemoveAurasDueToSpell(buff);
            ChatHandler(player).PSendSysMessage("Cannot benefit from %s, world effect already suspended.", GetWorldBuffName(buff));
        }
    }

    struct WorldBuffCheckState
    {
        uint32 timer = 0;                       // ms until the next check; 0 = at the first update
    };

    class ChronoboonPlayer : public PlayerScript
    {
    public:
        ChronoboonPlayer() : PlayerScript("mod-miscellaneous_chronoboon", { PLAYERHOOK_ON_UPDATE }) {}

        void OnUpdate(Player* player, uint32 diff) override
        {
            // a player must not get a world buff that is still suspended
            if (!player->IsAlive() || !player->IsInWorld())
                return;

            WorldBuffCheckState& state = McmObjectData<WorldBuffCheckState>(player, "mod-miscellaneous.chronoboon");
            if (diff >= state.timer)
            {
                RemoveWorldBuffsIfAlreadySuspended(player);
                state.timer = WORLD_BUFF_CHECK_INTERVAL;
            }
            else
                state.timer -= diff;
        }
    };

    void AddSC_chronoboon_world_buffs()
    {
        // same columns as `character_aura`; data/sql/characters ships the same statement
        CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS `character_aura_suspended` ("
            "`guid` int(11) unsigned NOT NULL DEFAULT 0, `caster_guid` bigint(20) unsigned NOT NULL DEFAULT 0, `item_guid` int(11) unsigned NOT NULL DEFAULT 0, "
            "`spell` int(11) unsigned NOT NULL DEFAULT 0, `stacks` int(11) unsigned NOT NULL DEFAULT 1, `charges` int(11) unsigned NOT NULL DEFAULT 0, "
            "`base_points0` float NOT NULL DEFAULT 0, `base_points1` float NOT NULL DEFAULT 0, `base_points2` float NOT NULL DEFAULT 0, "
            "`periodic_time0` int(11) unsigned NOT NULL DEFAULT 0, `periodic_time1` int(11) unsigned NOT NULL DEFAULT 0, `periodic_time2` int(11) unsigned NOT NULL DEFAULT 0, "
            "`max_duration` int(11) NOT NULL DEFAULT 0, `duration` int(11) NOT NULL DEFAULT 0, `effect_index_mask` tinyint(3) unsigned NOT NULL DEFAULT 0, "
            "PRIMARY KEY (`guid`,`caster_guid`,`item_guid`,`spell`)) ENGINE=InnoDB DEFAULT CHARSET=utf8 ROW_FORMAT=DYNAMIC");
        new ChronoboonPlayer();
    }
}
