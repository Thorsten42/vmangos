/*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation; either version 2 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software
* Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

// Script commands 184-188 (docs/script-table-groups.md, group spare1).

#include "McmTwDefine.h"
#include "McmTwScriptInfo.h"
#include "McmTwCore.h"
#include "McmTwCompat.h"
#include "Map.h"
#include "ScriptMgr.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SpellMgr.h"
#include "GossipDef.h"
#include "McmSeams.h"
#include <vector>

// Script commands should return false by default.
// If they return true the rest of the script is aborted.

namespace
{
    bool SpareStepFailed(const TwScriptInfo& script)
    {
        // the step failed, whether or not it aborts the script (Map::ScriptsProcess reads this after the command)
        MCM_SEAM_STEP_FAILED();
        return (script.raw.data[4] & SF_GENERAL_ABORT_ON_FAILURE) != 0;
    }

    // The Player is the target if it is a Player, else the source.
    Player* PlayerOfStep(WorldObject* source, WorldObject* target)
    {
        if (Player* player = ToPlayer(target))
            return player;
        return ToPlayer(source);
    }
}

// SCRIPT_COMMAND_RESET_SKILL (184)
bool Map::ScriptCommand_ResetSkill(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Player* player = PlayerOfStep(source, target);
    if (!player)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_RESET_SKILL (script id %u) call for a nullptr or non-player source and target, skipping.", script.id);
        return SpareStepFailed(script);
    }

    uint32 const skillId = script.resetSkill.skillId;
    uint32 const flags = script.resetSkill.flags;

    // A second run inside the restore's delay finds the skill gone: it must not capture 0/0 and write it over the first restore.
    if (!player->HasSkill(skillId))
    {
        DEBUG_LOG("SCRIPT_COMMAND_RESET_SKILL (script id %u): %s does not have skill %u, nothing to reset.", script.id, player->GetName(), skillId);
        return SpareStepFailed(script);
    }

    // The recipes that items teach: the item has no required spell, its first spell teaches a spell, and the player knows that spell.
    std::vector<uint32> recipes;
    if (flags & SF_RESETSKILL_KEEP_ITEM_RECIPES)
    {
        for (auto const& itr : sObjectMgr.GetItemPrototypeMap())
        {
            ItemPrototype const* pItem = &itr.second;
            if (!pItem)
                continue;

            if (pItem->RequiredSkill != skillId)
                continue;

            if (pItem->RequiredSpell)
                continue;

            if (!pItem->Spells[0].SpellId)
                continue;

            if (SpellEntry const* pTeachSpell = sSpellMgr.GetSpellEntry(pItem->Spells[0].SpellId))
            {
                if (pTeachSpell->Effect[0] == SPELL_EFFECT_LEARN_SPELL &&
                    pTeachSpell->EffectTriggerSpell[0] != 0 &&
                    player->HasSpell(pTeachSpell->EffectTriggerSpell[0]))
                {
                    recipes.push_back(pTeachSpell->EffectTriggerSpell[0]);
                }
            }
        }
    }

    uint32 const currentSkill = player->GetSkillValuePure(skillId);
    uint32 const maxSkill = player->GetSkillMaxPure(skillId);
    player->SetSkill(skillId, 0, 0);

    DEBUG_LOG("SCRIPT_COMMAND_RESET_SKILL (script id %u): skill %u of %s reset (%u/%u), %u recipes kept", script.id, skillId, player->GetName(), currentSkill, maxSkill, uint32(recipes.size()));

    if (flags & SF_RESETSKILL_RESTORE)
    {
        std::vector<uint32> spells;
        for (int32 spellId : script.resetSkill.learnSpell)
            if (spellId > 0)
                spells.push_back(uint32(spellId));

        // The player's event list dies with the player, so the raw pointer cannot outlive it. The restore is also kept on the
        // player: a logout inside the delay runs it before the save, as the event list is dropped without running.
        McmTw::SetPendingSkillRestore(player, skillId, [player, skillId, currentSkill, maxSkill, spells, recipes]()
        {
            for (uint32 spellId : spells)
                player->LearnSpell(spellId, false);
            player->SetSkill(skillId, currentSkill, maxSkill);
            for (uint32 spellId : recipes)
                player->LearnSpell(spellId, false);
        });
        player->m_Events.AddLambdaEventAtOffset([player, skillId]()
        {
            McmTw::RunPendingSkillRestore(player, skillId);
        }, script.resetSkill.restoreDelayMs);
    }

    return false;
}

// SCRIPT_COMMAND_RESET_QUEST (185)
bool Map::ScriptCommand_ResetQuest(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Player* player = PlayerOfStep(source, target);
    if (!player)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_RESET_QUEST (script id %u) call for a nullptr or non-player source and target, skipping.", script.id);
        return SpareStepFailed(script);
    }

    uint32 const questId = script.resetQuest.questId;
    player->RemoveQuest(questId);
    player->SetQuestStatus(questId, QUEST_STATUS_NONE);
    player->GetQuestStatusMap()[questId].m_rewarded = false;

    return false;
}

// SCRIPT_COMMAND_SEND_GOSSIP_MENU (186)
bool Map::ScriptCommand_SendGossipMenu(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Player* player = PlayerOfStep(source, target);
    WorldObject* holder = (player && player == ToPlayer(target)) ? source : target;

    if (!player || !holder || (holder->GetTypeId() != TYPEID_UNIT && holder->GetTypeId() != TYPEID_GAMEOBJECT))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SEND_GOSSIP_MENU (script id %u) needs a Player and a Creature or GameObject, skipping.", script.id);
        return SpareStepFailed(script);
    }

    player->PrepareGossipMenu(holder, script.sendGossipMenu.menuId);
    player->SendPreparedGossip(holder);

    return false;
}

// SCRIPT_COMMAND_CLOSE_GOSSIP (187)
bool Map::ScriptCommand_CloseGossip(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Player* player = PlayerOfStep(source, target);
    if (!player)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_CLOSE_GOSSIP (script id %u) call for a nullptr or non-player source and target, skipping.", script.id);
        return SpareStepFailed(script);
    }

    player->PlayerTalkClass->CloseGossip();

    return false;
}

// SCRIPT_COMMAND_UNIT_LIST (188): the source creature's unit list datalong2 takes the target (datalong 0), loses it (1), or is emptied (2).
bool Map::ScriptCommand_UnitList(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);
    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_UNIT_LIST (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return SpareStepFailed(script);
    }

    if (script.unitList.action == UNIT_LIST_CLEAR)
    {
        McmTw::ScriptUnitListClear(pSource, script.unitList.listIndex);
        return false;
    }

    Unit* pTarget = ToUnit(target);
    if (!pTarget)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_UNIT_LIST (script id %u) call for a nullptr or non-unit target (TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
        return SpareStepFailed(script);
    }

    if (script.unitList.action == UNIT_LIST_ADD)
        McmTw::ScriptUnitListAdd(pSource, script.unitList.listIndex, pTarget->GetObjectGuid());
    else
        McmTw::ScriptUnitListRemove(pSource, script.unitList.listIndex, pTarget->GetObjectGuid());

    return false;
}

// SCRIPT_COMMAND_SET_ATTACK_TIMER (189): the source's next swing (main hand datalong2 0, off hand 1) comes datalong milliseconds from now,
// as a module's `m_creature->SetAttackTimer(BASE_ATTACK, ms)` (Sartura's Whirlwind, whose slowed swing leaves the timer far out when the aura goes off).
bool Map::ScriptCommand_SetAttackTimer(const TwScriptInfo& script, WorldObject* source, WorldObject* /*target*/)
{
    Unit* pSource = ToUnit(source);
    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_ATTACK_TIMER (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return SpareStepFailed(script);
    }

    pSource->SetAttackTimer(script.setAttackTimer.hand == 1 ? OFF_ATTACK : BASE_ATTACK, script.setAttackTimer.timeMs);

    return false;
}
