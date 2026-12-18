/*
* Copyright (C) 2017-2018 LightsHope <https://github.com/lightshope>
*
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

#include "Group.h"
#include <set>
#include "McmTwDefine.h"
#include "Map.h"
#include "ScriptMgr.h"
#include "Spells/Spell.h"
#include "Spells/SpellMgr.h"
#include "Unit.h"
#include "GridSearchers.h"
#include "InstanceData.h"
#include "CreatureEventAI.h"
#include "CreatureAIImpl.h"
#include "NullCreatureAI.h"
#include "GameEventMgr.h"
#include "DynamicObject.h"   // SCRIPT_COMMAND_DYNOBJECT
#include "Corpse.h"          // SCRIPT_COMMAND_RESURRECT_PLAYER reads the corpse's map
#include "Chat.h"            // TALK chat type 9 sends a system message through ChatHandler
#include <algorithm>         // std::find
#include "CreatureGroups.h" 
#include "LootMgr.h"           // RollReferenceLootItem
#include "Spell.h"            // CAST_SPELL mode 3 builds its Spell itself
#include "McmSeams.h"
#include "MoveMapSharedDefines.h"   // NAV_GROUND (TEMP_SUMMON 0x100)
#include "World.h"            // GuidObjectScaling.h calls sWorld
#include "McmScriptCommon.h"
#include "Mcm/McmLab.h"



// SCRIPT_COMMAND_FIELD_SET(2)
bool Map::ScriptCommand_FieldSet(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    if (!source)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_FIELD_SET (script id %u) call for a nullptr object, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    if (script.setField.fieldId <= OBJECT_FIELD_ENTRY || script.setField.fieldId >= source->GetValuesCount())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_FIELD_SET (script id %u) call for wrong field %u (max count: %u) in object (TypeId: %u).",
            script.id, script.setField.fieldId, source->GetValuesCount(), source->GetTypeId());
        return ShouldAbortScript(script);
    }

    // datalong3 1 writes the target's guid, which fills fieldId and fieldId + 1
    if (script.setField.asGuid)
    {
        if (script.setField.fieldId + 1 >= source->GetValuesCount())
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_FIELD_SET (script id %u) guid write for field %u, whose second half is past the object's values (count: %u, TypeId: %u).",
                script.id, script.setField.fieldId, source->GetValuesCount(), source->GetTypeId());
            return ShouldAbortScript(script);
        }
        if (!target)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_FIELD_SET (script id %u) guid write for field %u without a target, skipping.", script.id, script.setField.fieldId);
            return ShouldAbortScript(script);
        }

        source->SetGuidValue(script.setField.fieldId, target->GetObjectGuid());
        return false;
    }

    source->SetUInt32Value(script.setField.fieldId, script.setField.fieldValue);

    return false;
}



// SCRIPT_COMMAND_MODIFY_FLAGS (4)
bool Map::ScriptCommand_ModifyFlags(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    if (!source)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MODIFY_FLAGS (script id %u) call for a nullptr object, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    if (script.modFlags.fieldId <= OBJECT_FIELD_ENTRY || script.modFlags.fieldId >= source->GetValuesCount())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MODIFY_FLAGS (script id %u) call for wrong field %u (max count: %u) in object (TypeId: %u).",
            script.id, script.modFlags.fieldId, source->GetValuesCount(), source->GetTypeId());
        return ShouldAbortScript(script);
    }

    // Add Flags
    if (script.modFlags.mode == SO_MODIFYFLAGS_SET)
        source->SetFlag(script.modFlags.fieldId, script.modFlags.fieldValue);
    // Remove Flags
    else if (script.modFlags.mode == SO_MODIFYFLAGS_REMOVE)
        source->RemoveFlag(script.modFlags.fieldId, script.modFlags.fieldValue);
    // Toggle Flags
    else
    {
        if (source->HasFlag(script.modFlags.fieldId, script.modFlags.fieldValue))
            source->RemoveFlag(script.modFlags.fieldId, script.modFlags.fieldValue);
        else
            source->SetFlag(script.modFlags.fieldId, script.modFlags.fieldValue);
    }

    return false;
}

// SCRIPT_COMMAND_INTERRUPT_CASTS (5)
bool Map::ScriptCommand_InterruptCasts(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_INTERRUPT_CAST (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->InterruptNonMeleeSpells(script.interruptCasts.withDelayed, script.interruptCasts.spellId);

    return false;
}

// SCRIPT_COMMAND_TELEPORT_TO (6)
bool Map::ScriptCommand_TeleportTo(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TELEPORT_TO (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->FindMap())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TELEPORT_TO (script id %u) call for source unit not in map (%s).", script.id, source->GetGuidStr().c_str());
        return ShouldAbortScript(script);
    }

    // swap (datalong4 0x2): the source goes to the resolved point (the target's own spot with OFFSET_TARGET and zeros) and the target to the source's old spot,
    // each keeping its own orientation; datalong2 (the options) goes to both. Both moves are tried, and the step fails if either fails.
    if (script.teleportTo.flags & TELEPORT_TO_SWAP)
    {
        Unit* pTarget = ToUnit(target);

        if (!pTarget || pTarget == pSource || pTarget->FindMap() != pSource->FindMap())
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TELEPORT_TO (script id %u) swap needs a target Unit other than the source on the same map (target TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
            return ShouldAbortScript(script);
        }

        float x, y, z, o;
        if (!McmResolveScriptPosition(script.teleportTo.positionType, script, source, target, x, y, z, o))
            return ShouldAbortScript(script);

        float const oldX = pSource->GetPositionX();
        float const oldY = pSource->GetPositionY();
        float const oldZ = pSource->GetPositionZ();

        auto teleportUnit = [&script](Unit* unit, float tx, float ty, float tz) -> bool
        {
            if (unit->GetTypeId() == TYPEID_PLAYER)
                return static_cast<Player*>(unit)->TeleportTo(unit->GetMapId(), tx, ty, tz, unit->GetOrientation(), script.teleportTo.teleportOptions);
            return unit->NearTeleportTo(tx, ty, tz, unit->GetOrientation(), script.teleportTo.teleportOptions);
        };

        bool const movedSource = teleportUnit(pSource, x, y, z);
        bool const movedTarget = teleportUnit(pTarget, oldX, oldY, oldZ);
        return (movedSource && movedTarget) ? false : ShouldAbortScript(script);
    }

    bool result;

    if (script.teleportTo.positionType != SCRIPT_POSITION_ABSOLUTE)
    {
        // a point from the source or the target, in the source's map.
        float x, y, z, o;
        if (!McmResolveScriptPosition(script.teleportTo.positionType, script, source, target, x, y, z, o))
            return ShouldAbortScript(script);
        // the unit keeps its own orientation, not the point's
        if (script.teleportTo.flags & TELEPORT_TO_KEEP_ORIENTATION)
            o = pSource->GetOrientation();
        if (pSource->GetTypeId() == TYPEID_PLAYER)
            result = (static_cast<Player*>(pSource))->TeleportTo(pSource->GetMapId(), x, y, z, o, script.teleportTo.teleportOptions);
        else
            result = pSource->NearTeleportTo(x, y, z, o, script.teleportTo.teleportOptions);
    }
    else if (pSource->GetTypeId() == TYPEID_PLAYER)
        result = (static_cast<Player*>(pSource))->TeleportTo(script.teleportTo.mapId, script.x, script.y, script.z, (script.teleportTo.flags & TELEPORT_TO_KEEP_ORIENTATION) ? pSource->GetOrientation() : script.o, script.teleportTo.teleportOptions);
    else if (script.teleportTo.flags & TELEPORT_TO_KEEP_ORIENTATION)
        result = pSource->NearTeleportTo(script.x, script.y, script.z, pSource->GetOrientation(), script.teleportTo.teleportOptions);
    else
        result = pSource->NearTeleportTo(script, script.teleportTo.teleportOptions);

    if (!result)
        return ShouldAbortScript(script);

    return false;
}

// SCRIPT_COMMAND_QUEST_EXPLORED (7)
bool Map::ScriptCommand_QuestExplored(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Player* pPlayer;

    if (!((pPlayer = ToPlayer(target)) || (pPlayer = ToPlayer(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_QUEST_EXPLORED (script id %u) call for a nullptr player, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    WorldObject* pWorldObject = source && !source->IsPlayer() ? source : (target && !target->IsPlayer() ? target : nullptr);
    Group* pGroup = pPlayer->GetGroup();

    // GroupEventHappens: credit every member at reward distance of the event object who is not a ghost, fail nobody.
    if (script.questExplored.group == 2)
    {
        pPlayer->GroupEventHappens(script.questExplored.questId, pWorldObject ? pWorldObject : pPlayer);
        return false;
    }

    if (script.questExplored.group && pGroup)
    {
        for (GroupReference* itr = pGroup->GetFirstMember(); itr != nullptr; itr = itr->next())
        {
            Player* pGroupMember = itr->getSource();
            if (pGroupMember && (script.questExplored.distance == 0 || !pWorldObject || pWorldObject->IsWithinDistInMap(pGroupMember, float(script.questExplored.distance))))
                pGroupMember->AreaExploredOrEventHappens(script.questExplored.questId);
            else
                pGroupMember->FailQuest(script.questExplored.questId);
        }
    }
    else if ((script.questExplored.distance == 0 || !pWorldObject || pWorldObject->IsWithinDistInMap(pPlayer, float(script.questExplored.distance))))
        pPlayer->AreaExploredOrEventHappens(script.questExplored.questId);
    else
        pPlayer->FailQuest(script.questExplored.questId);

    return false;
}

// SCRIPT_COMMAND_KILL_CREDIT (8)
bool Map::ScriptCommand_KillCredit(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Player* pSource;

    // accept player in any one from target/source arg
    if ((pSource = ToPlayer(target)) || (pSource = ToPlayer(source)))
    {
        // datalong3: the credit carries the guid of the step's source or target (a structure, say) instead of none
        ObjectGuid creditGuid;
        if (script.killCredit.guidSource != KILL_CREDIT_GUID_NONE)
        {
            WorldObject* const guidObject = script.killCredit.guidSource == KILL_CREDIT_GUID_SOURCE ? source : target;
            if (!guidObject)
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_KILL_CREDIT (script id %u) call with datalong3 = %u for a nullptr %s, skipping.", script.id, script.killCredit.guidSource,
                              script.killCredit.guidSource == KILL_CREDIT_GUID_SOURCE ? "source" : "target");
                return ShouldAbortScript(script);
            }
            creditGuid = guidObject->GetObjectGuid();
        }

        if (script.killCredit.isGroupCredit && !creditGuid.IsEmpty())
        {
            // RewardPlayerAndGroupAtEvent drops the guid unless its reward source is a unit, and here it is the player: the same loop with the guid kept.
            // KilledMonsterCredit holds the raid group denial.
            if (Group* pGroup = pSource->GetGroup())
            {
                for (GroupReference* itr = pGroup->GetFirstMember(); itr != nullptr; itr = itr->next())
                {
                    Player* pGroupGuy = itr->getSource();
                    if (!pGroupGuy || !pGroupGuy->IsAtGroupRewardDistance(pSource))
                        continue;
                    if (pGroupGuy->IsAlive() || !pGroupGuy->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST))
                        pGroupGuy->KilledMonsterCredit(script.killCredit.creatureEntry, creditGuid);
                }
            }
            else
                pSource->KilledMonsterCredit(script.killCredit.creatureEntry, creditGuid);
        }
        else if (script.killCredit.isGroupCredit)
            pSource->RewardPlayerAndGroupAtEvent(script.killCredit.creatureEntry, pSource);
        else
            pSource->KilledMonsterCredit(script.killCredit.creatureEntry, creditGuid);
    }
    else
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_KILL_CREDIT (script id %u) call for a nullptr object, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    return false;
}

// SCRIPT_COMMAND_RESPAWN_GAMEOBJECT (9)
bool Map::ScriptCommand_RespawnGameObject(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    GameObject *pGo = nullptr;
    uint32 guidlow = script.respawnGo.goGuid;

    if (guidlow)
    {
        GameObjectData const* goData = sObjectMgr.GetGOData(guidlow);
        if (!goData)
            return ShouldAbortScript(script); // checked at load

        pGo = GetGameObject(ObjectGuid(HIGHGUID_GAMEOBJECT, goData->id, guidlow));
    }
    else if (target && target->GetTypeId() == TYPEID_GAMEOBJECT)
        pGo = static_cast<GameObject*>(target);
    else if (source && source->GetTypeId() == TYPEID_GAMEOBJECT)
        pGo = static_cast<GameObject*>(source);

    if (!pGo)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_RESPAWN_GAMEOBJECT (script id %u) failed for gameobject (guid: %u).", script.id, guidlow);
        return ShouldAbortScript(script);
    }

    int32 time_to_despawn = script.respawnGo.despawnDelay < 5 ? 5 : script.respawnGo.despawnDelay;

    if (pGo->GetGoType() == GAMEOBJECT_TYPE_FISHINGNODE || pGo->GetGoType() == GAMEOBJECT_TYPE_DOOR)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_RESPAWN_GAMEOBJECT (script id %u) can not be used with gameobject of type %u (guid: %u).", script.id, uint32(pGo->GetGoType()), script.respawnGo.goGuid);
        return ShouldAbortScript(script);
    }

    if (pGo->isSpawned())
    {
        // datalong3 & 1: a spawned object that is not spawned by default gets its despawn time set again, as a module's
        // SetRespawnTime(n) + Refresh() does; any other spawned object stops the step as before
        if ((script.respawnGo.flags & 0x1) && !pGo->isSpawnedByDefault())
        {
            pGo->SetRespawnTime(time_to_despawn);
            pGo->Refresh();
            return false;
        }
        return ShouldAbortScript(script);          //gameobject already spawned
    }

    pGo->SetLootState(GO_READY);
    pGo->SetRespawnTime(time_to_despawn);        //despawn object in ? seconds

    Add(pGo);

    return false;
}





// SCRIPT_COMMAND_OPEN_DOOR (11)
bool Map::ScriptCommand_OpenDoor(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    GameObject *pDoor = nullptr;
    uint32 guidlow = script.openDoor.goGuid;

    if (guidlow)
    {
        GameObjectData const* goData = sObjectMgr.GetGOData(guidlow);
        if (!goData)                                // checked at load
            return ShouldAbortScript(script);

        pDoor = GetGameObject(ObjectGuid(HIGHGUID_GAMEOBJECT, goData->id, guidlow));
    }
    else if (target && target->GetTypeId() == TYPEID_GAMEOBJECT)
        pDoor = static_cast<GameObject*>(target);
    else if (source && source->GetTypeId() == TYPEID_GAMEOBJECT)
        pDoor = static_cast<GameObject*>(source);

    if (!pDoor)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_OPEN_DOOR (script id %u) failed for gameobject (guid: %u).", script.id, guidlow);
        return ShouldAbortScript(script);
    }

    if (pDoor->GetGoType() != GAMEOBJECT_TYPE_DOOR && !((script.openDoor.flags & DOOR_SCRIPT_BUTTON_TOO) && pDoor->GetGoType() == GAMEOBJECT_TYPE_BUTTON))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_OPEN_DOOR (script id %u) failed for non-door(GoType: %u).", script.id, pDoor->GetGoType());
        return ShouldAbortScript(script);
    }

    if (!(script.openDoor.flags & DOOR_SCRIPT_TOGGLE) && pDoor->GetGoState() != GO_STATE_READY)
        return ShouldAbortScript(script);         //door already  open

    int32 time_to_close = script.openDoor.resetDelay < 3 ? 3 : script.openDoor.resetDelay; // Ustaag <Nostalrius> : duree minimale de reset fixee a 3 sec au lieu de 15

    pDoor->UseDoorOrButton(time_to_close);

    if (target && target != pDoor && target->IsType(TYPEMASK_GAMEOBJECT) && (static_cast<GameObject*>(target))->GetGoType() == GAMEOBJECT_TYPE_BUTTON)
        (static_cast<GameObject*>(target))->UseDoorOrButton(time_to_close);

    return false;
}

// SCRIPT_COMMAND_CLOSE_DOOR (12)
bool Map::ScriptCommand_CloseDoor(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    GameObject *pDoor = nullptr;
    uint32 guidlow = script.closeDoor.goGuid;

    if (guidlow)
    {
        GameObjectData const* goData = sObjectMgr.GetGOData(guidlow);
        if (!goData)                                // checked at load
            return ShouldAbortScript(script);

        pDoor = GetGameObject(ObjectGuid(HIGHGUID_GAMEOBJECT, goData->id, guidlow));
    }
    else if (target && target->GetTypeId() == TYPEID_GAMEOBJECT)
        pDoor = static_cast<GameObject*>(target);
    else if (source && source->GetTypeId() == TYPEID_GAMEOBJECT)
        pDoor = static_cast<GameObject*>(source);

    if (!pDoor)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_CLOSE_DOOR (script id %u) failed for gameobject (guid: %u).", script.id, guidlow);
        return ShouldAbortScript(script);
    }
    if (pDoor->GetGoType() != GAMEOBJECT_TYPE_DOOR && !((script.closeDoor.flags & DOOR_SCRIPT_BUTTON_TOO) && pDoor->GetGoType() == GAMEOBJECT_TYPE_BUTTON))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_CLOSE_DOOR (script id %u) failed for non-door(GoType: %u).", script.id, pDoor->GetGoType());
        return ShouldAbortScript(script);
    }

    if (pDoor->GetGoState() == GO_STATE_READY)
        return ShouldAbortScript(script);         //door already closed

    int32 time_to_open = script.closeDoor.resetDelay < 3 ? 3 : script.closeDoor.resetDelay; // Ustaag <Nostalrius> : duree minimale de reset fixee a 3 sec au lieu de 15

    pDoor->UseDoorOrButton(time_to_open);

    if (target && target != pDoor && target->IsType(TYPEMASK_GAMEOBJECT) && (static_cast<GameObject*>(target))->GetGoType() == GAMEOBJECT_TYPE_BUTTON)
        (static_cast<GameObject*>(target))->UseDoorOrButton(time_to_open);

    return false;
}

// SCRIPT_COMMAND_ACTIVATE_OBJECT (13)
bool Map::ScriptCommand_ActivateGameObject(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pUser = nullptr;
    GameObject *pGo = nullptr;

    if (!((pUser = ToUnit(source)) || (pUser = ToUnit(target))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ACTIVATE_OBJECT (script id %u) call for a nullptr user, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    if (!((pGo = ToGameObject(target)) || (pGo = ToGameObject(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ACTIVATE_OBJECT (script id %u) call for a nullptr gameobject, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    pGo->Use(pUser);
    return false;
}

// SCRIPT_COMMAND_REMOVE_AURA (14)
bool Map::ScriptCommand_RemoveAura(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_REMOVE_AURA (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // datalong2 1 = every aura of the type in datalong (the loader keeps it within 1 to TOTAL_AURAS - 1)
    if (script.removeAura.byAuraType)
        pSource->RemoveSpellsCausingAura(AuraType(script.removeAura.spellId));
    else if (script.removeAura.spellId)
        pSource->RemoveAurasDueToSpell(script.removeAura.spellId);
    else
        pSource->RemoveAllAuras();

    return false;
}

// CAST_SPELL (15): the casts of the step through the core's own CastSpell, as TW's script command makes them. Any caster the step's source
// can be (a unit or a gameobject); a source that is neither casts nothing.
namespace McmTw
{
    static SpellCastResult CastFromSource(WorldObject* source, Unit* target, uint32 spellId, bool triggered, ObjectGuid originalCaster = ObjectGuid())
    {
        SpellCaster* caster = source ? source->ToSpellCaster() : nullptr;
        if (!caster || !target)
            return SPELL_FAILED_BAD_TARGETS;
        return caster->CastSpell(target, spellId, triggered, nullptr, nullptr, originalCaster);
    }
    // CastCustomSpell: the spell with up to three basepoints replaced (a null pointer leaves that one as the spell has it).
    static void CastCustomFromSource(WorldObject* source, Unit* target, uint32 spellId, int32 const* bp0, int32 const* bp1, int32 const* bp2,
                                     bool triggered, Item* castItem = nullptr, Aura* triggeredByAura = nullptr, bool /*triggerAsOriginal*/ = false,
                                     ObjectGuid originalCaster = ObjectGuid())
    {
        SpellCaster* caster = source ? source->ToSpellCaster() : nullptr;
        if (!caster || !target)
            return;
        caster->CastCustomSpell(target, spellId,
            bp0 ? optional<int32>(*bp0) : optional<int32>(), bp1 ? optional<int32>(*bp1) : optional<int32>(), bp2 ? optional<int32>(*bp2) : optional<int32>(),
            triggered, castItem, triggeredByAura, originalCaster);
    }
    // a SpellEntry built for the cast (the core's Spell frees it, SPELL_INTERNAL_CUSTOM)
    static void CastCustomFromSource(WorldObject* source, Unit* target, SpellEntry* custom, bool triggered)
    {
        SpellCaster* caster = source ? source->ToSpellCaster() : nullptr;
        if (!caster || !target)
        {
            delete custom;
            return;
        }
        caster->CastCustomSpell(target, static_cast<SpellEntry const*>(custom), optional<int32>(), optional<int32>(), optional<int32>(), triggered);
    }
    static SpellCastResult CastFromSourceAt(WorldObject* source, float x, float y, float z, uint32 spellId, bool triggered)
    {
        SpellCaster* caster = source ? source->ToSpellCaster() : nullptr;
        return caster ? caster->CastSpell(x, y, z, spellId, triggered) : SPELL_FAILED_BAD_TARGETS;
    }
}

// SCRIPT_COMMAND_CAST_SPELL (15)
bool Map::ScriptCommand_CastSpell(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pUnitSource = ToUnit(source);
    Unit* pUnitTarget = ToUnit(target);
    
    if (!source)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_CAST_SPELL (script id %u) call for a nullptr source, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    // at itself, for the provided target -- as a module's aura script casts from the aura's target with
    // the aura's caster as the original caster (CastSpell(target, id, true, nullptr, nullptr, casterGuid)). A target
    // that is gone leaves no original caster.
    if (script.castSpell.flags & CF_SELF_FOR_TARGET)
    {
        if (!pUnitSource)
            return ShouldAbortScript(script);
        if ((script.castSpell.flags & CF_INTERRUPT_PREVIOUS) && pUnitSource->IsNonMeleeSpellCasted(false))
            pUnitSource->InterruptNonMeleeSpells(false);
        if (McmTw::CastFromSource(pUnitSource, pUnitSource, script.castSpell.spellId, (script.castSpell.flags & CF_TRIGGERED) != 0,
                target ? target->GetObjectGuid() : ObjectGuid()) != SPELL_CAST_OK)
            return ShouldAbortScript(script);
        return false;
    }

    // datalong3 6: at a point, with no unit target, as a gameobject's `CastSpell(GetPositionX(), GetPositionY(), GetPositionZ(), id, true)` casts at its own spot.
    // The point is the position type datalong4's (the loader checked it). A cast that does not start fails the step.
    if (script.castSpell.customMode == CAST_SPELL_CUSTOM_AT_POSITION)
    {
        float x, y, z, o;
        if (!McmResolveScriptPosition(script.castSpell.customPercent, script, source, target, x, y, z, o))
            return ShouldAbortScript(script);
        if ((script.castSpell.flags & CF_INTERRUPT_PREVIOUS) && pUnitSource && pUnitSource->IsNonMeleeSpellCasted(false))
            pUnitSource->InterruptNonMeleeSpells(false);
        if (McmTw::CastFromSourceAt(source, x, y, z, script.castSpell.spellId, (script.castSpell.flags & CF_TRIGGERED) != 0) != SPELL_CAST_OK)
            return ShouldAbortScript(script);
        return false;
    }

    if (!pUnitTarget)
        return ShouldAbortScript(script);

    // the spell-go packet and nothing else -- no cast, no effect, no cooldown (the loader allows no other cast flag with it)
    if (script.castSpell.flags & CF_SPELL_GO_ONLY)
    {
        if (!pUnitSource)
            return ShouldAbortScript(script);
        pUnitSource->SendSpellGo(pUnitTarget, script.castSpell.spellId);
        return false;
    }

    // a copy of the spell with no mana cost, as a module casts one it builds (Razjal's Hellfire 11684): a caster with no mana keeps the channel its per-second drain would end.
    // The copy is new per cast: CastCustomSpell marks the Spell custom, and Spell::Delete deletes its SpellEntry.
    // Its result is not returned, so the step does not abort on a failed cast.
    if (script.castSpell.flags & CF_NO_POWER_COST)
    {
        SpellEntry* pCopy = new SpellEntry(*sSpellMgr.GetSpellEntry(script.castSpell.spellId));
        pCopy->Internal |= SPELL_INTERNAL_CUSTOM;
        pCopy->manaCost = 0;
        pCopy->manaCostPerlevel = 0;
        pCopy->ManaCostPercentage = 0;
        pCopy->manaPerSecond = 0;
        pCopy->manaPerSecondPerLevel = 0;

        if ((script.castSpell.flags & CF_INTERRUPT_PREVIOUS) && pUnitSource && pUnitSource->IsNonMeleeSpellCasted(false))
            pUnitSource->InterruptNonMeleeSpells(false);
        McmTw::CastCustomFromSource(source, pUnitTarget, pCopy, (script.castSpell.flags & CF_TRIGGERED) != 0);
        return false;
    }

    // with CF_AI_CAST_PATH the interrupt is left to the AI's DoCastSpellIfCan, which makes it after its own checks pass:
    // a cast the checks refuse then cuts nothing, as a module's cast does
    if ((script.castSpell.flags & CF_INTERRUPT_PREVIOUS) && !(script.castSpell.flags & CF_AI_CAST_PATH) && pUnitSource && pUnitSource->IsNonMeleeSpellCasted(false))
        pUnitSource->InterruptNonMeleeSpells(false);

    // basepoint 0 from the health of the target, through the basepoint overload.
    // Not the SpellEntry one: that marks the Spell custom and Spell::Delete frees the entry.
    if (script.castSpell.customMode == 1)
    {
        int32 const bp0 = int32(uint64(pUnitTarget->GetHealth()) * script.castSpell.customPercent / 100);
        McmTw::CastCustomFromSource(source, pUnitTarget, script.castSpell.spellId, &bp0, nullptr, nullptr, (script.castSpell.flags & CF_TRIGGERED) != 0);
        return false;
    }

    // basepoint 0 = dataint, signed (e.g. Stoneskin 10405 at -310), the same overload; the loader keeps it within -1000000..1000000, not 0
    if (script.castSpell.customMode == CAST_SPELL_CUSTOM_SIGNED_BP0)
    {
        int32 const bp0 = script.castSpell.customBp1;
        McmTw::CastCustomFromSource(source, pUnitTarget, script.castSpell.spellId, &bp0, nullptr, nullptr, (script.castSpell.flags & CF_TRIGGERED) != 0);
        return false;
    }

    // basepoint 0 fixed at datalong4 (the Inferno ticks go to 2500), the same overload; the loader keeps it within 1-1000000
    // a dataint other than 0 is basepoint 1 as well (Maexxna's web spray 29484: 2000 and 25000)
    if (script.castSpell.customMode == 2)
    {
        int32 const bp0 = int32(script.castSpell.customPercent);
        int32 const bp1 = script.castSpell.customBp1;
        McmTw::CastCustomFromSource(source, pUnitTarget, script.castSpell.spellId, &bp0, bp1 ? &bp1 : nullptr, nullptr, (script.castSpell.flags & CF_TRIGGERED) != 0);
        return false;
    }

    // basepoint 0 = the target's stacks of the spell dataint * datalong4 (the Mark of Korth'azz / Zeliek, per stack).
    // The target without that aura has 0 stacks and nothing is cast (a row guards the aura with CONDITION_AURA_STACKS when it must know).
    if (script.castSpell.customMode == 4)
    {
        SpellAuraHolder const* pStackHolder = pUnitTarget->GetSpellAuraHolder(uint32(script.castSpell.customBp1));
        if (!pStackHolder)
            return false;
        int32 const bp0 = int32(std::min<uint64>(uint64(pStackHolder->GetStackAmount()) * script.castSpell.customPercent, uint64(0x7FFFFFFF)));
        // the counted aura's effect 0 is the triggering aura, and the source is the original caster
        McmTw::CastCustomFromSource(source, pUnitTarget, script.castSpell.spellId, &bp0, nullptr, nullptr, (script.castSpell.flags & CF_TRIGGERED) != 0, nullptr,
            pStackHolder->GetAuraByEffectIndex(EFFECT_INDEX_0), true, source->GetObjectGuid());
        return false;
    }

    // the Spell is built as WorldObject::CastCustomSpell builds it, with Spell::m_scriptDamageRatio = datalong4 / dataint (dataint 0 = 100) set before it is prepared.
    // Spell::HandleEffects applies it to the value of effect 0 when no spell script is bound.
    if (script.castSpell.customMode == 3)
    {
        SpellEntry const* pRatioInfo = sSpellMgr.GetSpellEntry(script.castSpell.spellId);
        if (!pRatioInfo)
            return ShouldAbortScript(script);

        bool const ratioTriggered = (script.castSpell.flags & CF_TRIGGERED) != 0;
        Spell* pRatioSpell;
        if (pUnitSource)
            pRatioSpell = new Spell(pUnitSource, pRatioInfo, ratioTriggered);
        else if (GameObject* pGoSource = ToGameObject(source))
            pRatioSpell = new Spell(pGoSource, pRatioInfo, ratioTriggered);
        else
            return ShouldAbortScript(script);

        pRatioSpell->m_scriptDamageRatio = float(script.castSpell.customPercent) / float(script.castSpell.customBp1 ? script.castSpell.customBp1 : 100);

        SpellCastTargets ratioTargets;
        ratioTargets.setUnitTarget(pUnitTarget);
        pRatioSpell->prepare(std::move(ratioTargets));
        return false;
    }

    Creature* pCreatureSource = source->ToCreature();

    // CF_AI_CAST_PATH: the cast goes through the AI's DoCastSpellIfCan, as a module's script casts, and only its checks fail the step;
    // a cast that passes them counts as done even if the spell then fails to start. A source with no AI takes the usual path.
    if ((script.castSpell.flags & CF_AI_CAST_PATH) && !(pCreatureSource && pCreatureSource->AI()))
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_CAST_SPELL (script id %u) has CF_AI_CAST_PATH for a source that is not a creature with an AI (TypeId: %u), casting as usual.", script.id, source->GetTypeId());

    if (pCreatureSource && pCreatureSource->AI() && (script.castSpell.flags & CF_AI_CAST_PATH))
    {
        if (pCreatureSource->AI()->DoCastSpellIfCan(pUnitTarget, script.castSpell.spellId, script.castSpell.flags & ~uint32(CF_AI_CAST_PATH | CF_RESET_SWING)) != CAST_OK)
            return ShouldAbortScript(script);
        if (script.castSpell.flags & CF_RESET_SWING)
            pCreatureSource->ResetAttackTimer(BASE_ATTACK);
        return false;
    }

    SpellCastResult result;

    if (pCreatureSource)
        result = pCreatureSource->TryToCast(pUnitTarget, script.castSpell.spellId, script.castSpell.flags & ~uint32(CF_AI_CAST_PATH | CF_RESET_SWING), 0u);
    else
        result = McmTw::CastFromSource(source, pUnitTarget, script.castSpell.spellId, (script.castSpell.flags & CF_TRIGGERED) != 0);

    if (result != SPELL_CAST_OK)
        return ShouldAbortScript(script);

    // CF_RESET_SWING: the cast went through, so the swing timer starts over
    if ((script.castSpell.flags & CF_RESET_SWING) && pUnitSource)
        pUnitSource->ResetAttackTimer(BASE_ATTACK);

    return false;
}



// SCRIPT_COMMAND_TAKE_MONEY (93)
bool Map::ScriptCommand_TakeMoney(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Player* player;

    if (!((player = ToPlayer(target)) || (player = ToPlayer(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TAKE_MONEY (script id %u) call for a nullptr or non-player object (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return true;
    }

    if (player->GetMoney() < script.takeMoney.amount)
    {
        Creature* creature = ToCreature(source);
        if (!creature)
            creature = ToCreature(target);

        player->SendBuyError(BUY_ERR_NOT_ENOUGHT_MONEY, creature, 0, 0);
        return true;
    }

    player->ModifyMoney(-int32(script.takeMoney.amount));
    return false;
}

// SCRIPT_COMMAND_MODIFY_REPUTATION (97): a reputation change to a faction, for the player the command runs
// on or for every player in the map. The amount is given as it stands, without the reputation rates.
bool Map::ScriptCommand_ModifyReputation(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    FactionEntry const* factionEntry = sObjectMgr.GetFactionEntry(script.modifyReputation.factionId);
    if (!factionEntry)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MODIFY_REPUTATION (script id %u) has no faction %u, skipping.", script.id, script.modifyReputation.factionId);
        return ShouldAbortScript(script);
    }

    bool const noSpillover = script.modifyReputation.noSpillover != 0;

    if (script.modifyReputation.scope == MODIFY_REPUTATION_MAP_PLAYERS)
    {
        for (auto const& ref : GetPlayers())
            if (Player* pPlayer = ref.getSource())
                pPlayer->GetReputationMgr().ModifyReputation(factionEntry, script.modifyReputation.amount, noSpillover);
        return false;
    }

    Player* pPlayer;

    if (!((pPlayer = ToPlayer(target)) || (pPlayer = ToPlayer(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MODIFY_REPUTATION (script id %u) call for a nullptr or non-player object (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pPlayer->GetReputationMgr().ModifyReputation(factionEntry, script.modifyReputation.amount, noSpillover);
    return false;
}

// SCRIPT_COMMAND_THREAT_STORE (98): the target's threat on the source put aside and given back,
// as Maleki's Ice Tomb, Nerub'enkan's Encasing Webs and Balnazzar's Mind Control and Sleep did with a
// guid and a float in the AI. The store is the source's threat manager's, keyed (target, slot).
bool Map::ScriptCommand_ThreatStore(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    bool const restore = script.threatStore.mode == THREAT_STORE_RESTORE || script.threatStore.mode == THREAT_STORE_RESTORE_REPLACE;

    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        // An aura row's restore after the boss is gone (its caster not found): its list, and the store, went with it.
        if (restore && !source)
            return false;
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_THREAT_STORE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    Unit* pTarget = ToUnit(target);

    if (!pTarget)
    {
        if (restore && !target)
            return false;
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_THREAT_STORE (script id %u) call for a nullptr or non-unit target (TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    ThreatManager& threatManager = pSource->GetThreatManager();

    // THREAT_STORE_SLOT_ONLY keys the store by the slot alone (an empty guid beside it), so a value saved for one unit is given back to another
    bool const slotOnly = (script.threatStore.flags & THREAT_STORE_SLOT_ONLY) != 0;
    ObjectGuid const storeKey = slotOnly ? ObjectGuid() : pTarget->GetObjectGuid();

    if (!restore)
    {
        // Not on the source's list (a pet, a friendly unit, a reference already deleted): nothing to put aside.
        // Nothing is remembered and any entry under the key goes, so the restore cannot put the unit on the
        // list with 0 threat (addThreatDirectly makes a reference for a unit that has none).
        if (!McmTw::isOnThreatList(threatManager, pTarget))
        {
            McmTw::forgetStoredThreat(threatManager, storeKey, script.threatStore.slot);
            return false;
        }
        McmTw::setStoredThreat(threatManager, storeKey, script.threatStore.slot, threatManager.getThreat(pTarget));
        if (script.threatStore.mode == THREAT_STORE_SAVE_DROP)
            threatManager.modifyThreatPercent(pTarget, -100);
        return false;
    }

    // Nothing remembered (the list was wiped by an evade or a death meanwhile): nothing to give back.
    float threat;
    if (!McmTw::takeStoredThreat(threatManager, storeKey, script.threatStore.slot, threat))
    {
        // with the slot alone as the key an empty slot means the SAVE found nothing (its target was not on the list): the step fails
        if (slotOnly)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_THREAT_STORE (script id %u) restore of the empty slot %u with THREAT_STORE_SLOT_ONLY for creature %u, skipping.", script.id, script.threatStore.slot, pSource->GetEntry());
            return ShouldAbortScript(script);
        }
        return false;
    }

    if (script.threatStore.mode == THREAT_STORE_RESTORE_REPLACE)
        threatManager.modifyThreatPercent(pTarget, -100);
    // A dead target or one in another map is refused by addThreatDirectly: the threat is lost, as in the AI.
    threatManager.addThreatDirectly(pTarget, threat);
    return false;
}

namespace McmTw
{
// The TW unit state bits in this core's numbering. Same value: 0x1-0x200 and 0x100000-0x200000 (pending root / stun).
// Shifted up by one bit: 0x400-0x40000 (roaming .. ignore pathfinding), 0x800000 (running), 0x1000000 (allow incomplete path),
// 0x4000000-0x10000000 (no search / no broadcast / AI uses move in LOS).
// 0x2000000 (allow melee attacks without LoS) lands on UNIT_STATE_ALLOW_LOS_ATTACK (0x40000000).
// 0x20000000 (cant rotate) lands on UNIT_STATE_CANT_ROTATE (0x80000000).
// No counterpart here: 0x80000 (pending visibility update), 0x400000 (fly allowed): dropped.
uint32 TwUnitState(uint32 mask)
{
    uint32 out = mask & 0x3FFu;
    out |= (mask & 0x7FC00u) << 1;               // 0x400..0x40000
    out |= mask & 0x300000u;
    out |= (mask & 0x1800000u) << 1;             // running, allow incomplete path
    if (mask & 0x2000000u)
        out |= UNIT_STATE_ALLOW_LOS_ATTACK;
    out |= (mask & 0x1C000000u) << 1;            // no search, no broadcast, AI uses move in LOS
    if (mask & 0x20000000u)
        out |= UNIT_STATE_CANT_ROTATE;
    return out;
}
}

// SCRIPT_COMMAND_UNIT_STATE (95): a creature's unit state bits set or cleared by a
// row -- remembered, so the walk home and a death or respawn clear them (Creature::ClearScriptUnitStates).
bool Map::ScriptCommand_UnitState(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_UNIT_STATE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (script.unitState.add)
        pSource->AddScriptUnitState(McmTw::TwUnitState(script.unitState.mask));
    else
        pSource->ClearScriptUnitState(McmTw::TwUnitState(script.unitState.mask));

    return false;
}

// SCRIPT_COMMAND_SET_WEATHER (96): the weather of the zone the source stands in, on the
// source's map -- an instance's own (e.g. Gilneas City, set for each player entering).
bool Map::ScriptCommand_SetWeather(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    if (!source)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_WEATHER (script id %u) call for a nullptr source, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    SetWeather(source->GetZoneId(), WeatherType(script.setWeather.type), script.setWeather.grade / 100.0f,
               script.setWeather.permanent != 0);
    return false;
}

// SET_HEALTH_FROM_TARGET_DATA's share of max, from the percent in hundredths in the step target's object data datalong (SET_OBJECT_DATA measure mode 2 / 3).
// False (the step fails) with no target or a stored value of 0 or less -- nothing was measured.
static bool SetHealthShareFromTargetData(TwScriptInfo const& script, WorldObject* target, uint64 max, uint64& share)
{
    if (!target)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_HEALTH (script id %u) mode 9 call for a nullptr target, skipping.", script.id);
        return false;
    }
    int32 const stored = McmTw::GetScriptData(target, script.setHealth.amount);
    if (stored <= 0)
        return false;
    share = max * uint64(stored) / 10000;
    return true;
}

// SCRIPT_COMMAND_SET_HEALTH (94)
// The source is any unit (a player too); the maximum (SET_HEALTH_MAX) is a creature's only.
// Health set, raised or lowered -- never to 0 (DEAL_DAMAGE kills), never past the maximum -- or the
// maximum set through the health base modifier, so it holds when an aura recalculates it (a raw
// FIELD_SET of UNIT_FIELD_MAXHEALTH does not). Silent: no threat, no heal, no damage hook.
// With datalong4 = mana the same modes work on any unit's mana, which may reach 0.
bool Map::ScriptCommand_SetHealth(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    if (script.setHealth.power == SET_HEALTH_POWER_MANA)
    {
        Unit* pUnit = ToUnit(source);

        if (!pUnit)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_HEALTH (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
            return ShouldAbortScript(script);
        }

        if (!pUnit->IsAlive())
            return ShouldAbortScript(script);

        uint64 const max = pUnit->GetMaxPower(POWER_MANA);
        if (!max)
            return false;

        uint32 const amount = script.setHealth.amount;
        uint64 const now = pUnit->GetPower(POWER_MANA);
        uint64 const share = max * amount / 100;
        uint64 mana = now;

        switch (script.setHealth.mode)
        {
            case SET_HEALTH_VALUE:          mana = amount; break;
            case SET_HEALTH_PERCENT:        mana = share; break;
            case SET_HEALTH_RAISE:          mana = now + amount; break;
            case SET_HEALTH_RAISE_PERCENT:  mana = now + share; break;
            case SET_HEALTH_LOWER:          mana = now > amount ? now - amount : 0; break;
            case SET_HEALTH_LOWER_PERCENT:  mana = now > share ? now - share : 0; break;
            case SET_HEALTH_OF_CURRENT:     mana = now * amount / 100; break;
            case SET_HEALTH_FROM_TARGET_DATA:
                if (!SetHealthShareFromTargetData(script, target, max, mana))
                    return ShouldAbortScript(script);
                break;
            default:
                return ShouldAbortScript(script);
        }

        pUnit->SetPower(POWER_MANA, uint32(std::min<uint64>(mana, max)));
        return false;
    }

    // Any unit, a player too ("health down to 5 %" on the players); only the maximum is a creature's.
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_HEALTH (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (script.setHealth.mode == SET_HEALTH_MAX && !pSource->IsCreature())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_HEALTH (script id %u) sets the maximum of a non-creature source (TypeId: %u), skipping.", script.id, source->GetTypeId());
        return ShouldAbortScript(script);
    }

    if (!pSource->IsAlive())
        return ShouldAbortScript(script);

    uint32 const amount = script.setHealth.amount;
    uint64 const max = pSource->GetMaxHealth();
    uint64 const now = pSource->GetHealth();
    uint64 const share = max * amount / 100;
    uint64 health = now;

    switch (script.setHealth.mode)
    {
        case SET_HEALTH_VALUE:          health = amount; break;
        case SET_HEALTH_PERCENT:        health = share; break;
        case SET_HEALTH_RAISE:          health = now + amount; break;
        case SET_HEALTH_RAISE_PERCENT:  health = now + share; break;
        case SET_HEALTH_LOWER:          health = now > amount ? now - amount : 1; break;
        case SET_HEALTH_LOWER_PERCENT:  health = now > share ? now - share : 1; break;
        case SET_HEALTH_OF_CURRENT:     health = now * amount / 100; break;
        case SET_HEALTH_RAISE_PERCENT_FLOAT:
            // Unit::SetHealthPercent(GetHealthPercent() + amount): the percent is a float, so the new health is the float sum truncated
            // (a plain raise by amount % adds a whole share and loses the fraction the current percent carries)
            health = uint32(pSource->GetMaxHealth() * (pSource->GetHealthPercent() + float(amount)) / 100.0f);
            break;
        case SET_HEALTH_COPY_TARGET_PERCENT:
        {
            // Unit::SetHealthPercent's own sum (max * percent / 100 in float, truncated);
            // the floor of 1 and the cap below are the command's own (a target at 0 % gives 1).
            Unit* pTarget = ToUnit(target);
            if (!pTarget)
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_HEALTH (script id %u) mode 8 call for a nullptr or non-unit target (TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
                return ShouldAbortScript(script);
            }
            health = uint32(pSource->GetMaxHealth() * pTarget->GetHealthPercent() / 100.0f);
            break;
        }
        case SET_HEALTH_FROM_TARGET_DATA:
            if (!SetHealthShareFromTargetData(script, target, max, health))
                return ShouldAbortScript(script);
            break;
        case SET_HEALTH_MAX:
        {
            float const percent = max ? float(now) / float(max) : 1.0f;
            pSource->SetUInt32Value(UNIT_FIELD_BASE_HEALTH, amount); // Unit::SetCreateHealth, protected
            pSource->SetModifierValue(UNIT_MOD_HEALTH, BASE_VALUE, float(amount));
            pSource->UpdateMaxHealth();
            uint64 const newMax = pSource->GetMaxHealth();
            health = script.setHealth.keepPercent ? uint64(float(newMax) * percent) : newMax;
            break;
        }
        default:
            return ShouldAbortScript(script);
    }

    uint64 const cap = pSource->GetMaxHealth();
    // dataint 1 lifts the floor of 1 for SET_HEALTH_VALUE 0 (the loader keeps it to that mode), a Creature's only: SetHealth(0) as a feign
    uint64 const minHealth = (script.setHealth.allowZero && pSource->IsCreature()) ? 0 : 1;
    if (script.setHealth.allowZero && !pSource->IsCreature())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_HEALTH (script id %u) sets health 0 (dataint 1) on a non-creature source (TypeId: %u), skipping.", script.id, source->GetTypeId());
        return ShouldAbortScript(script);
    }
    health = std::max<uint64>(minHealth, std::min<uint64>(health, cap));
    pSource->SetHealth(uint32(health));
    return false;
}


// SCRIPT_COMMAND_SET_EQUIPMENT (19)
bool Map::ScriptCommand_SetEquipment(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_EQUIPMENT (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (script.setEquipment.flags & SET_EQUIPMENT_RESET)
    {
        pSource->LoadEquipment(pSource->GetCreatureInfo()->equipment_id, true);
        return false;
    }

    // the copy flags: the item of the target player's equipment slot goes to the creature's virtual item slot; a slot the player has nothing in is left as it is
    if (script.setEquipment.flags & SET_EQUIPMENT_COPY_ALL)
    {
        Player* pPlayer = ToPlayer(target);
        if (!pPlayer)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_EQUIPMENT (script id %u) with a copy flag (datalong %u) call for a nullptr or non-player target (TypeId: %u), skipping.", script.id, script.setEquipment.flags, target ? target->GetTypeId() : 0);
            return ShouldAbortScript(script);
        }

        struct { uint32 flag; uint8 equipSlot; uint8 virtualSlot; } const copies[] =
        {
            { SET_EQUIPMENT_COPY_MAIN,   EQUIPMENT_SLOT_MAINHAND, VIRTUAL_ITEM_SLOT_0 },
            { SET_EQUIPMENT_COPY_OFF,    EQUIPMENT_SLOT_OFFHAND,  VIRTUAL_ITEM_SLOT_1 },
            { SET_EQUIPMENT_COPY_RANGED, EQUIPMENT_SLOT_RANGED,   VIRTUAL_ITEM_SLOT_2 },
        };
        for (auto const& copy : copies)
        {
            if (!(script.setEquipment.flags & copy.flag))
                continue;
            if (Item* item = pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, copy.equipSlot))
                pSource->SetVirtualItem(WeaponAttackType(copy.virtualSlot), item->GetEntry());
        }
        return false;
    }

    // main hand
    if (script.setEquipment.slot[0] >= 0)
        pSource->SetVirtualItem(WeaponAttackType(0), script.setEquipment.slot[0]);

    // off hand
    if (script.setEquipment.slot[1] >= 0)
        pSource->SetVirtualItem(WeaponAttackType(1), script.setEquipment.slot[1]);

    // ranged
    if (script.setEquipment.slot[2] >= 0)
        pSource->SetVirtualItem(WeaponAttackType(2), script.setEquipment.slot[2]);

    return false;
}


// SCRIPT_COMMAND_SET_ACTIVEOBJECT (21)
bool Map::ScriptCommand_SetActiveObject(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    // a creature source, a creature target, then a gameobject source, a gameobject target
    WorldObject* pSource;

    if (!((pSource = ToCreature(source)) || (pSource = ToCreature(target)) || (pSource = ToGameObject(source)) || (pSource = ToGameObject(target))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_ACTIVEOBJECT (script id %u) call for a nullptr or non-creature, non-gameobject source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->SetActiveObjectState(script.activeObject.activate);

    return false;
}

// SCRIPT_COMMAND_SET_FACTION (22)
bool Map::ScriptCommand_SetFaction(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource;

    if (!((pSource = ToCreature(source)) || (pSource = ToCreature(target))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_FACTION (script id %u) call for a nullptr or non-creature source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (script.faction.factionId)
        pSource->SetFactionTemporary(script.faction.factionId, script.faction.flags);
    else
        pSource->ClearTemporaryFaction();

    return false;
}

// SCRIPT_COMMAND_MORPH_TO_ENTRY_OR_MODEL (23)
bool Map::ScriptCommand_Morph(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource;

    if (!((pSource = ToUnit(source)) || (pSource = ToUnit(target))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MORPH_TO_ENTRY_OR_MODEL (script id %u) call for a nullptr or non-unit source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->IsAlive())
        return ShouldAbortScript(script);

    if (script.morph.copyPlayer)
    {
        // wear the look of the target player: its bytes 0 (race, class, gender), then the native and the current display of that race and gender
        // as a player has them, then the display the player wears now (a shapeshifted player is copied as shapeshifted)
        Unit* pPlayer = ToUnit(target);
        if (!pPlayer || !pPlayer->IsPlayer() || pSource->IsPlayer())
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MORPH_TO_ENTRY_OR_MODEL (script id %u) with datalong3 = 1 needs a player as the target and a non-player source (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, pSource->GetTypeId(), target ? target->GetTypeId() : 0);
            return ShouldAbortScript(script);
        }

        pSource->SetUInt32Value(UNIT_FIELD_BYTES_0, pPlayer->GetUInt32Value(UNIT_FIELD_BYTES_0));
        pSource->InitPlayerDisplayIds();
        pSource->SetDisplayId(pPlayer->GetDisplayId());
        return false;
    }

    if (!script.morph.creatureOrModelEntry)
        pSource->DeMorph();
    else if (script.morph.isDisplayId)
        pSource->SetDisplayId(script.morph.creatureOrModelEntry);
    else
    {
        CreatureInfo const* ci = sObjectMgr.GetCreatureTemplate(script.morph.creatureOrModelEntry);
        uint32 display_id = Creature::ChooseDisplayId(ci);

        pSource->SetDisplayId(display_id);
    }

    return false;
}

// SCRIPT_COMMAND_MOUNT_TO_ENTRY_OR_MODEL (24)
bool Map::ScriptCommand_Mount(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MOUNT_TO_ENTRY_OR_MODEL (script id %u) call for a nullptr or non-unit source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    uint32 displayId = script.mount.isDisplayId || !script.mount.creatureOrModelEntry ? script.mount.creatureOrModelEntry : Creature::ChooseDisplayId(sObjectMgr.GetCreatureTemplate(script.mount.creatureOrModelEntry));

    if (pSource->IsAlive())
    {
        bool ok;
        if (displayId)
            ok = pSource->Mount(displayId) == MOUNTRESULT_OK;
        else
            ok = pSource->Unmount() == DISMOUNTRESULT_OK;

        if (!ok && ShouldAbortScript(script))
            return true;
    }

    if (script.mount.permanent)
    {
        Creature* pCreature = ToCreature(source);
        if (!pCreature)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MOUNT_TO_ENTRY_OR_MODEL (script id %u) call for a nullptr or non-creature source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
            return ShouldAbortScript(script);
        }
        pCreature->SetDefaultMount(displayId);
    }

    return false;
}

// SCRIPT_COMMAND_SET_RUN (25)
bool Map::ScriptCommand_SetRun(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource;

    if (!((pSource = ToCreature(source)) || (pSource = ToCreature(target))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_RUN (script id %u) call for a nullptr or non-creature source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->SetWalk(!script.run.run);

    return false;
}

// SCRIPT_COMMAND_ATTACK_START (26)
bool Map::ScriptCommand_AttackStart(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pAttacker = ToCreature(source);
    Unit* pTarget = ToUnit(target);

    if (!pAttacker || !pTarget)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ATTACK_START (script id %u) call for a nullptr source or target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pAttacker->IsAlive())
        return ShouldAbortScript(script);

    // ATTACK_START_FORCE leaves out the validity test (an evading or otherwise refused target still draws the creature in); the map test stays
    bool const forced = (script.attackStart.flags & ATTACK_START_FORCE) != 0;
    if ((!forced && !pAttacker->IsValidAttackTarget(pTarget)) || !pAttacker->IsInMap(pTarget))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ATTACK_START (script id %u) for an invalid attack target, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    if (script.attackStart.maxRange)
    {
        if (pAttacker->GetDistance(pTarget) > script.attackStart.maxRange)
            return ShouldAbortScript(script);
    }

    if (pAttacker->AI())
    {
        if (forced)
            pAttacker->EnterCombatWithTarget(pTarget);
        else
            pAttacker->AI()->AttackStart(pTarget);
    }
    else
        return ShouldAbortScript(script);

    // only when the attack really started (a held or passive creature has no such victim). The recipient is cleared first: SetLootRecipient
    // writes the group id only for a grouped player, so a tap by a grouped player would otherwise outlive the new solo one
    if ((script.attackStart.flags & ATTACK_START_LOOT_RECIPIENT) && pTarget->IsPlayer() && pAttacker->IsAlive() && pAttacker->GetVictim() == pTarget)
    {
        pAttacker->SetLootRecipient(nullptr);
        pAttacker->SetLootRecipient(pTarget);
    }

    return false;
}

// SCRIPT_COMMAND_UPDATE_ENTRY (27)
bool Map::ScriptCommand_UpdateEntry(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_UPDATE_ENTRY (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (pSource->GetEntry() != script.updateEntry.creatureEntry)
        pSource->UpdateEntry(script.updateEntry.creatureEntry);

    return false;
}

// SCRIPT_COMMAND_STAND_STATE (28)
bool Map::ScriptCommand_SetStandState(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_STAND_STATE (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->IsAlive())
        return ShouldAbortScript(script);

    // 9 (MAX_UNIT_STAND_STATE) is no stand state the client knows: a creature may carry it (Gargoyle Stoneform), a player is not sent it
    if (script.standState.standState >= MAX_UNIT_STAND_STATE && pSource->IsPlayer())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_STAND_STATE (script id %u) call for stand state %u on a player, skipping", script.id, script.standState.standState);
        return ShouldAbortScript(script);
    }

    pSource->SetStandState(script.standState.standState);

    return false;
}

// SCRIPT_COMMAND_MODIFY_THREAT (29)
bool Map::ScriptCommand_ModifyThreat(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MODIFY_THREAT (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (script.modThreat.target == SO_MODIFYTHREAT_ALL_ATTACKERS)
    {
        // modifyThreatPercent(unit, x) with x < -100 deletes the unit's reference from this very list: take the guids first
        ThreatList const& threatList = pSource->GetThreatManager().getThreatList();
        std::vector<ObjectGuid> attackers;
        attackers.reserve(threatList.size());
        for (HostileReference const* ref : threatList)
            attackers.push_back(ref->getUnitGuid());

        for (ObjectGuid const& guid : attackers)
            if (Unit* Temp = pSource->GetMap()->GetUnit(guid))
                pSource->GetThreatManager().modifyThreatPercent(Temp, script.x);
    }
    else if (script.modThreat.flags & MTF_ADD_TO_PARTY)
    {
        // a flat threat (x) on the player and, in a group, on each living member on this map
        Unit* pTarget = ToUnit(GetTargetByType(pSource, target, this, script.modThreat.target));
        if (Player* pPlayer = ToPlayer(pTarget))
        {
            if (Group* pGroup = pPlayer->GetGroup())
            {
                for (GroupReference* itr = pGroup->GetFirstMember(); itr != nullptr; itr = itr->next())
                {
                    Player* pMember = itr->getSource();
                    if (pMember && pMember->IsAlive() && pMember->GetMap() == pSource->GetMap())
                        pSource->AddThreat(pMember, script.x);
                }
            }
            else
                pSource->AddThreat(pPlayer, script.x);
        }
        else if (pTarget)
            pSource->AddThreat(pTarget, script.x);
    }
    else
    {
        if (Unit* pTarget = ToUnit(GetTargetByType(pSource, target, this, script.modThreat.target)))
            pSource->GetThreatManager().modifyThreatPercent(pTarget, script.x);
    }

    return false;
}

// SCRIPT_COMMAND_SEND_TAXI_PATH (30)
bool Map::ScriptCommand_SendTaxiPath(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Player* pPlayer;

    if (!((pPlayer = ToPlayer(target)) || (pPlayer = ToPlayer(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SEND_TAXI_PATH (script id %u) call for a non-player source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pPlayer->IsAlive())
        return ShouldAbortScript(script);

    if (!pPlayer->ActivateTaxiPathTo(script.sendTaxiPath.taxiPathId, 0, true))
        return ShouldAbortScript(script);

    return false;
}

// SCRIPT_COMMAND_TERMINATE_SCRIPT (31)
bool Map::ScriptCommand_TerminateScript(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    // cancel the queued steps of another generic script that belong to this step's source; the own script goes on
    if (script.terminateScript.cancelScriptId)
    {
        bool const allSources = (script.terminateScript.cancelFlags & SF_TERMINATESCRIPT_ALL_SOURCES) != 0;
        if (!source && !allSources)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TERMINATE_SCRIPT (script id %u) cancels script %d for a nullptr source, skipping.", script.id, script.terminateScript.cancelScriptId);
            return ShouldAbortScript(script);
        }
        CancelGenericScript(uint32(script.terminateScript.cancelScriptId), source ? source->GetObjectGuid() : ObjectGuid(), allSources);
        return false;
    }

    if (script.terminateScript.creatureEntry)
    {
        WorldObject* pSearcher;
        if (!((pSearcher = source) || (pSearcher = target)))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TERMINATE_SCRIPT (script id %u) call for a nullptr object, skipping.", script.id);
            return ShouldAbortScript(script);
        }

        Creature* pCreatureBuddy = nullptr;
        MaNGOS::NearestCreatureEntryWithLiveStateInObjectRangeCheck u_check(*pSearcher, script.terminateScript.creatureEntry, true, script.terminateScript.searchRadius);
        MaNGOS::CreatureLastSearcher<MaNGOS::NearestCreatureEntryWithLiveStateInObjectRangeCheck> searcher(pCreatureBuddy, u_check);
        Cell::VisitGridObjects(pSearcher, searcher, script.terminateScript.searchRadius);

        if ((script.terminateScript.flags == SO_TERMINATESCRIPT_IF_NOT_FOUND) && !pCreatureBuddy)
            return true; // when npc was not found alive
        else if ((script.terminateScript.flags == SO_TERMINATESCRIPT_IF_FOUND) && pCreatureBuddy)
            return true; // when npc was found alive
    }
    else
        return true; // Terminate further steps of this script

    return false;
}

// SCRIPT_COMMAND_ENTER_EVADE_MODE (33)
bool Map::ScriptCommand_Evade(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource;

    if (!((pSource = ToCreature(source)) || (pSource = ToCreature(target))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ENTER_EVADE_MODE (script id %u) call for a nullptr or non-creature source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (pSource->AI() && pSource->IsAlive())
    {
        MCM_SEAM_EVADE(pSource, "cmd33");
        pSource->AI()->EnterEvadeMode();
    }
    else
        return ShouldAbortScript(script);

    return false;
}


// SCRIPT_COMMAND_TURN_TO (35)
bool Map::ScriptCommand_TurnTo(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TURN_TO (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->IsAlive())
        return ShouldAbortScript(script);

    // datalong2 & 1: a moving unit stops first (Unit::StopMoving), as a module does before it faces and salutes;
    // the movement generator is not touched, so it resumes by itself
    if (script.turnTo.flags & 0x1)
        pSource->StopMoving();

    switch (script.turnTo.facingLogic)
    {
        case SO_TURNTO_FACE_TARGET:
        {
            if (WorldObject* pTarget = target)
                pSource->SetFacingToObject(pTarget);
            else
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TURN_TO (script id %u) call with datalong=0 for a non-worldobject target (TypeId: %u), skipping", script.id, target ? target->GetTypeId() : 0);
                return ShouldAbortScript(script);
            }
            break;
        }
        case SO_TURNTO_PROVIDED_ORIENTATION:
        {
            pSource->SetFacingTo(script.o);
            break;
        }
        case SO_TURNTO_SET_ORIENTATION:
        {
            pSource->SetOrientation(script.o);
            break;
        }
    }

    return false;
}

// SCRIPT_COMMAND_MEETINGSTONE (36)
bool Map::ScriptCommand_MeetingStone(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Player* pPlayer;

    if (!((pPlayer = ToPlayer(target)) || (pPlayer = ToPlayer(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MEETINGSTONE (script id %u) call for a nullptr or non-player source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!McmTw::Unsup_IsPlayerInQueue(sLFGMgr, pPlayer->GetObjectGuid()))
        sLFGMgr.AddToQueue(pPlayer, script.meetingstone.areaId);

    return false;
}


// SCRIPT_COMMAND_SET_INST_DATA64 (38)
bool Map::ScriptCommand_SetData64(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    InstanceData* pInst = GetInstanceData();
    
    if (!pInst)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_INST_DATA64 (script id %u) call for map without an instance script, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    switch (script.setData64.type)
    {
        case SO_INSTDATA64_RAW:
        {
            pInst->SetData64(script.setData64.field, script.setData64.data);
            break;
        }
        case SO_INSTDATA64_SOURCE_GUID:
        {
            if (source)
                pInst->SetData64(script.setData64.field, source->GetGUID());
            else
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_INST_DATA64 (script id %u) call for a nullptr source, skipping.", script.id);
                return ShouldAbortScript(script);
            }
            break;
        }
    }

    return false;
}



// SCRIPT_COMMAND_REMOVE_ITEM (40)
bool Map::ScriptCommand_RemoveItem(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Player* pPlayer;

    if (!((pPlayer = ToPlayer(target)) || (pPlayer = ToPlayer(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_REMOVE_ITEM (script id %u) call for a nullptr or non-player source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pPlayer->DestroyItemCount(script.removeItem.itemId, script.removeItem.amount, true);

    if (script.removeItem.flags & REMOVE_ITEM_SAVE)
        pPlayer->SaveInventoryAndGoldToDB();

    return false;
}

// SCRIPT_COMMAND_REMOVE_OBJECT (41)
bool Map::ScriptCommand_RemoveGameObject(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    GameObject *pGo = nullptr;

    if (!((pGo = ToGameObject(target)) || (pGo = ToGameObject(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_REMOVE_OBJECT (script id %u) call for a nullptr gameobject, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    pGo->SetLootState(GO_JUST_DEACTIVATED);
    pGo->AddObjectToRemoveList();
    return false;
}

// SCRIPT_COMMAND_SET_MELEE_ATTACK (42)
bool Map::ScriptCommand_SetMeleeAttack(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_MELEE_ATTACK (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (pSource->AI())
        pSource->AI()->SetMeleeAttack(script.enableMelee.enabled);
    else
        return ShouldAbortScript(script);

    return false;
}

// SCRIPT_COMMAND_SET_COMBAT_MOVEMENT (43)
bool Map::ScriptCommand_SetCombatMovement(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_COMBAT_MOVEMENT (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (pSource->AI())
        pSource->AI()->SetCombatMovement(script.combatMovement.enabled);
    else
        return ShouldAbortScript(script);

    return false;
}


// SCRIPT_COMMAND_SET_PHASE_RANDOM (45)
bool Map::ScriptCommand_SetPhaseRandom(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_PHASE_RANDOM (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    auto* pAI = dynamic_cast<CreatureEventAI*>(pSource->AI());

    if (!pAI)
        return ShouldAbortScript(script);

    uint32 phase1 = script.setPhaseRandom.phase[0];
    uint32 phase2 = script.setPhaseRandom.phase[1];
    uint32 phase3 = script.setPhaseRandom.phase[2];
    uint32 phase4 = script.setPhaseRandom.phase[3];

    if (phase4)
        McmTw::SetPhase(pAI, RAND(phase1, phase2, phase3, phase4), "cmd45");
    else if (phase3)
        McmTw::SetPhase(pAI, RAND(phase1, phase2, phase3), "cmd45");
    else
        McmTw::SetPhase(pAI, RAND(phase1, phase2), "cmd45");

    return false;
}

// SCRIPT_COMMAND_SET_PHASE_RANGE (46)
bool Map::ScriptCommand_SetPhaseRange(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_PHASE_RANGE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    auto* pAI = dynamic_cast<CreatureEventAI*>(pSource->AI());

    if (!pAI)
        return ShouldAbortScript(script);

    McmTw::SetPhase(pAI, urand(script.setPhaseRange.phaseMin, script.setPhaseRange.phaseMax), "cmd46");

    return false;
}

// SCRIPT_COMMAND_FLEE (47)
bool Map::ScriptCommand_Flee(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_FLEE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->IsAlive())
        return ShouldAbortScript(script);

    bool result;

    if (script.flee.seekAssistance)
        result = pSource->DoFleeToGetAssistance();
    else
        result = pSource->DoFlee();

    if (!result)
        return ShouldAbortScript(script);

    return false;
}

// SCRIPT_COMMAND_DEAL_DAMAGE (48)
bool Map::ScriptCommand_DealDamage(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_DEAL_DAMAGE (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // The target (target = Unit), not the source. A row meaning itself says so by SF_GENERAL_TARGET_SELF.
    Unit* pTarget = ToUnit(target);

    if (!pTarget)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_DEAL_DAMAGE (script id %u) call for a nullptr or non-unit target (TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pTarget->IsAlive())
        return ShouldAbortScript(script);

    // Kill: the target dies at once, with no damage line and no combat (Unit::Kill, not DealDamage).
    if (script.dealDamage.power == SO_DEALDAMAGE_KILL)
    {
        if (!pSource->IsAlive())
            return ShouldAbortScript(script);

        pSource->Kill(pTarget, nullptr, false);
        return false;
    }

    // Mana: taken, not hit -- a unit without mana loses nothing -- and, drained, the source's to gain.
    if (script.dealDamage.power == SO_DEALDAMAGE_MANA)
    {
        if (pTarget->GetPowerType() != POWER_MANA)
            return false;

        uint32 const amount = script.dealDamage.isPercent ? pTarget->GetMaxPower(POWER_MANA) * (script.dealDamage.damage / 100.0f) : script.dealDamage.damage;
        int32 const taken = -pTarget->ModifyPower(POWER_MANA, -int32(amount));

        if (script.dealDamage.drain && pSource->IsAlive() && pSource->GetPowerType() == POWER_MANA)
            pSource->ModifyPower(POWER_MANA, taken);

        return false;
    }

    // datalong2 1: a percent of the max health; 2: a percent of the current health (100 is exactly the current health, as Unit::DoKillUnit deals it)
    uint32 damage = script.dealDamage.damage;
    if (script.dealDamage.isPercent == SO_DEALDAMAGE_PERCENT_CURRENT)
        damage = script.dealDamage.damage == 100 ? pTarget->GetHealth() : pTarget->GetHealth()*(script.dealDamage.damage / 100.0f);
    else if (script.dealDamage.isPercent)
        damage = pTarget->GetMaxHealth()*(script.dealDamage.damage / 100.0f);
    // dataint 0: the plain physical hit. A school mask: periodic damage of that school, with no spell and no threat.
    if (script.dealDamage.schoolMask)
        pSource->DealDamage(pTarget, damage, nullptr, DOT, SpellSchoolMask(script.dealDamage.schoolMask), nullptr, false, nullptr, false);
    else
        pSource->DealDamage(pTarget, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);

    // A drain: the source gains the damage reckoned, as a boss's own drain of the raid did --
    // not a heal (no threat, no healing done), its health raised up to its maximum.
    if (script.dealDamage.drain && pSource->IsAlive())
        pSource->SetHealth(std::min<uint64>(uint64(pSource->GetHealth()) + damage, pSource->GetMaxHealth()));

    return false;
}


// SCRIPT_COMMAND_CALL_FOR_HELP (50)
bool Map::ScriptCommand_CallForHelp(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_CALL_FOR_HELP (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->IsAlive())
        return ShouldAbortScript(script);

    pSource->CallForHelp(script.x);

    return false;
}

// SCRIPT_COMMAND_SET_SHEATH (51)
bool Map::ScriptCommand_SetSheath(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_SHEATH (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->SetSheath(SheathState(script.setSheath.sheathState));

    return false;
}

// SCRIPT_COMMAND_INVINCIBILITY (52)
bool Map::ScriptCommand_Invincibility(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_INVINCIBILITY (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    uint32 hp = script.invincibility.isPercent ?
                pSource->GetMaxHealth() * script.invincibility.health / 100
                : 
                script.invincibility.health;
    pSource->SetInvincibilityHpThreshold(hp);

    return false;
}

// SCRIPT_COMMAND_GAME_EVENT (53)
bool Map::ScriptCommand_GameEvent(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    if (script.gameEvent.mode == 1 || script.gameEvent.mode == 2)
    {
        sGameEventMgr.EnableEvent(script.gameEvent.eventId, script.gameEvent.mode == 2);
        return false;
    }

    if (script.gameEvent.start)
        sGameEventMgr.StartEvent(script.gameEvent.eventId, script.gameEvent.overwrite);
    else
        sGameEventMgr.StopEvent(script.gameEvent.eventId, script.gameEvent.overwrite);

    return false;
}

// SCRIPT_COMMAND_SET_SERVER_VARIABLE (54)
bool Map::ScriptCommand_ServerVariable(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    // mode ADD adds datalong2 to the stored value (none counts 0) and stops at 0xFFFFFFFF; NO_SAVE keeps the variable in memory only
    // (finding 1: the add is one locked step in ObjectMgr, so two maps adding in one tick both count)
    uint32 const value = script.serverVariable.mode == SERVER_VARIABLE_NOW ? uint32(time(nullptr)) : script.serverVariable.value;
    bool const memoryOnly = script.serverVariable.flags & SERVER_VARIABLE_FLAG_NO_SAVE;
    if (script.serverVariable.mode == SERVER_VARIABLE_ADD)
        McmTw::Unsup_AddSavedVariable(sObjectMgr, script.serverVariable.index, value, memoryOnly);
    else if (memoryOnly)
        McmTw::Unsup_SetSavedVariableMemoryOnly(sObjectMgr, script.serverVariable.index, value);
    else
        sObjectMgr.SetSavedVariable(script.serverVariable.index, value, true);

    // the game events update at the next world tick: the timer is set past its interval, as the world's own update then finds it passed
    if (script.serverVariable.flags & SERVER_VARIABLE_FLAG_EVENTS_NEXT_TICK)
        sWorld.SetWorldUpdateTimer(WUPDATE_EVENTS, uint32(sWorld.GetWorldUpdateTimerInterval(WUPDATE_EVENTS)) + 1);

    return false;
}

// SCRIPT_COMMAND_SEND_WORLD_STATE (111): mod-event-war-effort SendWorldStateUpdateToPlayer. The gossip texts carry world-state
// placeholders ($1997w); the client shows the value of its last zone init until it is sent a new one, so a collector's progress text sends the stock before it opens.
bool Map::ScriptCommand_SendWorldState(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Player* pPlayer;

    if (!((pPlayer = ToPlayer(target)) || (pPlayer = ToPlayer(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SEND_WORLD_STATE (script id %u) call for a nullptr or non-player object (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    uint32 const value = script.worldState.varIndex ? sObjectMgr.GetSavedVariable(script.worldState.varIndex, 0) : uint32(script.worldState.value);
    pPlayer->SendUpdateWorldState(script.worldState.stateId, value);
    return false;
}

// SCRIPT_COMMAND_CREATURE_SPELLS (55)
bool Map::ScriptCommand_CreatureSpells(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_CREATURE_SPELLS (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    const uint32 roll = urand(1, 100);
    uint32 sum = 0;
    uint32 chosenId = 0;

    for (int i = 0; i < 4; i++)
    {
        const uint32 currentId = script.creatureSpells.spellListId[i];
        const uint32 currentChance = script.creatureSpells.chance[i];

        if (!currentChance)
            continue;

        if ((roll > sum) && (roll <= (sum + currentChance)))
        {
            chosenId = currentId;
            break;
        }

        sum += currentChance;
    }

    if (pSource->AI())
        pSource->AI()->SetSpellsList(chosenId);
    else
        return ShouldAbortScript(script);

    return false;
}

// SCRIPT_COMMAND_REMOVE_GUARDIANS (56)
bool Map::ScriptCommand_RemoveGuardians(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_REMOVE_GUARDIANS (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }
    
    if (script.removeGuardian.creatureId)
    {
        pSource->RemoveGuardiansWithEntry(script.removeGuardian.creatureId);
    }
    else
        pSource->RemoveGuardians();

    return false;
}

// SCRIPT_COMMAND_ADD_SPELL_COOLDOWN (57)
bool Map::ScriptCommand_AddSpellCooldown(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ADD_SPELL_COOLDOWN (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    McmTw::AddSpellCooldown(pSource, script.addCooldown.spellId, 0, time(nullptr) + script.addCooldown.cooldown);
    if (Player* pPlayer = pSource->ToPlayer())
        pPlayer->SendSpellCooldown(script.addCooldown.spellId, Milliseconds(script.addCooldown.cooldown * IN_MILLISECONDS), pPlayer->GetObjectGuid());

    return false;
}

// SCRIPT_COMMAND_REMOVE_SPELL_COOLDOWN (58)
bool Map::ScriptCommand_RemoveSpellCooldown(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_REMOVE_SPELL_COOLDOWN (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (script.removeCooldown.spellId)
        pSource->RemoveSpellCooldown(sSpellMgr.GetSpellEntry(script.removeCooldown.spellId), true);
    else
        McmTw::RemoveAllSpellCooldown(pSource);

    return false;
}

// SCRIPT_COMMAND_SET_REACT_STATE (59)
bool Map::ScriptCommand_SetReactState(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_REACT_STATE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->SetReactState(ReactStates(script.setReactState.state));

    return false;
}



// SCRIPT_COMMAND_END_MAP_EVENT (62)
bool Map::ScriptCommand_EndMapEvent(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    auto itr = m_mScriptedEvents.find(script.endMapEvent.eventId);

    if (itr == m_mScriptedEvents.end())
        return ShouldAbortScript(script);

    itr->second.EndEvent(script.endMapEvent.success);

    return false;
}


// SCRIPT_COMMAND_REMOVE_MAP_EVENT_TARGET (64)
bool Map::ScriptCommand_RemoveMapEventTarget(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    ScriptedEvent* pEvent = GetScriptedMapEvent(script.removeMapEventTarget.eventId);

    if (!pEvent)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_REMOVE_MAP_EVENT_TARGET (script id %u) call for a non-existing scripted map event (EventId: %u), skipping.", script.id, script.removeMapEventTarget.eventId);
        return ShouldAbortScript(script);
    }

    switch (script.removeMapEventTarget.targets)
    {
        case SO_REMOVETARGET_SELF:
        {
            if (!source)
                return ShouldAbortScript(script);

            for (auto itr = pEvent->m_vTargets.begin(); itr != pEvent->m_vTargets.end(); ++itr)
            {
                if (itr->target == source->GetObjectGuid())
                {
                    pEvent->m_vTargets.erase(itr);
                    return false;
                }
            }
            break;
        }
        case SO_REMOVETARGET_ONE_FIT_CONDITION:
        case SO_REMOVETARGET_ALL_FIT_CONDITION:
        {
            if (!script.removeMapEventTarget.conditionId)
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_REMOVE_MAP_EVENT_TARGET (script id %u) call with `datalong3`=%u but without a condition Id, skipping.", script.id, script.removeMapEventTarget.targets);
                return ShouldAbortScript(script);
            }

            for (auto itr = pEvent->m_vTargets.begin(); itr != pEvent->m_vTargets.end();)
            {
                if (WorldObject* pObject = GetWorldObject(itr->target))
                {
                    if (IsConditionSatisfied(script.removeMapEventTarget.conditionId, source, this, pObject, CONDITION_FROM_DBSCRIPTS))
                    {
                        itr = pEvent->m_vTargets.erase(itr);
                        if (script.removeMapEventTarget.targets == SO_REMOVETARGET_ONE_FIT_CONDITION)
                            return false;
                        continue;
                    }
                }
                
                ++itr;
            }
            break;
        }
        case SO_REMOVETARGET_ALL_TARGETS:
        {
            pEvent->m_vTargets.clear();
            break;
        }
    }

    return false;
}

// SCRIPT_COMMAND_SET_MAP_EVENT_DATA (65)
bool Map::ScriptCommand_SetMapEventData(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    ScriptedEvent* pEvent = GetScriptedMapEvent(script.setMapEventData.eventId);

    if (!pEvent)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_MAP_EVENT_DATA (script id %u) call for a non-existing scripted map event (EventId: %u), skipping.", script.id, script.setMapEventData.eventId);
        return ShouldAbortScript(script);
    }

    switch (script.setMapEventData.type)
    {
        case SO_MAPEVENTDATA_RAW:
        {
            pEvent->SetData(script.setMapEventData.index, script.setMapEventData.data);
            break;
        }
        case SO_MAPEVENTDATA_INCREMENT:
        {
            pEvent->IncrementData(script.setMapEventData.index, script.setMapEventData.data);
            break;
        }
        case SO_MAPEVENTDATA_DECREMENT:
        {
            pEvent->DecrementData(script.setMapEventData.index, script.setMapEventData.data);
            break;
        }
    }

    return false;
}

// SCRIPT_COMMAND_SEND_MAP_EVENT (66)
bool Map::ScriptCommand_SendMapEvent(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    ScriptedEvent* pEvent = GetScriptedMapEvent(script.sendMapEvent.eventId);

    if (!pEvent)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SEND_MAP_EVENT (script id %u) call for a non-existing scripted map event (EventId: %u), skipping.", script.id, script.sendMapEvent.eventId);
        return ShouldAbortScript(script);
    }

    // with SF_GENERAL_FORWARD_TARGET the step's final target goes to each receiver as the invoker, as SEND_SCRIPT_EVENT (85) hands it on
    // (e.g. the myrmidons join at Herod's victim). Without it the receivers see none.
    WorldObject* const invoker = (script.raw.data[4] & SF_GENERAL_FORWARD_TARGET) ? target : nullptr;

    switch (script.sendMapEvent.targets)
    {
        case SO_SENDMAPEVENT_MAIN_TARGETS_ONLY:
        {
            pEvent->SendEventToMainTargets(script.sendMapEvent.data);
            break;
        }
        case SO_SENDMAPEVENT_EXTRA_TARGETS_ONLY:
        {
            pEvent->SendEventToAdditionalTargets(script.sendMapEvent.data);
            break;
        }
        case SO_SENDMAPEVENT_ALL_TARGETS:
        {
            pEvent->SendEventToAllTargets(script.sendMapEvent.data);
            break;
        }
    }

    return false;
}

// SCRIPT_COMMAND_SET_DEFAULT_MOVEMENT (67)
bool Map::ScriptCommand_SetDefaultMovement(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_DEFAULT_MOVEMENT (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->SetDefaultMovementType(MovementGeneratorType(script.setDefaultMovement.movementType));

    if (script.setDefaultMovement.movementType == RANDOM_MOTION_TYPE)
        pSource->SetWanderDistance(script.setDefaultMovement.param1);

    if (pSource->IsAlive())
        pSource->GetMotionMaster()->InitializeNewDefault(script.setDefaultMovement.alwaysReplace);

    return false;
}



// SCRIPT_COMMAND_FAIL_QUEST (70)
bool Map::ScriptCommand_FailQuest(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Player* pSource;

    // accept player in any one from target/source arg
    if ((pSource = ToPlayer(target)) || (pSource = ToPlayer(source)))
    {
        switch (script.failQuest.scope)
        {
            case 1:
                if (pSource->GetQuestStatus(script.failQuest.questId) == QUEST_STATUS_INCOMPLETE)
                    pSource->FailQuest(script.failQuest.questId);
                break;
            case 2:
                pSource->FailQuest(script.failQuest.questId);
                break;
            default:
                pSource->GroupEventFailHappens(script.failQuest.questId);
                break;
        }
    }
    else
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_FAIL_QUEST (script id %u) call for a nullptr object, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    return false;
}


// SCRIPT_COMMAND_ASSIST_UNIT (72)
bool Map::ScriptCommand_AssistUnit(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ASSIST_UNIT (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    Unit* pTarget = ToUnit(target);

    if (!pTarget)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ASSIST_UNIT (script id %u) call for a nullptr or non-unit target (TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->IsInMap(pTarget))
        return ShouldAbortScript(script);

    Unit* pAttacker = pTarget->GetAttackerForHelper();

    if (!pAttacker)
        return false;

    float const range = script.assistUnit.range ? float(script.assistUnit.range) : 40.0f;
    if (pSource->IsValidAttackTarget(pAttacker) && pSource->IsWithinDistInMap(pAttacker, range))
        pSource->EnterCombatWithTarget(pAttacker);

    return false;
}

// SCRIPT_COMMAND_COMBAT_STOP (73)
bool Map::ScriptCommand_CombatStop(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_COMBAT_STOP (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (pSource->IsInCombat())
    {
        pSource->CombatStop(true);
        pSource->DeleteThreatList();
    }  

    return false;
}

// SCRIPT_COMMAND_ADD_AURA (74)
bool Map::ScriptCommand_AddAura(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ADD_AURA (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // 0x1 makes the target a must, as the aura's caster (a charm whose caster has to be Chromaggus). A Unit target is the caster; without a target the source is its own.
    Unit* pCaster = ToUnit(target);
    if ((script.addAura.casterFlags & ADD_AURA_CASTER_IS_TARGET) && !pCaster)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ADD_AURA (script id %u) with ADD_AURA_CASTER_IS_TARGET call for a nullptr or non-unit target (TypeId: %u), skipping.", script.id, target ? uint32(target->GetTypeId()) : 0u);
        return ShouldAbortScript(script);
    }

    SpellAuraHolder* pHolder = pSource->AddAura(script.addAura.spellId, script.addAura.flags, pCaster);

    // a duration of the row's own (e.g. 24000 ms where the spell's index is endless)
    if (pHolder && script.addAura.duration)
    {
        pHolder->SetAuraMaxDuration(int32(script.addAura.duration));
        pHolder->SetAuraDuration(int32(script.addAura.duration));
        pHolder->UpdateAuraDuration();
    }

    return false;
}

// SCRIPT_COMMAND_ADD_THREAT (75)
bool Map::ScriptCommand_AddThreat(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ADD_THREAT (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->IsInCombat() || !pSource->IsAlive())
        return false;

    Unit* pTarget = ToUnit(target);

    if (!pTarget)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ADD_THREAT (script id %u) call for a nullptr or non-unit target (TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // datalong: how much -- a summoned add held to the player it was sent at.
    // datalong2 makes it urand(datalong, datalong2) (e.g. `urand(1000, 2000)`); datalong3 bit 0x1 puts it on the list as addThreatDirectly does, with no threat modifiers;
    // bit 0x2 skips the IsValidAttackTarget test, so a charmed, friendly player stays on the list
    if (((script.addThreat.flags & ADD_THREAT_ANY_TARGET) || pSource->IsValidAttackTarget(pTarget)) && pSource->IsInMap(pTarget))
    {
        float const threat = script.addThreat.maxThreat ? float(urand(script.addThreat.threat, script.addThreat.maxThreat)) : float(script.addThreat.threat);
        if (script.addThreat.flags & ADD_THREAT_DIRECT)
            pSource->GetThreatManager().addThreatDirectly(pTarget, threat);
        else
            pSource->AddThreat(pTarget, threat);
    }

    return false;
}

// SCRIPT_COMMAND_SUMMON_OBJECT (76)
bool Map::ScriptCommand_SummonObject(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    if (!source)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SUMMON_OBJECT (script id %u) call for a nullptr source, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    float x = script.x ? script.x : source->GetPositionX();
    float y = script.y ? script.y : source->GetPositionY();
    float z = script.z ? script.z : source->GetPositionZ();
    float o = script.o ? script.o : source->GetOrientation();

    // a point from the source or the target.
    if (script.summonObject.positionType != SCRIPT_POSITION_ABSOLUTE &&
        !McmResolveScriptPosition(script.summonObject.positionType, script, source, target, x, y, z, o))
        return ShouldAbortScript(script);

    // datalong 0: the entry is the source's object data number dataint2 (set by SCRIPT_COMMAND_SET_OBJECT_DATA)
    uint32 entry = script.summonObject.gameobject_entry;
    if (!entry || (script.raw.data[4] & SF_ENTRY_FROM_DATA))
    {
        int32 const dataEntry = McmTw::GetScriptData(source, uint32(script.summonObject.entryDataIndex));
        if (dataEntry <= 0 || !sObjectMgr.GetGameObjectTemplate(uint32(dataEntry)))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SUMMON_OBJECT (script id %u) the source's object data %d is %d, not a gameobject_template entry, skipping.", script.id, script.summonObject.entryDataIndex, dataEntry);
            return ShouldAbortScript(script);
        }
        entry = uint32(dataEntry);
    }

    GameObject* const pSummoned = source->SummonGameObject(entry, x, y, z, o, 0, 0, 0, 0, script.summonObject.respawn_time);

    // a scale of its own, as Kel'Thuzad's pull portal: SetObjectScale, then a map Remove + Add so the client takes the scale
    if (script.summonObject.scale > 0 && pSummoned)
    {
        pSummoned->SetObjectScale(script.summonObject.scale / 100.0f);
        if (Map* const pMap = pSummoned->GetMap())
        {
            pMap->Remove(pSummoned, false);
            pMap->Add(pSummoned);
        }
    }

    // a trap the summoner fires at once; the source must be a Unit to be the user, anything else only summons
    if (script.summonObject.useBySource == 1 && pSummoned)
    {
        if (Unit* const pUser = ToUnit(source))
            pSummoned->Use(pUser);
    }
    // 2: the target uses it, with the owner cleared around the call, so a trap acts as itself and not as the source
    else if (script.summonObject.useBySource == 2 && pSummoned)
    {
        Unit* const pUser = ToUnit(target);
        if (!pUser)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SUMMON_OBJECT (script id %u) datalong4 2 needs a Unit target, skipping.", script.id);
            return ShouldAbortScript(script);
        }
        ObjectGuid const prevOwner = pSummoned->GetOwnerGuid();
        pSummoned->SetOwnerGuid(ObjectGuid());
        pSummoned->Use(pUser);
        pSummoned->SetOwnerGuid(prevOwner);
    }

    // gone at once: the client has been sent the create, the object does not wait for its respawn time to run out
    if (script.summonObject.deleteAtOnce == 1 && pSummoned)
    {
        pSummoned->SetRespawnTime(0);
        pSummoned->Delete();
    }

    return false;
}

// SCRIPT_COMMAND_SET_FLY (77)
bool Map::ScriptCommand_SetFly(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_FLY (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // datalong2 1 is SetHover, a flag change the clients are sent; 2 is SetLevitate and 0 SetFly, both server side only
    if (script.setFly.mode == SET_FLY_MODE_HOVER)
        pSource->SetHover(script.setFly.enabled);
    else if (script.setFly.mode == SET_FLY_MODE_LEVITATE)
        pSource->SetLevitate(script.setFly.enabled);
    else
        pSource->SetFly(script.setFly.enabled);

    return false;
}

// SCRIPT_COMMAND_JOIN_CREATURE_GROUP (78)
bool Map::ScriptCommand_JoinCreatureGroup(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_JOIN_CREATURE_GROUP (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    Creature* pTarget = ToCreature(target);

    if (!pTarget)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_JOIN_CREATURE_GROUP (script id %u) call for a nullptr or non-creature target (TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // y above x makes the distance a random one in [x, y]
    float const distance = script.y > script.x ? frand(script.x, script.y) : script.x;
    pSource->JoinCreatureGroup(pTarget, distance, script.o, script.joinCreatureGroup.options);

    return false;
}

// SCRIPT_COMMAND_LEAVE_CREATURE_GROUP (79)
bool Map::ScriptCommand_LeaveCreatureGroup(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_LEAVE_CREATURE_GROUP (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->LeaveCreatureGroup();

    return false;
}

// SCRIPT_COMMAND_SET_GO_STATE (80)
bool Map::ScriptCommand_SetGoState(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    GameObject *pGo = nullptr;

    if (!((pGo = ToGameObject(target)) || (pGo = ToGameObject(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_GO_STATE (script id %u) call for a nullptr gameobject, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    pGo->SetGoState(GOState(script.setGoState.state));
    return false;
}


// SCRIPT_COMMAND_LOAD_GAMEOBJECT_SPAWN (82)
bool Map::ScriptCommand_LoadGameObject(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    GameObjectData const* pGameObjectData = sObjectMgr.GetGOData(script.loadGo.goGuid);

    if (GetId() != pGameObjectData->position.mapId)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_LOAD_GAMEOBJECT_SPAWN (script id %u) tried to spawn guid %u on wrong map %u.", script.id, script.loadGo.goGuid, GetId());
        return ShouldAbortScript(script);
    }

    if (GetGameObject(ObjectGuid(HIGHGUID_GAMEOBJECT, pGameObjectData->id, script.loadGo.goGuid)))
        return ShouldAbortScript(script); // already spawned

    GameObject* pGameobject = new GameObject;
    if (!pGameobject->LoadFromDB(script.loadGo.goGuid, this, true))
        delete pGameobject;
    else
        Add(pGameobject);

    return false;
}

// SCRIPT_COMMAND_QUEST_CREDIT (83)
bool Map::ScriptCommand_QuestCredit(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Player* pPlayer;

    if (!((pPlayer = ToPlayer(target)) || (pPlayer = ToPlayer(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_QUEST_CREDIT (script id %u) call for a nullptr player, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    WorldObject* pWorldObject = source && !source->IsPlayer() ? source : (target && !target->IsPlayer() ? target : nullptr);
    if (!pWorldObject)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_QUEST_CREDIT (script id %u) call for a nullptr target, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    // datalong QUEST_CREDIT_CASTED_OR_GO (0x1): the objective counts as a kill / cast / game object use credit, as Player::CastedCreatureOrGO gives it
    // (a game object source, e.g. a control panel, whose objective is a negative creature id the creature path skips); 0 keeps the talked-to credit.
    if (script.questCredit.flags & QUEST_CREDIT_CASTED_OR_GO)
        pPlayer->CastedCreatureOrGO(pWorldObject->GetEntry(), pWorldObject->GetObjectGuid(), 0);
    else
        pPlayer->TalkedToCreature(pWorldObject->GetEntry(), pWorldObject->GetObjectGuid());

    return false;
}

// SCRIPT_COMMAND_SET_GOSSIP_MENU (84)
bool Map::ScriptCommand_SetGossipMenu(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_GOSSIP_MENU (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->SetDefaultGossipMenuId(script.setGossipMenu.gossipMenuId);

    return false;
}

// SCRIPT_COMMAND_SEND_SCRIPT_EVENT (85)
bool Map::ScriptCommand_SendScriptEvent(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SEND_SCRIPT_EVENT (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (pSource->AI())
        pSource->AI()->OnScriptEventHappened(script.sendScriptEvent.eventId, script.sendScriptEvent.eventData, target);
    else
        return ShouldAbortScript(script);

    return false;
}

// SCRIPT_COMMAND_SET_PVP (86)
bool Map::ScriptCommand_SetPvP(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Player* pSource;

    if (!((pSource = ToPlayer(target)) || (pSource = ToPlayer(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_PVP (script id %u) call for a nullptr or non-player object (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->UpdatePvP(script.setPvP.enabled);
    if (script.setPvP.enabled)
        pSource->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_ENTER_PVP_COMBAT);

    return false;
}

// SCRIPT_COMMAND_RESET_DOOR_OR_BUTTON (87)
bool Map::ScriptCommand_ResetDoorOrButton(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    GameObject* pGo = nullptr;

    if (!((pGo = ToGameObject(target)) || (pGo = ToGameObject(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_RESET_DOOR_OR_BUTTON (script id %u) call for a nullptr gameobject, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    pGo->ResetDoorOrButton();
    return false;
}

// SCRIPT_COMMAND_SET_COMMAND_STATE (88)
bool Map::ScriptCommand_SetCommandState(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_COMMAND_STATE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->HandlePetCommand((CommandStates)script.setCommandState.commandState, ToUnit(target));

    return false;
}

// SCRIPT_COMMAND_PLAY_CUSTOM_ANIM (89)
bool Map::ScriptCommand_PlayCustomAnim(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    GameObject* pGo = nullptr;

    if (!((pGo = ToGameObject(target)) || (pGo = ToGameObject(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_PLAY_CUSTOM_ANIM (script id %u) call for a nullptr gameobject, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    pGo->SendGameObjectCustomAnim(script.playCustomAnim.animId);
    return false;
}


// SCRIPT_COMMAND_LOAD_CREATURE_SPAWN (91)
bool Map::ScriptCommand_LoadCreatureSpawn(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    // A script loads a spawn once: its grid is loaded here and kept, as an active spawn's is, or the load fails on a grid no one is near.
    if (CreatureData const* pSpawnData = sObjectMgr.GetCreatureData(script.loadCreature.dbGuid))
    {
        if (pSpawnData->position.mapId == GetId() && !IsLoaded(pSpawnData->position.x, pSpawnData->position.y))
        {
            Cell cell(MaNGOS::ComputeCellPair(pSpawnData->position.x, pSpawnData->position.y));
            LoadGrid(cell, true);
        }
    }

    if (script.loadCreature.withGroup)
    {
        if (!LoadCreatureSpawnWithGroup(script.loadCreature.dbGuid))
            return ShouldAbortScript(script);
    }
    else
    {
        if (!LoadCreatureSpawn(script.loadCreature.dbGuid))
            return ShouldAbortScript(script);
    }

    return false;
}

// SCRIPT_COMMAND_START_SCRIPT_ON_ZONE (92)
bool Map::ScriptCommand_StartScriptOnZone(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    for (auto const& itr : m_mapRefManager)
    {
        if (itr.getSource()->GetCachedZoneId() == script.startScriptOnZone.zoneId)
        {
            ScriptsStart(sGenericScripts, script.startScriptOnZone.scriptId, itr.getSource()->GetObjectGuid(), target ? target->GetObjectGuid() : ObjectGuid());
        }
    }

    return false;
}

// SCRIPT_COMMAND_THREAT_COPY (99): the target creature's threat list taken over by the source, value by
// value, as Ighal'for's imps and Mergothid took his (modules/mod-stormwrought-ruins, ThreatCopier / CopyThreatTo):
// each living unit on the list is put in combat with the source and added to its list with the threat it has on the
// target (1 where that is 0 or less); with THREAT_COPY_ATTACK_TOP the source then attacks the target's top threat.
// What the source had on its list stays; the copied threat is added to it. With THREAT_COPY_EXCHANGE the two creatures swap their threat instead (see the branch below).
bool Map::ScriptCommand_ThreatCopy(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_THREAT_COPY (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    Creature* pDonor = ToCreature(target);

    if (!pDonor)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_THREAT_COPY (script id %u) call for a nullptr or non-creature target (TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (pSource == pDonor)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_THREAT_COPY (script id %u) copies a creature's threat list onto itself (%s), skipping.", script.id, pSource->GetGuidStr().c_str());
        return ShouldAbortScript(script);
    }

    // The source is gone or dead, or neither can have a list (a totem, a pet): nothing to take.
    if (!pSource->IsAlive() || !pSource->IsInWorld() || !pSource->CanHaveThreatList() || !pDonor->CanHaveThreatList())
        return false;

    if (script.threatCopy.flags & THREAT_COPY_EXCHANGE)
    {
        // Thaddius's Magnetic Pull: the two adds swap the threat they hold on the units concerned. Every value is read first; then each list gets
        // the delta (the other list's value - its own) through ThreatManager::addThreat, so a victim's threat modifiers (Salvation, a threat talent) scale it.
        std::vector<ObjectGuid> concerned;
        if (script.threatCopy.flags & THREAT_COPY_VICTIMS_ONLY)
        {
            Unit* pSourceVictim = pSource->GetVictim();
            Unit* pDonorVictim = pDonor->GetVictim();
            if (!pSourceVictim || !pDonorVictim)
                return ShouldAbortScript(script);                   // swaps only when both adds have a victim
            concerned.push_back(pSourceVictim->GetObjectGuid());
            if (pDonorVictim != pSourceVictim)
                concerned.push_back(pDonorVictim->GetObjectGuid());
        }
        else
        {
            for (HostileReference const* ref : pSource->GetThreatManager().getThreatList())
                concerned.push_back(ref->getUnitGuid());
            for (HostileReference const* ref : pDonor->GetThreatManager().getThreatList())
                if (std::find(concerned.begin(), concerned.end(), ref->getUnitGuid()) == concerned.end())
                    concerned.push_back(ref->getUnitGuid());
        }

        struct ExchangeEntry
        {
            Unit* unit;
            float own;                                              // the source's threat on the unit
            float other;                                            // the donor's threat on the unit
        };
        std::vector<ExchangeEntry> entries;
        entries.reserve(concerned.size());
        for (ObjectGuid const& guid : concerned)
        {
            Unit* pUnit = GetUnit(guid);
            if (!pUnit)
                continue;
            entries.push_back({ pUnit, pSource->GetThreatManager().getThreat(pUnit), pDonor->GetThreatManager().getThreat(pUnit) });
        }

        for (ExchangeEntry const& entry : entries)
        {
            if (entry.other != entry.own)
            {
                pSource->GetThreatManager().addThreat(entry.unit, entry.other - entry.own);
                pDonor->GetThreatManager().addThreat(entry.unit, entry.own - entry.other);
            }
        }
    }
    else
    {
        // The donor's list is read first and the source's changed after: a unit is put in combat with the source on the way
        // (Unit::SetInCombatWith), which can reach into the lists.
        std::vector<std::pair<ObjectGuid, float>> copied;
        ThreatList const& donorList = pDonor->GetThreatManager().getThreatList();
        copied.reserve(donorList.size());
        for (HostileReference const* ref : donorList)
            copied.emplace_back(ref->getUnitGuid(), ref->getThreat());

        // THREAT_COPY_EACH: what a module does for each unit of a list: SetInCombatWith(unit), AddThreat(unit), AI()->AttackStart(unit)
        if (script.threatCopy.flags & THREAT_COPY_EACH)
        {
            for (auto const& entry : copied)
            {
                Unit* pUnit = GetUnit(entry.first);

                if (!pUnit || !pUnit->IsAlive())
                    continue;

                pSource->SetInCombatWith(pUnit);
                pSource->AddThreat(pUnit);
                if (pSource->AI())
                    pSource->AI()->AttackStart(pUnit);
            }
            return false;
        }

        for (auto const& entry : copied)
        {
            Unit* pUnit = GetUnit(entry.first);

            if (!pUnit || !pUnit->IsAlive())
                continue;

            pUnit->SetInCombatWith(pSource);
            pSource->GetThreatManager().addThreatDirectly(pUnit, entry.second > 0.0f ? entry.second : 1.0f);
        }
    }

    if (script.threatCopy.flags & THREAT_COPY_ATTACK_TOP)
    {
        if (Unit* pTopThreat = pDonor->SelectAttackingTarget(ATTACKING_TARGET_TOPAGGRO, 0))
        {
            if (pSource->AI())
                pSource->AI()->AttackStart(pTopThreat);
        }
    }

    return false;
}

// SCRIPT_COMMAND_SET_RESPAWN_DELAY (100): the source creature's respawn delay, as Creature::SetRespawnDelay
// in a script (Grand Sorcerer Ardaeus's death gives Brother Eric Vesper a week). It is the delay of
// the creature's next death: a dead creature's respawn time was fixed as it died (Creature::SetDeathState), and it stays.
// The delay holds until the creature is loaded again from the database (spawntimesecs).
// datalong2 & 1: a source that is dead now also gets its pending respawn moved to now + the delay, as a module
// calls SetRespawnTime(n) beside SetRespawnDelay(n).
// datalong3: the maximum, in seconds. With it the delay is urand(datalong, datalong3), rolled once for the step (both calls use it);
// 0 keeps the fixed datalong.
// datalong2 & 2: the busy-realm scaling, for a creature that has no SPAWN_FLAG_DYNAMIC_RESPAWN_TIME to do it (a summon): with more
// active sessions than BLIZZLIKE_REALM_POPULATION the rolled delay is multiplied by BLIZZLIKE_REALM_POPULATION / active sessions.
bool Map::ScriptCommand_SetRespawnDelay(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_RESPAWN_DELAY (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // one roll for both calls below
    uint32 delay = script.setRespawnDelay.maxDelay ? urand(script.setRespawnDelay.delay, script.setRespawnDelay.maxDelay) : script.setRespawnDelay.delay;

    if ((script.setRespawnDelay.flags & 0x2) && sWorld.GetActiveSessionCount() > BLIZZLIKE_REALM_POPULATION)
        delay *= float(BLIZZLIKE_REALM_POPULATION) / float(sWorld.GetActiveSessionCount());

    pSource->SetRespawnDelay(delay);

    if ((script.setRespawnDelay.flags & 0x1) && pSource->IsDead())
    {
        pSource->SetRespawnTime(delay);
        pSource->SaveRespawnTime();                         // the saved respawn time follows the new one, as at a death
    }

    return false;
}

// SCRIPT_COMMAND_SPELL_IMMUNITY (101): permanent immunities on the source, as a module sets them with
// ApplySpellImmune(0, type, value, apply) (Razjal's sands). An effect or state immunity is the one
// spell effect or aura type in datalong2 (SPELL_EFFECT_ATTACK_ME, SPELL_AURA_MOD_TAUNT); a school
// or damage mask is one entry (SPELL_SCHOOL_MASK_ALL); a dispel or mechanic mask is one entry per bit.
// A removal takes an entry of the same value away, a creature type's own as well.
bool Map::ScriptCommand_SpellImmunity(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SPELL_IMMUNITY (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    bool const apply = script.spellImmunity.apply != 0;

    if (script.spellImmunity.type == IMMUNITY_EFFECT || script.spellImmunity.type == IMMUNITY_STATE ||
        script.spellImmunity.type == IMMUNITY_SCHOOL || script.spellImmunity.type == IMMUNITY_DAMAGE)
        pSource->ApplySpellImmune(0, script.spellImmunity.type, script.spellImmunity.mask, apply);
    else
    {
        for (uint32 value = 1; value < 32; ++value)
            if (script.spellImmunity.mask & (1u << value))
                pSource->ApplySpellImmune(0, script.spellImmunity.type, value, apply);
    }

    return false;
}

// SCRIPT_COMMAND_SET_EVENT_SPACING (102): sets the gap of one of the source creature's EventAI spaced queues,
// the PopEvent gap of an EventMap boss. See CreatureEventAI::UpdateSpacedEvents.
bool Map::ScriptCommand_SetEventSpacing(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);
    CreatureEventAI* pAI = pSource ? dynamic_cast<CreatureEventAI*>(pSource->AI()) : nullptr;

    if (!pAI)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_EVENT_SPACING (script id %u) call for a nullptr source or a creature without EventAI (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pAI->SetEventSpacing(script.setEventSpacing.queue, script.setEventSpacing.gap, script.setEventSpacing.retry, script.setEventSpacing.abortRetry, script.setEventSpacing.startNow != 0, script.setEventSpacing.abortFree != 0,
                         uint32(script.setEventSpacing.abortRetryMs), script.setEventSpacing.abortRetryEvent);
    return false;
}

// SCRIPT_COMMAND_SET_VISIBILITY (103): Unit::SetVisibility.
// With SVF_HOLD the creature's EventAI keeps its target clear, skips SelectHostileTarget and melee, and runs its timers and events.
// Showing it ends the hold and puts its victim back as the target.
bool Map::ScriptCommand_SetVisibility(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    // SVF_GAMEOBJECT: the GameObject source is hidden or shown (GameObject::SetVisible); it stays in the map
    if (script.setVisibility.flags & SVF_GAMEOBJECT)
    {
        GameObject* pGo = source ? source->ToGameObject() : nullptr;
        if (!pGo)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_VISIBILITY (script id %u) SVF_GAMEOBJECT for a nullptr or non-gameobject source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
            return ShouldAbortScript(script);
        }

        pGo->SetVisible(script.setVisibility.visible != 0);
        return false;
    }

    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_VISIBILITY (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    Creature* pCreature = ToCreature(source);
    if ((script.setVisibility.flags & SVF_HOLD) && !pCreature)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_VISIBILITY (script id %u) SVF_HOLD for a non-creature source (TypeId: %u), skipping.", script.id, source->GetTypeId());
        return ShouldAbortScript(script);
    }
    // only CreatureEventAI keeps the hold's rules and ends it at its Reset and evade; another AI would stay held until death
    if ((script.setVisibility.flags & SVF_HOLD) && !script.setVisibility.visible && !dynamic_cast<CreatureEventAI*>(pCreature->AI()))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_VISIBILITY (script id %u) SVF_HOLD for creature %u, which runs no EventAI, skipping.", script.id, pCreature->GetEntry());
        return ShouldAbortScript(script);
    }
    // one hold at a time. A hidden hold would overwrite a stopped one (COMBAT_HOLD 1) and its show would then end the stop too, so it is
    // refused as COMBAT_HOLD refuses a hidden hold. A hide without SVF_HOLD only hides the unit and leaves the stop as it is.
    if ((script.setVisibility.flags & SVF_HOLD) && !script.setVisibility.visible && (McmTw::GetHold(pCreature) == HOLD_STOPPED || McmTw::GetHold(pCreature) == HOLD_SOFT))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_VISIBILITY (script id %u) SVF_HOLD for creature %u, which is in a stopped or soft hold (SCRIPT_COMMAND_COMBAT_HOLD), skipping.", script.id, pCreature->GetEntry());
        return ShouldAbortScript(script);
    }

    if (script.setVisibility.visible)
    {
        pSource->SetVisibility(VISIBILITY_ON);
        if (pCreature && McmTw::IsVisibilityHold(pCreature))
        {
            McmTw::SetHold(pCreature, HOLD_NONE);
            if (Unit* pVictim = pCreature->GetVictim())
                pCreature->SetTargetGuid(pVictim->GetObjectGuid());
        }
    }
    else
    {
        pSource->SetVisibility(VISIBILITY_OFF);
        if (pCreature && (script.setVisibility.flags & SVF_HOLD))
        {
            McmTw::SetHold(pCreature, HOLD_HIDDEN);
            pCreature->SetTargetGuid(ObjectGuid());
        }
    }

    return false;
}

// SCRIPT_COMMAND_SET_HEALTH_MARK (104): the source creature's health mark for CONDITION_HEALTH_BELOW_MARK: its current health (mode 0),
// its current health percent truncated to a whole number (mode 1) or 100 percent (mode 2).
bool Map::ScriptCommand_SetHealthMark(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_HEALTH_MARK (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    switch (script.setHealthMark.mode)
    {
        case SET_HEALTH_MARK_PERCENT:
            McmTw::SetHealthMark(pSource, uint8(pSource->GetHealthPercent()), true);
            break;
        case SET_HEALTH_MARK_FULL:
            McmTw::SetHealthMark(pSource, 100, true);
            break;
        default:
            McmTw::SetHealthMark(pSource, pSource->GetHealth());
            break;
    }
    return false;
}

// SCRIPT_COMMAND_GO_TIMER (105): the object's own timer in ms (a step's delay is whole seconds).
// After it the generic script runs with the object as source (GameObject::Update).
bool Map::ScriptCommand_GoTimer(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    GameObject* pSource = ToGameObject(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_GO_TIMER (script id %u) call for a nullptr or non-gameobject source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    uint32 const maxMs = script.goTimer.maxDelayMs;
    pSource->GetMap()->AddMapTimer(maxMs ? urand(script.goTimer.delayMs, maxMs) : script.goTimer.delayMs, script.goTimer.scriptId, pSource->GetObjectGuid(), pSource->GetObjectGuid());
    return false;
}

// SCRIPT_COMMAND_COMBAT_HOLD (106): datalong 1 makes the calls and marks the
// creature stopped: CreatureEventAI runs no SelectHostileTarget, swings nothing and refuses AttackStart until datalong 0, its
// Reset, its evade, its combat stop or its death. The unit stays visible. datalong 1 needs a creature in combat that is not leaving it.
// datalong2 0x8 makes the soft hold instead (HOLD_SOFT): none of the calls, no packet; the creature keeps its victim, its movement and its motion
// master, and CreatureEventAI only stops its swing, its spell list and its target changes (0x10: it keeps picking with SelectHostileTarget).
// 0x20 (with 0x8) also drops the swing state without a packet, and AttackStart under the hold attacks without melee.
// 0x40 (with 0x8 only, not with 0x10 or 0x20) keeps the victim and fights it: no SelectHostileTarget while it has one, the swing and the spell list run, AttackStart is allowed.
bool Map::ScriptCommand_CombatHold(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_COMBAT_HOLD (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }
    // another AI would stay held until death: only CreatureEventAI keeps the hold's rules and ends it at Reset and evade (as SET_VISIBILITY's SVF_HOLD above)
    if (!dynamic_cast<CreatureEventAI*>(pSource->AI()))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_COMBAT_HOLD (script id %u) for creature %u, which runs no EventAI, skipping.", script.id, pSource->GetEntry());
        return ShouldAbortScript(script);
    }
    // a hidden hold ends only by showing the unit (SET_VISIBILITY 1): this command never leaves an invisible attacker
    if (McmTw::GetHold(pSource) == HOLD_HIDDEN)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_COMBAT_HOLD (script id %u) for creature %u, which is in a hidden hold (SET_VISIBILITY with SVF_HOLD), skipping.", script.id, pSource->GetEntry());
        return ShouldAbortScript(script);
    }

    if (script.combatHold.hold)
    {
        if (!pSource->IsAlive())
            return ShouldAbortScript(script);
        // the hold stops a fight. Out of combat nothing would end it but a release or
        // death -- no evade, no combat stop -- and a refused AttackStart would leave a creature that never fights back.
        if (!pSource->IsInCombat())
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_COMBAT_HOLD (script id %u) datalong 1 for creature %u, which is not in combat, skipping.", script.id, pSource->GetEntry());
            return ShouldAbortScript(script);
        }
        // the EVENT_T_LEAVE_COMBAT rows run inside Unit::CombatStop before ClearInCombat, so the check above passes there; the stop
        // would outlive the fight (OnCombatStop's release ran before the rows) and its Clear(false) would drop an evade's walk home.
        if (static_cast<CreatureEventAI*>(pSource->AI())->IsLeavingCombat())
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_COMBAT_HOLD (script id %u) datalong 1 for creature %u, which is leaving combat (EVENT_T_LEAVE_COMBAT), skipping.", script.id, pSource->GetEntry());
            return ShouldAbortScript(script);
        }

        if (script.combatHold.flags & COMBAT_HOLD_SOFT)
        {
            // the soft hold under a stopped one would undo the stop's rules without its release; a stopped hold over a soft one is allowed below
            if (McmTw::GetHold(pSource) == HOLD_STOPPED)
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_COMBAT_HOLD (script id %u) datalong2 0x8 (soft) for creature %u, which is in a stopped hold, skipping.", script.id, pSource->GetEntry());
                return ShouldAbortScript(script);
            }
            // nothing is sent and nothing moves: the attack, the movement and the motion master stay as they are
            McmTw::SetHold(pSource, HOLD_SOFT);
            static_cast<CreatureEventAI*>(pSource->AI())->SetHoldFlags(script.combatHold.flags);
            // 0x20: the swing state goes without an attack-stop (as a script's ClearUnitState); the victim and the target stay
            if (script.combatHold.flags & COMBAT_HOLD_QUIET_MELEE)
                pSource->ClearUnitState(UNIT_STATE_MELEE_ATTACKING);
            return false;
        }

        pSource->AttackStop(true);
        pSource->ClearTarget();
        pSource->StopMoving();
        pSource->GetMotionMaster()->Clear(false);
        pSource->GetMotionMaster()->MoveIdle();
        McmTw::SetHold(pSource, HOLD_STOPPED);
        // datalong2 0x1 also pauses the EventAI's event pass until the hold ends, 0x2 keeps the target guid, 0x4 skips the self-evade;
        // set afresh by every hold, so a plain hold clears them
        static_cast<CreatureEventAI*>(pSource->AI())->SetHoldFlags(script.combatHold.flags);
    }
    else if (McmTw::GetHold(pSource) == HOLD_STOPPED)
    {
        McmTw::SetHold(pSource, HOLD_NONE);                        // no hold: a no-op, so the release can run unconditionally
        static_cast<CreatureEventAI*>(pSource->AI())->SetHoldFlags(0);
    }
    else if (McmTw::GetHold(pSource) == HOLD_SOFT)
    {
        // the soft hold kept the victim: its guid goes back, as SET_VISIBILITY's show ends a hidden hold
        McmTw::SetHold(pSource, HOLD_NONE);
        static_cast<CreatureEventAI*>(pSource->AI())->SetHoldFlags(0);
        if (Unit* pVictim = pSource->GetVictim())
            pSource->SetTargetGuid(pVictim->GetObjectGuid());
    }

    return false;
}

// SCRIPT_COMMAND_REMEMBER_UNIT (107): the source stores the target unit; target type 31 reads it back
// datalong = the slot (0 or 1); datalong2 = 1 empties that slot, with no target needed
bool Map::ScriptCommand_RememberUnit(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (script.rememberUnit.clear)
    {
        if (!pSource)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_REMEMBER_UNIT (script id %u) clear call for a nullptr or non-creature source (TypeIdSource: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
            return ShouldAbortScript(script);
        }
        McmTw::SetRememberedUnit(pSource, ObjectGuid(), script.rememberUnit.slot);
        return false;
    }

    Unit* pTarget = ToUnit(target);

    if (!pSource || !pTarget)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_REMEMBER_UNIT (script id %u) call for a nullptr or non-creature source or a nullptr or non-unit target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    McmTw::SetRememberedUnit(pSource, pTarget->GetObjectGuid(), script.rememberUnit.slot, script.rememberUnit.keep != 0);
    return false;
}

// SCRIPT_COMMAND_SET_SPEED_RATE (108): Unit::SetSpeedRate, e.g. `SetSpeedRate(MOVE_WALK, 2.2f)`. MOVE_TO's travel time
// serves one leg only, not a path. datalong is the UnitMoveType, datalong2 the rate in hundredths. datalong2 0 sets the template
// rate of the move type, as a script's `SetSpeedRate(MOVE_RUN, <its speed_run>)` back to normal does: speed_run for MOVE_RUN,
// speed_walk for MOVE_WALK, 1.0 for the other types (the rate a creature starts with). Auras are not read, as SetSpeedRate does not.
bool Map::ScriptCommand_SetSpeedRate(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_SPEED_RATE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    UnitMoveType const moveType = UnitMoveType(script.setSpeedRate.moveType);
    float rate = float(script.setSpeedRate.rate) / 100.0f;
    if (!script.setSpeedRate.rate)
    {
        CreatureInfo const* pInfo = pSource->GetCreatureInfo();
        rate = moveType == MOVE_RUN ? pInfo->speed_run : moveType == MOVE_WALK ? pInfo->speed_walk : 1.0f;
    }

    pSource->SetSpeedRate(moveType, rate);
    return false;
}

// SCRIPT_COMMAND_SET_BASE_DAMAGE (109): the Pawns' Advance, once a second:
// `SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE / MAXDAMAGE, dmg_min / dmg_max * multiplier)` and `UpdateDamagePhysical`, the multiplier from the Pawns
// within 100 yd (the creature itself and the dead counted: GetCreatureListWithEntryInGrid has no alive check). The template's damage, as ResetStats takes it,
// not the rank's damagemod. Only the weapon base is written: every other damage term composes on top.
bool Map::ScriptCommand_SetBaseDamage(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_BASE_DAMAGE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    CreatureInfo const* pInfo = pSource->GetCreatureInfo();
    WeaponAttackType const attType = WeaponAttackType(script.setBaseDamage.attType);

    uint32 count = 0;
    if (script.setBaseDamage.radius)
    {
        std::list<Creature*> kin;
        pSource->GetCreatureListWithEntryInGrid(kin, script.setBaseDamage.entry ? script.setBaseDamage.entry : pSource->GetEntry(), float(script.setBaseDamage.radius));
        if (script.setBaseDamage.flags & SBD_COUNT_ALIVE)
            kin.remove_if([](Creature const* pCreature) { return !pCreature->IsAlive(); });
        count = kin.size();
    }

    float const factor = std::max(script.z, float(int32(count) + script.setBaseDamage.offset) * script.x);
    // The creature's own base damage at its level, as Creature::InitStatsForLevel gives it (the class-level damage times the template's multiplier and the rank's rate,
    // the variance either side); the TW template carries the same figures as dmg_min/dmg_max. A creature with no class-level row keeps its damage unchanged.
    float minDamage = 0.0f;
    float maxDamage = 0.0f;
    if (CreatureClassLevelStats const* pCLS = pSource->GetClassLevelStats())
    {
        float const average = (attType == RANGED_ATTACK ? pCLS->ranged_damage : pCLS->melee_damage) * pInfo->damage_multiplier * Creature::_GetDamageMod(pSource->IsPet() ? 0 : pInfo->rank);
        float const variance = average * pInfo->damage_variance;
        minDamage = average - variance;
        maxDamage = average + variance;
    }
    else
        return false;

    pSource->SetBaseWeaponDamage(attType, MINDAMAGE, minDamage * factor);
    pSource->SetBaseWeaponDamage(attType, MAXDAMAGE, maxDamage * factor);
    // SBD_NO_REFRESH is SetBaseWeaponDamage on its own: the new base shows when the unit's damage is next refreshed
    if (!(script.setBaseDamage.flags & SBD_NO_REFRESH))
        pSource->UpdateDamagePhysical(attType);
    return false;
}

// SCRIPT_COMMAND_SET_LOOT_BLOCK (110): the corpse of
// Thekal or a zealot in the fake death cannot be looted. Player::SendLoot and IsAllowedToLoot ask AI()->CanBeLooted(); CreatureEventAI answers
// !m_lootBlocked, which this sets. Only CreatureEventAI keeps the flag and clears it at Reset, so another AI is refused.
bool Map::ScriptCommand_SetLootBlock(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_LOOT_BLOCK (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    auto* pAI = dynamic_cast<CreatureEventAI*>(pSource->AI());
    if (!pAI)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_LOOT_BLOCK (script id %u) for creature %u, which runs no EventAI, skipping.", script.id, pSource->GetEntry());
        return ShouldAbortScript(script);
    }

    pAI->SetLootBlocked(script.setLootBlock.block != 0);
    // datalong2 SET_LOOT_BLOCK_CLEAR_RECIPIENT (0x1): the corpse also loses its loot recipient, as a C++ JustDied that calls SetLootRecipient(nullptr),
    // so its dynamic flags carry no TAPPED / LOOTABLE for the viewers (a fake-death corpse that was killed by a player)
    if (script.setLootBlock.flags & SET_LOOT_BLOCK_CLEAR_RECIPIENT)
        pSource->SetLootRecipient(nullptr);
    return false;
}

// SCRIPT_COMMAND_SET_DETECTION (112): the stadium spectators use `SetDetectionDistance(1)` and `SetNoCallAssistance(true)`.
// x is the distance in yards; datalong 1 / 0 sets / clears the call-assistance flag, unless datalong2 has SET_DETECTION_KEEP_CALL_ASSISTANCE (0x1).
// datalong2 SET_DETECTION_KEEP_DISTANCE (0x2) leaves the distance; datalong3 1 / 2 / 3 turns the creature's line-of-sight aggro off / on / on without the 3-yard height gate (0 leaves it):
// the Blackwing Lair technicians' MoveInLineOfSight override: a creature that picks no one up by sight and keeps its
// detection distance for everything else that reads it (Feign Death's resist in Aura::HandleFeignDeath, the threat area), its call for help and its answer to one.
bool Map::ScriptCommand_SetDetection(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_DETECTION (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!(script.setDetection.flags & SET_DETECTION_KEEP_DISTANCE))
        pSource->SetDetectionDistance(script.x);
    if (!(script.setDetection.flags & SET_DETECTION_KEEP_CALL_ASSISTANCE))
        pSource->SetNoCallAssistance(script.setDetection.noCallAssistance != 0);
    if (script.setDetection.sightAggro != SET_DETECTION_SIGHT_AGGRO_KEEP)
    {
        pSource->SetNoSightAggro(script.setDetection.sightAggro == SET_DETECTION_SIGHT_AGGRO_OFF);
        pSource->SetSightAggroNoHeight(script.setDetection.sightAggro == SET_DETECTION_SIGHT_AGGRO_NO_HEIGHT);
    }
    if (script.setDetection.callsForHelp != SET_DETECTION_CALLS_KEEP)
        pSource->SetCallsForHelp(script.setDetection.callsForHelp == SET_DETECTION_CALLS_ON);
    return false;
}

// A generic script started after `ms`: every step of it is queued on the map's own schedule at the wait plus its own delay. The schedule
// counts whole seconds (the game clock), so the wait is rounded up to one; steps flagged SF_GENERAL_DELAY_MS use the millisecond schedule.
void Map::AddMapTimer(uint32 ms, uint32 scriptId, ObjectGuid sourceGuid, ObjectGuid targetGuid)
{
    auto const set = sGenericScripts.find(scriptId);
    if (set == sGenericScripts.end())
        return;
    uint32 const wait = (ms + 999) / 1000;
    for (auto const& step : set->second)
        // a step with data_flags 0x200 (SF_GENERAL_DELAY_MS) keeps its delay in ms on the map's millisecond schedule: the timer's wait is exact too
        ScriptCommandStart(step.second, (step.second.raw.data[4] & SF_GENERAL_DELAY_MS) ? ms + step.first : wait + step.first, sourceGuid, targetGuid);
}

// SCRIPT_COMMAND_MAP_TIMER (113): a wait of urand(datalong2, datalong3) ms, kept by the map, after which generic script datalong starts with this step's
// source and target (e.g. the rookery's `urand(30000, 40000)`). A step's own delay is whole seconds, so this has its own list
// (Map::UpdateMapTimers). The source and target are kept as guids and found when the script's steps run: one gone by then is nullptr for the step, as for a queued step.
// Either may be none (an empty guid): the command needs no source or target of its own.
bool Map::ScriptCommand_MapTimer(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    AddMapTimer(urand(script.mapTimer.minMs, script.mapTimer.maxMs), script.mapTimer.scriptId,
                source ? source->GetObjectGuid() : ObjectGuid(), target ? target->GetObjectGuid() : ObjectGuid());
    return false;
}

// SCRIPT_COMMAND_SET_OBJECT_DATA (114): one of the four int32 a world object keeps for rows (WorldObject::m_scriptData), set or added to;
// CONDITION_OBJECT_DATA (71) reads it. The add wraps on overflow, as an int32 does.
// datalong3 2 / 3 store a measurement of the source / the target on the source instead of the row's value: datalong2 0 the unit's health percent in hundredths,
// 1 / 2 / 3 its x / y / z in hundredths (SCRIPT_POSITION_SOURCE_DATA reads the three back). A missing measured object, or health of a non-unit, fails the step.
bool Map::ScriptCommand_SetObjectData(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    if (!source)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_OBJECT_DATA (script id %u) call for a nullptr source, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    uint32 const index = script.setObjectData.index;

    if (script.setObjectData.mode == SET_OBJECT_DATA_MEASURE_SOURCE || script.setObjectData.mode == SET_OBJECT_DATA_MEASURE_TARGET)
    {
        WorldObject* const measured = script.setObjectData.mode == SET_OBJECT_DATA_MEASURE_SOURCE ? source : target;
        if (!measured)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_OBJECT_DATA (script id %u) measures a nullptr %s, skipping.", script.id, script.setObjectData.mode == SET_OBJECT_DATA_MEASURE_SOURCE ? "source" : "target");
            return ShouldAbortScript(script);
        }

        int32 measure = 0;
        switch (script.setObjectData.value)
        {
            case SET_OBJECT_DATA_MEASURE_HEALTH:
            {
                Unit* pUnit = ToUnit(measured);
                if (!pUnit || !pUnit->GetMaxHealth())
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_OBJECT_DATA (script id %u) measures the health of a non-unit or a unit with no maximum (TypeId: %u), skipping.", script.id, measured->GetTypeId());
                    return ShouldAbortScript(script);
                }
                measure = int32(pUnit->GetHealthPercent() * 100.0f + 0.5f);
                break;
            }
            case SET_OBJECT_DATA_MEASURE_X: measure = int32(measured->GetPositionX() * 100.0f); break;
            case SET_OBJECT_DATA_MEASURE_Y: measure = int32(measured->GetPositionY() * 100.0f); break;
            case SET_OBJECT_DATA_MEASURE_Z: measure = int32(measured->GetPositionZ() * 100.0f); break;
            default:
                return ShouldAbortScript(script);
        }

        McmTw::SetScriptData(source, index, measure);
        return false;
    }

    int32 const value = script.setObjectData.mode == SET_OBJECT_DATA_ADD ? int32(uint32(McmTw::GetScriptData(source, index)) + uint32(script.setObjectData.value)) : script.setObjectData.value;
    McmTw::SetScriptData(source, index, value);
    return false;
}

// SCRIPT_COMMAND_SET_EVENT_TIMER (115): sets when one of the source creature's EventAI timer events fires next (CreatureEventAI::SetEventTimer).
// Like SET_EVENT_SPACING (102) it reaches the AI through the source creature; a source without EventAI, or an event id that is not one of its timer events, fails the step.
bool Map::ScriptCommand_SetEventTimer(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);
    CreatureEventAI* pAI = pSource ? dynamic_cast<CreatureEventAI*>(pSource->AI()) : nullptr;

    if (!pAI)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_EVENT_TIMER (script id %u) call for a nullptr source or a creature without EventAI (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // mode 3 turns the timer off: its time is 0 and it is disarmed until a mode 0 or 2 arms it
    if (script.setEventTimer.mode == SET_EVENT_TIMER_DISARM)
    {
        if (!pAI->DisarmEventTimer(script.setEventTimer.eventId))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_EVENT_TIMER (script id %u) disarm for creature %u, which has no timer event %u (EVENT_T_TIMER_IN_COMBAT, EVENT_T_TIMER_OOC or EVENT_T_TIMER_ALIVE), skipping.", script.id, pSource->GetEntry(), script.setEventTimer.eventId);
            return ShouldAbortScript(script);
        }
        return false;
    }

    // mode 1 writes the event's remaining ms into the instance slot datalong2 and mode 2 reads its time from there; both need the map's InstanceData. The loader keeps
    // datalong2 below McmGenericInstanceData::MAX_SLOTS; a module instance script's own slots are its own business.
    uint32 const mode = script.setEventTimer.mode;
    bool const ifDisarmed = (script.setEventTimer.modeFlags & SET_EVENT_TIMER_IF_DISARMED) != 0;
    bool const raise = (script.setEventTimer.modeFlags & SET_EVENT_TIMER_RAISE) != 0;   // mode 0 only (the loader)
    InstanceData* pInst = nullptr;
    if (mode != SET_EVENT_TIMER_SET)
    {
        pInst = GetInstanceData();
        if (!pInst)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_EVENT_TIMER (script id %u) mode %u call for a map without an instance script, skipping.", script.id, mode);
            return ShouldAbortScript(script);
        }
    }

    if (mode == SET_EVENT_TIMER_STORE)
    {
        uint32 remaining = 0;
        bool live = false;
        if (!pAI->GetEventTimer(script.setEventTimer.eventId, remaining, live))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_EVENT_TIMER (script id %u) store for creature %u, which has no timer event %u, skipping.", script.id, pSource->GetEntry(), script.setEventTimer.eventId);
            return ShouldAbortScript(script);
        }
        // a timer that is not running has no time left to keep; nothing is written, so the slot keeps the last good value
        if (!live)
        {
            return ShouldAbortScript(script);
        }
        pInst->SetData(script.setEventTimer.ms, remaining);
        return false;
    }

    // the plain form, ms as it is; the health-scaled form, datalong2 * max(dataint2, health percent) / 100; the random form, urand(datalong2, datalong4); the shrink form, max(datalong2 - n * dataint, dataint2) with n the source's object data at datalong3 - 1 (0 or more)
    uint32 ms = script.setEventTimer.ms;
    if (mode == SET_EVENT_TIMER_ARM)
        ms = pInst->GetData(script.setEventTimer.ms);       // the time kept in the slot
    else if (script.setEventTimer.modeFlags & SET_EVENT_TIMER_HEALTH_SCALED)
    {
        // the float arithmetic of a script that reads `uint32(base * (std::max(floor, GetHealthPercent()) / 100.0f))` (the loader kept dataint2 within 0 to 100)
        ms = uint32(float(script.setEventTimer.ms) * (std::max(float(script.setEventTimer.shrinkFloorMs), pSource->GetHealthPercent()) / 100.0f));
    }
    else if (script.setEventTimer.randomMaxMs)
    {
        // dataint4 0x2, whole seconds, urand(a, b) * IN_MILLISECONDS (the loader checked both bounds)
        if (script.setEventTimer.modeFlags & SET_EVENT_TIMER_WHOLE_SECONDS)
            ms = urand(script.setEventTimer.ms / IN_MILLISECONDS, script.setEventTimer.randomMaxMs / IN_MILLISECONDS) * IN_MILLISECONDS;
        else
            ms = urand(script.setEventTimer.ms, script.setEventTimer.randomMaxMs);
    }
    else if (script.setEventTimer.shrinkIndex)
    {
        int64 const n = std::max<int32>(0, McmTw::GetScriptData(pSource, script.setEventTimer.shrinkIndex - 1));
        int64 const shrunk = int64(script.setEventTimer.ms) - n * int64(script.setEventTimer.shrinkPerStep);
        ms = uint32(std::max<int64>(shrunk, int64(script.setEventTimer.shrinkFloorMs)));
    }

    // the lab scale, as for the drawn timers; the time kept in a slot (ARM) was scaled when it was stored
    if (mode != SET_EVENT_TIMER_ARM)
        ms = McmLabScaled(ms);
    if (!pAI->SetEventTimer(script.setEventTimer.eventId, ms, ifDisarmed, raise))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_EVENT_TIMER (script id %u) for creature %u, which has no timer event %u (EVENT_T_TIMER_IN_COMBAT, EVENT_T_TIMER_OOC or EVENT_T_TIMER_ALIVE), skipping.", script.id, pSource->GetEntry(), script.setEventTimer.eventId);
        return ShouldAbortScript(script);
    }
    return false;
}

// SCRIPT_COMMAND_SET_TARGET_GUID (120): a boss shows a spell's target for a moment (Magmadar's Lava Bomb; Ragnaros's
// look at Majordomo) with `SetInFront(target)` and `SetTargetGuid(target->GetObjectGuid())`. datalong 0x1 leaves out the turn: the target frame changes and no facing does.
// SetInFront changes the orientation only (no packet); the creature's own movement or a later victim pick sends it on.
bool Map::ScriptCommand_SetTargetGuid(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);
    Unit* pTarget = ToUnit(target);

    if (!pSource || !pTarget)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_TARGET_GUID (script id %u) call for a nullptr or non-creature source (TypeId: %u) or a nullptr or non-unit target (TypeId: %u), skipping.",
                      script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!(script.setTargetGuid.flags & SET_TARGET_GUID_ONLY))
        pSource->SetInFront(pTarget);
    pSource->SetTargetGuid(pTarget->GetObjectGuid());
    return false;
}

// SCRIPT_COMMAND_MELEE_SPELL (121): an ancient core hound's `if (IsAttackReady() && CanReachWithMeleeAutoAttack(victim)) { CastSpell(victim, 19319, true); ResetAttackTimer(); }`
// in place of DoMeleeAttackIfReady. The spell and its CF flags are kept by the source's CreatureEventAI (CreatureEventAI::SetMeleeSpell); datalong 0 puts the white hit back.
// Like SET_LOOT_BLOCK (110) it reaches the AI through the source creature; a source without EventAI fails the step.
bool Map::ScriptCommand_MeleeSpell(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MELEE_SPELL (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    auto* pAI = dynamic_cast<CreatureEventAI*>(pSource->AI());
    if (!pAI)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MELEE_SPELL (script id %u) for creature %u, which runs no EventAI, skipping.", script.id, pSource->GetEntry());
        return ShouldAbortScript(script);
    }

    pAI->SetMeleeSpell(script.meleeSpell.spellId, script.meleeSpell.flags);
    return false;
}

// SCRIPT_COMMAND_MELEE_PICKER (122): the melee target picked every update from those in reach. The settings and the pick itself live in the source's
// CreatureEventAI (CreatureEventAI::SetMeleePicker / DoMeleePicker), as SCRIPT_COMMAND_MELEE_SPELL does; a source without EventAI fails the step. datalong 0 turns it off, 2 is the reach-only mode.
bool Map::ScriptCommand_MeleePicker(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MELEE_PICKER (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    auto* pAI = dynamic_cast<CreatureEventAI*>(pSource->AI());
    if (!pAI)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MELEE_PICKER (script id %u) for creature %u, which runs no EventAI, skipping.", script.id, pSource->GetEntry());
        return ShouldAbortScript(script);
    }

    if (script.meleePicker.on)
        pAI->SetMeleePicker(script.meleePicker.percent, script.meleePicker.classMask, script.meleePicker.flags, script.meleePicker.on == 2);
    else
        pAI->ClearMeleePicker();
    return false;
}

// SCRIPT_COMMAND_HEALTH_LINK (124): Molten Core's twins and AQ40's emperors. datalong 1 links the source and the target both ways
// with the flags of datalong2 (Creature::SetHealthLink); a link either already had is dropped first, with the other side of it. datalong 0 drops the source's link and the other side's.
bool Map::ScriptCommand_HealthLink(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_HEALTH_LINK (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!script.healthLink.link)
    {
        McmTw::Unsup_ClearHealthLink(pSource);
        return false;
    }

    Creature* pTarget = ToCreature(target);

    if (!pTarget || pTarget == pSource || pTarget->GetMap() != pSource->GetMap())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_HEALTH_LINK (script id %u) needs a target Creature other than the source on the same map (target TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    McmTw::Unsup_ClearHealthLink(pSource);
    McmTw::Unsup_ClearHealthLink(pTarget);
    McmTw::Unsup_SetHealthLink(pSource, pTarget->GetObjectGuid(), script.healthLink.flags);
    McmTw::Unsup_SetHealthLink(pTarget, pSource->GetObjectGuid(), script.healthLink.flags);
    return false;
}

// SCRIPT_COMMAND_BIND_TO_INSTANCE (130): Skeram's death, `m_creature->GetMap()->BindToInstanceOrRaid(killer, m_creature->GetRespawnTimeEx(), true)`: the images share
// Skeram's entry, so a template flag (CREATURE_FLAG_EXTRA_INSTANCE_BIND) would bind on any kill of the entry; the row binds from the true boss's death only. The killer is passed, but
// Map::BindToInstanceOrRaid uses the Player only for its group (DungeonMap::PermBindAllPlayers binds every player of the map that has no permanent bind, and the group when its leader is in the map),
// so the step uses the step's target when it is a Player, else the target's charmer or owner Player (a pet's kill picks its hunter), else the first Player of the map. A map with no player has nobody to bind: nothing happens (the step does not fail).
bool Map::ScriptCommand_BindToInstance(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource || !pSource->GetMap()->IsDungeon())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_BIND_TO_INSTANCE (script id %u) call for a nullptr or non-creature source (TypeId: %u) or a source not on an instanced map, skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    Player* pPlayer = ToPlayer(target);
    if (!pPlayer)
        if (Unit* pTargetUnit = ToUnit(target))
            pPlayer = pTargetUnit->GetCharmerOrOwnerPlayerOrPlayerItself();    // a pet's kill picks its hunter
    if (!pPlayer)
    {
        for (auto const& ref : GetPlayers())
        {
            pPlayer = ref.getSource();
            if (pPlayer)
                break;
        }
    }

    if (pPlayer)
        pSource->GetMap()->BindToInstanceOrRaid(pPlayer, pSource->GetRespawnTimeEx(), true);
    return false;
}

// SCRIPT_COMMAND_SET_SCALE (125): a creature's object scale (Viscidus's size). The step writes it with Object::SetObjectScale, so the MOD_SCALE auras on the unit (Viscidus's Shrinks, 25893) go on acting on the
// raw field. Mode 2 is `m_initialScale`: the scale Creature::UpdateEntry gave the creature, the guid's object_scaling row if it has one, else the template's scale
// (GetNativeScale; ObjectMgr resolves a template scale of 0 from the display at load). A result below 0.01 is raised to 0.01 (the shipped rows stay above it). The loader holds x to 0.01..10 (mode 0) and -10..10 (mode 1).
// Limit: on a Pet, NATIVE reads the template's scale (Creature::UpdateEntry), not the family scale Pet.cpp gives it; no row uses SET_SCALE on a Pet.
bool Map::ScriptCommand_SetScale(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_SCALE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    float scale;
    switch (script.setScale.mode)
    {
        case SET_SCALE_SET:
            scale = script.x;
            break;
        case SET_SCALE_ADD:
            scale = pSource->GetObjectScale() + script.x;
            break;
        case SET_SCALE_NATIVE:
            scale = pSource->GetObjectScale();
            break;
        default:
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_SCALE (script id %u) has mode %u, skipping.", script.id, script.setScale.mode);
            return ShouldAbortScript(script);
    }

    if (!(scale >= SET_SCALE_MIN))
        scale = SET_SCALE_MIN;
    pSource->SetObjectScale(scale);
    return false;
}

// SCRIPT_COMMAND_CLEAR_TRACKING (126): the clears Skeram's UnisonBlink does before the three blinks: nothing may still hold on to the unit that is about to vanish and reappear.
// Each flag is one call, in this order: 0x1 `ClearTargetIcon()` (every group with a member on the map drops its raid icon on the source; the loop is Unit::ClearGroupTargetIcons, which
// the AI calls too), 0x2 `ClearComboPointHolders()`, 0x4 `InterruptSpellsCastedOnMe(killDelayed)` (datalong2), 0x8 `RemoveAllAttackers()`. The unit's auras are the REMOVE_AURA step's (datalong 0 is RemoveAllAuras).
bool Map::ScriptCommand_ClearTracking(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_CLEAR_TRACKING (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (script.clearTracking.flags & CLEAR_TRACKING_TARGET_ICON)
    {
        // every group with a member on the map drops its raid icon on the source (Unit::ClearGroupTargetIcons of the TW core)
        std::set<Group*> groups;
        for (auto const& ref : GetPlayers())
            if (Player* pPlayer = ref.getSource())
                if (Group* pGroup = pPlayer->GetGroup())
                    if (groups.insert(pGroup).second)
                        pGroup->ClearTargetIcon(pSource->GetObjectGuid());
    }
    if (script.clearTracking.flags & CLEAR_TRACKING_COMBO_POINTS)
        pSource->ClearComboPointHolders();
    if (script.clearTracking.flags & CLEAR_TRACKING_SPELLS_ON_ME)
        pSource->InterruptSpellsCastedOnMe(script.clearTracking.killDelayed != 0);
    if (script.clearTracking.flags & CLEAR_TRACKING_ATTACKERS)
        pSource->RemoveAllAttackers();
    return false;
}

// SCRIPT_COMMAND_SET_COMBAT_GEOMETRY (133): the two numbers a boss sets in Reset. Mode 0 is Vek'lor's caster chase (SetCasterChaseDistance 20 to
// close in, 45 so he does not chase again while the victim is within it): the near distance is the caster chase distance the chase closes in to
// (Unit::GetMinChaseDistance); the far one is Unit::m_casterChaseFar. With a far distance Unit::UpdateCasterChaseHysteresis, called from Unit::Attack (each attack start and victim change), sets the live
// chase distance: far if the victim is within the near distance, near if it is beyond the far one, else unchanged. Mode 1 is Skeram's `SetMeleeZReach(74)`; mode 2 is Sapphiron's `SetMeleeZLimit`.
// The core's chase never backs off from a victim that is too close.
bool Map::ScriptCommand_SetCombatGeometry(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_COMBAT_GEOMETRY (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    switch (script.combatGeometry.mode)
    {
        case COMBAT_GEOMETRY_CASTER_CHASE:
        {
            McmTw::Unsup_SetCasterChaseHysteresis(pSource, script.x, script.y);
            break;
        }
        case COMBAT_GEOMETRY_MELEE_Z_REACH:
        {
            pSource->SetMeleeZReach(script.x > 0.0f ? script.x : float(UNIT_DEFAULT_MELEE_Z_LIMIT));
            break;
        }
        case COMBAT_GEOMETRY_MELEE_Z_LIMIT:
        {
            // Sapphiron's `SetMeleeZLimit(0)` in the air and back to UNIT_DEFAULT_MELEE_Z_LIMIT on landing; x as given, 0 allowed
            pSource->SetMeleeZLimit(script.x);
            break;
        }
        default:
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_COMBAT_GEOMETRY (script id %u) has mode %u, skipping.", script.id, script.combatGeometry.mode);
            return ShouldAbortScript(script);
        }
    }

    return false;
}

// SCRIPT_COMMAND_PICK_FREE_BIT (134): "each of a group gets a different one" -- the three blink spots of Skeram and his images, the twins' permutations of spell orders.
// The pool is a mask in the source's object data (WorldObject::m_scriptData, SET_OBJECT_DATA 114 fills it), a set bit is a free one. The pick is uniform over the free bits: the n-th free bit for n = urand(0, free - 1),
// so a round of picks is a uniform permutation (a draw over all bits that walks on to the next free one favours the bit after a taken one). datalong4 0x1 (PICK_FREE_BIT_DRAW_AND_WALK) is that draw-and-walk on
// purpose, for the Anubisath sentinels (a draw over the bits, then the next free one, wrapping). The bit is cleared in the pool, its number goes to the target's object data.
bool Map::ScriptCommand_PickFreeBit(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    if (!source || !target)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_PICK_FREE_BIT (script id %u) call for a nullptr source or target, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    uint32 const poolIndex = script.pickFreeBit.poolIndex;
    uint32 const targetIndex = script.pickFreeBit.targetIndex;
    uint32 const bits = script.pickFreeBit.bits;

    if (source == target && poolIndex == targetIndex)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_PICK_FREE_BIT (script id %u) has the pool and the result in the same object data slot (%u) of one object, skipping.", script.id, poolIndex);
        return ShouldAbortScript(script);
    }

    uint32 const poolMask = bits >= 32 ? 0xFFFFFFFFu : ((1u << bits) - 1u);
    uint32 const pool = uint32(McmTw::GetScriptData(source, poolIndex));
    uint32 freeCount = 0;
    for (uint32 bit = 0; bit < bits; ++bit)
        if (pool & poolMask & (1u << bit))
            ++freeCount;

    if (!freeCount)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_PICK_FREE_BIT (script id %u): no free bit in the pool (object data %u = 0x%x, %u bits), skipping.", script.id, poolIndex, pool, bits);
        return ShouldAbortScript(script);
    }

    uint32 picked = 0;
    if (script.pickFreeBit.flags & PICK_FREE_BIT_DRAW_AND_WALK)
    {
        // the sentinels' pick, a draw over the bits and then the next free one with wrap (freeCount > 0, so the walk ends)
        picked = urand(0, bits - 1);
        while (!(pool & poolMask & (1u << picked)))
            picked = (picked + 1) % bits;
    }
    else
    {
        uint32 skip = urand(0, freeCount - 1);
        for (uint32 bit = 0; bit < bits; ++bit)
        {
            if (!(pool & poolMask & (1u << bit)))
                continue;
            if (!skip)
            {
                picked = bit;
                break;
            }
            --skip;
        }
    }

    McmTw::SetScriptData(source, poolIndex, int32(pool & ~(1u << picked)));
    McmTw::SetScriptData(target, targetIndex, int32(picked));
    return false;
}

// SCRIPT_COMMAND_LAUNCH (140): the knock-back the Naxxramas bosses build by hand. Mode 0 is Maexxna's web wrap and Spider Web: the launched player
// flies to the anchor in a set time, so the horizontal speed is the 2D distance over the time and the vertical one a base plus a part of the height the anchor lies above. Mode 1 is Thaddius's Magnetic
// Pull (`KnockBackFrom(caster, -speedXY, speedZ)`): the speed is given, the vertical speed grows with the distance over the speed. Both end in Unit::KnockBack(angle, h, v)
// with the angle from the launched unit to the anchor; a player gets the anti-cheat flags first, as Unit::KnockBackFrom sets them.
bool Map::ScriptCommand_Launch(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_LAUNCH (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    float anchorX = script.x;
    float anchorY = script.y;
    float anchorZ = script.z;
    if (script.launch.anchor == LAUNCH_ANCHOR_TARGET)
    {
        if (!target)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_LAUNCH (script id %u) has datalong3 = 0 (the target is the anchor) and no target, skipping.", script.id);
            return ShouldAbortScript(script);
        }
        anchorX = target->GetPositionX();
        anchorY = target->GetPositionY();
        anchorZ = target->GetPositionZ();
    }

    // mode 1 is KnockBackFrom: it returns for a stunned or rooted unit before SetLaunched, so the step does the same; mode 0 is Maexxna's hand-built launch, which has no such check
    if (script.launch.mode == LAUNCH_MODE_SPEED && pSource->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT))
        return false;

    float const angle = pSource->GetAngle(anchorX, anchorY);
    float h;
    float v;
    if (script.launch.mode == LAUNCH_MODE_FLIGHT_TIME)
    {
        // the plain 2D distance (no bounding radii), over the flight time in seconds
        float const dx = anchorX - pSource->GetPositionX();
        float const dy = anchorY - pSource->GetPositionY();
        float const dz = anchorZ - pSource->GetPositionZ();
        h = sqrt(dx * dx + dy * dy) / (float(script.launch.param) / 1000.0f);
        v = float(script.launch.verticalBase) / 10.0f + dz * float(script.launch.verticalScale) / 100.0f;
    }
    else
    {
        h = float(script.launch.param) / 10.0f;
        float const distance = script.launch.anchor == LAUNCH_ANCHOR_TARGET ? pSource->GetDistance(target) : pSource->GetDistance(anchorX, anchorY, anchorZ);
        v = distance / h * float(script.launch.verticalScale) / 100.0f;
    }

    // the anti-cheat must know the launch before the packet goes out (Unit::KnockBackFrom does the same)
    if (Player* pPlayer = pSource->ToPlayer())
    {
        pPlayer->SetLaunched(true);
        McmTw::Unsup_SetXYSpeed(pPlayer, h);
    }

    pSource->KnockBack(angle, h, v);
    return false;
}

// SCRIPT_COMMAND_SET_AURA_STACKS (141): Thaddius's same-charge bonus: each tick counts the players of the same charge near the target, then `AddAura` if the bonus is missing and
// `SetStackAmount(n)` on its holder, or `RemoveAurasDueToSpell` at 0. The count is made by the rows (SET_OBJECT_DATA 114 with a measure) into the source's object data; this step turns the number into the stacks.
// The holder is read by spell (GetSpellAuraHolder), not through effect 0, so a spell whose first effect is not an aura works too.
bool Map::ScriptCommand_SetAuraStacks(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_AURA_STACKS (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    int32 const stacks = McmTw::GetScriptData(pSource, script.setAuraStacks.index);
    if (stacks > 0)
    {
        SpellAuraHolder* pHolder = pSource->GetSpellAuraHolder(script.setAuraStacks.spellId);
        if (!pHolder)
        {
            pSource->AddAura(script.setAuraStacks.spellId);
            pHolder = pSource->GetSpellAuraHolder(script.setAuraStacks.spellId);
        }
        if (pHolder)
            pHolder->SetStackAmount(uint32(std::min(stacks, 255)));   // SetStackAmount does not clamp and the client field is a uint8
    }
    else
        pSource->RemoveAurasDueToSpell(script.setAuraStacks.spellId);

    return false;
}

// SCRIPT_COMMAND_SET_SUMMON_LIMIT (142): Kel'Thuzad's constructor raises his summon limit (`SetCreatureSummonLimit(240)`); WorldObject::SummonCreature refuses an attached
// summon once the summoner has GetCreatureSummonLimit() active ones, and the 98 intro minions take almost all of the default 100. datalong is the limit, 0 puts the config default back. The limit is kept per guid in the
// map (Map::m_mCreatureSummonLimit) and erased when the object leaves it, so a SPAWNED rule that sets it again is enough.
bool Map::ScriptCommand_SetSummonLimit(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    if (!source || !source->FindMap())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_SUMMON_LIMIT (script id %u) call for a nullptr source or one that is not on a map (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    source->SetCreatureSummonLimit(script.setSummonLimit.limit ? script.setSummonLimit.limit : sWorld.getConfig(CONFIG_UINT32_CREATURE_SUMMON_LIMIT));
    return false;
}

// SCRIPT_COMMAND_DYNOBJECT (123): the Rune of Power. Mode 0 is `RemoveDynObject(spell)` (Reset, death, each new rune); mode 1 is the refresh that keeps the runes
// from running out, `GetDynObjects(spell, effectIndex, ...)` for each effect index and `Delay(-2000)` on each object found. DynamicObject::Delay(delaytime) takes delaytime off its life, so a
// negative one adds to it: the row says how many ms to add (dataint) and the command passes the negative. The loop over the effect indexes: an object belongs to one effect index
// (GetEffIndex), so each of the source's objects of the spell is delayed once.
bool Map::ScriptCommand_DynObject(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_DYNOBJECT (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    switch (script.dynObject.mode)
    {
        case DYNOBJECT_REMOVE:
        {
            pSource->RemoveDynObject(script.dynObject.spellId);
            break;
        }
        case DYNOBJECT_LENGTHEN:
        {
            for (uint8 effect = EFFECT_INDEX_0; effect < MAX_EFFECT_INDEX; ++effect)
            {
                std::vector<DynamicObject*> dynamicObjects;
                pSource->GetDynObjects(script.dynObject.spellId, SpellEffectIndex(effect), dynamicObjects);
                for (DynamicObject* pDynamicObject : dynamicObjects)
                    pDynamicObject->Delay(-script.dynObject.lengthenMs);
            }
            break;
        }
    }

    return false;
}

// SCRIPT_COMMAND_SWING_CAST (151): Ebonroc's and Flamegor's Thrash (`!urand(0, 2)` with the attack ready, before DoMeleeAttackIfReady) and Nefarian's Windfury (a roll once a swing went out).
// The spell, its flags, N, the mode flags and the condition are kept by the source's CreatureEventAI (CreatureEventAI::SetSwingCast), which makes the roll in UpdateAI; datalong 0 turns it off.
// Like MELEE_SPELL (121) it reaches the AI through the source creature; a source without EventAI fails the step.
bool Map::ScriptCommand_SwingCast(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SWING_CAST (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? uint32(source->GetTypeId()) : 0u);
        return ShouldAbortScript(script);
    }

    CreatureEventAI* pAI = dynamic_cast<CreatureEventAI*>(pSource->AI());
    if (!pAI)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SWING_CAST (script id %u) for creature %u, which runs no EventAI, skipping.", script.id, pSource->GetEntry());
        return ShouldAbortScript(script);
    }

    pAI->SetSwingCast(script.swingCast.spellId, script.swingCast.castFlags, script.swingCast.chance, script.swingCast.flags, uint32(script.swingCast.conditionId));
    return false;
}

// SCRIPT_COMMAND_RESURRECT_PLAYER (152): `if (corpse && corpse->GetMapId() == 469) { player->ResurrectPlayer(0.5f); player->SpawnCorpseBones(); }`.
// The target is read first, as SEND_WORLD_STATE does. A live player, a missing corpse (when datalong3 names a map) or a corpse on another map fails the step; the loader requires SF 0x08,
// so the failure ends the script and the steps after it (the teleport into the instance) never run.
bool Map::ScriptCommand_ResurrectPlayer(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Player* pPlayer;

    if (!((pPlayer = ToPlayer(target)) || (pPlayer = ToPlayer(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_RESURRECT_PLAYER (script id %u) call for a nullptr or non-player object (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? uint32(source->GetTypeId()) : 0u, target ? uint32(target->GetTypeId()) : 0u);
        return ShouldAbortScript(script);
    }

    if (pPlayer->IsAlive())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_RESURRECT_PLAYER (script id %u) call for player %s who is alive, skipping.", script.id, pPlayer->GetGuidStr().c_str());
        return ShouldAbortScript(script);
    }

    if (script.resurrectPlayer.corpseMapId)
    {
        Corpse* pCorpse = pPlayer->GetCorpse();
        if (!pCorpse || pCorpse->GetMapId() != script.resurrectPlayer.corpseMapId)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_RESURRECT_PLAYER (script id %u) call for player %s whose corpse is %s, skipping.", script.id, pPlayer->GetGuidStr().c_str(), pCorpse ? "on another map" : "missing");
            return ShouldAbortScript(script);
        }
    }

    pPlayer->ResurrectPlayer(float(script.resurrectPlayer.percent) / 100.0f);

    if (script.resurrectPlayer.flags & RESURRECT_SPAWN_BONES)
        pPlayer->SpawnCorpseBones();

    return false;
}

// SCRIPT_COMMAND_THREAT_POOL (153): a creature joins at Aggro and leaves at Reset and death (the Blackwing Lair technicians). The pool itself is the map's (Map::ThreatPoolJoin);
// the creature's AI remembers the id, which makes UpdateAI attack the top of the table (CreatureEventAI::DoThreatPool).
bool Map::ScriptCommand_ThreatPool(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_THREAT_POOL (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? uint32(source->GetTypeId()) : 0u);
        return ShouldAbortScript(script);
    }

    CreatureEventAI* pAI = dynamic_cast<CreatureEventAI*>(pSource->AI());
    if (!pAI)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_THREAT_POOL (script id %u) for creature %u, which runs no EventAI, skipping.", script.id, pSource->GetEntry());
        return ShouldAbortScript(script);
    }

    uint32 const poolId = script.threatPool.poolId;
    uint32 const currentPool = pAI->GetThreatPool();

    if (script.threatPool.action == THREAT_POOL_JOIN)
    {
        if (currentPool == poolId)
            return false;                                   // already a member

        if (currentPool)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_THREAT_POOL (script id %u) join of pool %u for creature %u, which is in pool %u, skipping.", script.id, poolId, pSource->GetEntry(), currentPool);
            return ShouldAbortScript(script);
        }

        pAI->SetThreatPool(poolId);
        ThreatPoolJoin(poolId, pSource);
        return false;
    }

    // leave: a creature that is not in that pool has nothing to leave (its death and a respawn leave on their own)
    if (currentPool == poolId)
    {
        ThreatPoolLeave(poolId, pSource->GetObjectGuid());
        pAI->SetThreatPool(0);
    }
    return false;
}

// SCRIPT_COMMAND_SET_ROOTED (155): Unit::SetRooted on the source, the call the C++ makes (Antnormi's root while the Infinite Hunt's show runs).
bool Map::ScriptCommand_SetRooted(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_ROOTED (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->SetRooted(script.setRooted.rooted != 0);
    return false;
}

// SCRIPT_COMMAND_DELETE_THREAT_LIST (156): Unit::DeleteThreatList on the source, the call a module makes to drop the threat and nothing else (COMBAT_STOP also stops the combat).
bool Map::ScriptCommand_DeleteThreatList(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_DELETE_THREAT_LIST (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->DeleteThreatList();
    return false;
}

// SCRIPT_COMMAND_EXTEND_LEASH (157): Creature::UpdateLeashExtensionTime on the source, the call two creatures make for each other when one is hit (the leash is measured from this time).
bool Map::ScriptCommand_ExtendLeash(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_EXTEND_LEASH (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    pSource->UpdateLeashExtensionTime();
    return false;
}

// SCRIPT_COMMAND_SET_COMBAT_TIMER (158): Unit::SetCombatTimer(datalong) on the step's target, or the source when there is none. A unit out of combat is left alone unless datalong2 is 1, which sets the timer and UNIT_FLAG_IN_COMBAT whether or not it was in combat.
// The timer only means something to a unit that UsesPvPCombatTimer() (a player or a pet): Unit::Update leaves combat on it when the timer is out and the unit has
// nothing hostile on its list. On any other unit the value counts down with no effect.
bool Map::ScriptCommand_SetCombatTimer(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Unit* const pUnit = ToUnit(target ? target : source);

    if (!pUnit)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_COMBAT_TIMER (script id %u) call for a nullptr or non-unit %s (TypeId: %u), skipping.", script.id, target ? "target" : "source", (target ? target : source) ? (target ? target : source)->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // The timer first, the flag after it: the trace line of SetCombatTimer reads the unit's combat state before this step changes it.
    if (script.setCombatTimer.force || pUnit->IsInCombat())
    {
        pUnit->SetCombatTimer(script.setCombatTimer.ms);
        if (script.setCombatTimer.force)
            pUnit->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IN_COMBAT);
    }
    return false;
}

// SCRIPT_COMMAND_SET_CREATURE_STATE (159): sets or clears the creature's own CSTATE_REGEN_HEALTH / CSTATE_REGEN_MANA (datalong the bits, datalong2 0 clear, 1 set).
bool Map::ScriptCommand_SetCreatureState(TwScriptInfo const& script, WorldObject* source, WorldObject* /*target*/)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_CREATURE_STATE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    McmTw::Unsup_SetScriptRegenState(pSource, uint16(script.setCreatureState.stateBits), script.setCreatureState.on != 0);
    return false;
}

// one fenced block per group for the handler bodies of its commands (docs/script-table-groups.md)
// ---- group: A22/A23 (reserved ids) ---- begin
// the handler bodies of the commands 160-165 that must sit beside this file's helpers (a batch's own handlers go in ScriptCommands_<batch>.cpp)
// ---- group: A22/A23 (reserved ids) ---- end

// ---- group: C'Thun (B3xx) ---- begin
// the handler bodies of the commands 166-174 that must sit beside this file's helpers (a batch's own handlers go in ScriptCommands_<batch>.cpp)
// ---- group: C'Thun (B3xx) ---- end

// ---- group: AQ20 (B3xx) ---- begin
// the handler bodies of the commands 175-183 that must sit beside this file's helpers (a batch's own handlers go in ScriptCommands_<batch>.cpp)
// ---- group: AQ20 (B3xx) ---- end

// ---- group: spare1 ---- begin
// the handler bodies of the commands 184-191 that must sit beside this file's helpers (a batch's own handlers go in ScriptCommands_<batch>.cpp)
// ---- group: spare1 ---- end

// ---- group: spare2 ---- begin
// the handler bodies of the commands 192-199 that must sit beside this file's helpers (a batch's own handlers go in ScriptCommands_<batch>.cpp)
// ---- group: spare2 ---- end
