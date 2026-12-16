/*
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
 * Copyright (C) 2009-2011 MaNGOSZero <https://github.com/mangos/zero>
 * Copyright (C) 2011-2016 Nostalrius <https://nostalrius.org>
 * Copyright (C) 2016-2017 Elysium Project <https://github.com/elysium-project>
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
// MCM: the rows' instance store (McmGenericInstanceData). Built in every profile: the class is part of the ABI (the vtable), the
// bodies are the same everywhere.
#include "McmTwDefine.h"
#include "McmTwScriptInfo.h"
#include "McmTwScripts.h"
#include "McmTwCore.h"
#include "InstanceData.h"
#include "Database/DatabaseEnv.h"
#include "Map.h"
#include "McmTwGenericInstance.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"

#include <sstream>

bool McmGenericInstanceData::IsSaveOnDone(uint32 slot) const
{
    if (auto const* described = sMcmTw.GetInstanceDataSlots(instance->GetId()))
    {
        auto const itr = described->find(slot);
        return itr != described->end() && (itr->second.flags & INSTANCE_SLOT_SAVE_ON_DONE);
    }
    return false;
}

void McmGenericInstanceData::Load(char const* data)
{
    m_slots.clear();
    m_shadow.clear();
    if (!data)
        return;
    std::istringstream in(data);
    uint32 value;
    while (m_slots.size() < MAX_SLOTS && (in >> value))
        m_slots.push_back(value);

    // a save-on-done slot's saved value is its shadow, and the slot starts from it
    m_shadow = m_slots;
    for (size_t i = 0; i < m_shadow.size(); ++i)
        if (!IsSaveOnDone(uint32(i)))
            m_shadow[i] = 0;

    // An encounter the instance closed on is not going on when it opens again: a slot
    // `instance_data_slot` says so goes from 1 (IN_PROGRESS) back to 0, as the scripts' Load do.
    // A transient slot counts what the instance does not keep -- its summons, the objects used --
    // and starts again from 0 with them.
    if (auto const* described = sMcmTw.GetInstanceDataSlots(instance->GetId()))
        for (auto const& slot : *described)
            if (slot.first < m_slots.size() && ((slot.second.flags & INSTANCE_SLOT_TRANSIENT) ||
                ((slot.second.flags & INSTANCE_SLOT_RESET_IN_PROGRESS) && m_slots[slot.first] == 1)))
            {
                m_slots[slot.first] = 0;
                m_shadow[slot.first] = 0;
            }
}

bool McmGenericInstanceData::IsEncounterInProgress() const
{
    if (auto const* described = sMcmTw.GetInstanceDataSlots(instance->GetId()))
        for (auto const& slot : *described)
            if ((slot.second.flags & INSTANCE_SLOT_ENCOUNTER) && slot.first < m_slots.size() &&
                (m_slots[slot.first] == 1 || ((slot.second.flags & INSTANCE_SLOT_ENCOUNTER_SPECIAL) && m_slots[slot.first] == 4)))
                return true;
    return false;
}

char const* McmGenericInstanceData::Save()
{
    std::ostringstream out;
    for (size_t i = 0; i < m_slots.size(); ++i)
    {
        // a save-on-done slot saves what it held at the last DONE, the others as they are
        uint32 value = m_slots[i];
        if (IsSaveOnDone(uint32(i)))
            value = i < m_shadow.size() ? m_shadow[i] : 0;
        out << (i ? " " : "") << value;
    }
    // the mark ends the typed part -- slot k is type k -- so a C++ script reads this string
    // by type (LoadSaveDataByType). Load above needs no change: `in >> value` stops at the mark.
    out << (m_slots.empty() ? "" : " ") << INSTANCE_SAVE_TYPED_MARK;
    m_saved = out.str();
    return m_saved.c_str();
}

uint32 McmGenericInstanceData::GetData(uint32 slot)
{
    return slot < m_slots.size() ? m_slots[slot] : 0;
}

void McmGenericInstanceData::SetData(uint32 slot, uint32 value)
{
    if (slot >= MAX_SLOTS)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "McmGenericInstanceData (map %u): slot %u is past the %u there are, not written.", instance->GetId(), slot, MAX_SLOTS);
        return;
    }
    if (slot >= m_slots.size())
        m_slots.resize(slot + 1, 0);
    else if (m_slots[slot] == value && !(value == DONE && IsSaveOnDone(slot)))
        return;                         // a rule writing its value again and again (a timer's) saves nothing new; but not a DONE written to a save-on-done slot, which snapshots and saves every time, as the C++'s SetData(DONE) does
    m_slots[slot] = value;

    // a 3 (DONE) written to a save-on-done slot takes the shadow copy of all of them; a write of
    // anything else to one changes nothing that is saved.
    if (IsSaveOnDone(slot))
    {
        if (value != DONE)
            return;
        m_shadow.resize(m_slots.size(), 0);
        for (size_t i = 0; i < m_slots.size(); ++i)
            if (IsSaveOnDone(uint32(i)))
                m_shadow[i] = m_slots[i];
    }

    // Saved as written: an instance unloading does not save (Map's destructor), and a store written
    // by rows is written rarely.
    SaveToDB();
}

// the ZoneScript hooks as rows. A map with no instance_hook_script rows costs one empty test each.
void McmGenericInstanceData::OnCreatureCreate(Creature* creature)
{
    sMcmTw.StartInstanceHookScripts(instance, McmTwScripts::INSTANCE_HOOK_CREATURE_CREATE, creature->GetEntry(), creature, creature);
}

void McmGenericInstanceData::OnCreatureDeath(Creature* creature)
{
    OnCreatureKilled(creature, nullptr);
}

void McmGenericInstanceData::OnCreatureKilled(Creature* creature, Unit* killer)
{
    sMcmTw.StartInstanceHookScripts(instance, McmTwScripts::INSTANCE_HOOK_CREATURE_DEATH, creature->GetEntry(), creature, killer ? killer : creature);
}

void McmGenericInstanceData::CustomSpellCasted(uint32 spellId, Unit* caster, Unit* target)
{
    if (caster)                                             // the source of the rows' steps
        sMcmTw.StartInstanceHookScripts(instance, McmTwScripts::INSTANCE_HOOK_SPELL_CAST, spellId, caster, target);
}

// instance_hook_script event 3, entry 0
void McmGenericInstanceData::OnPlayerDeath(Player* player)
{
    if (player)
        sMcmTw.StartInstanceHookScripts(instance, McmTwScripts::INSTANCE_HOOK_PLAYER_DEATH, 0, player, player);
}

// instance_hook_script event 4: called from GameObject::AddToWorld, so the object is on the map when its rows' steps run
void McmGenericInstanceData::OnGameObjectCreate(GameObject* go)
{
    sMcmTw.StartInstanceHookScripts(instance, McmTwScripts::INSTANCE_HOOK_GAMEOBJECT_CREATE, go->GetEntry(), go, go);
}

// instance_hook_script event 5: the lab's .lab instance done, the rows a dungeon's real kill would have run besides the slot
bool McmGenericInstanceData::OnMcmHook(uint32 hookId, void* args)
{
    McmLabEncounterArgs* const a = static_cast<McmLabEncounterArgs*>(args);
    if (!a || a->size < sizeof(McmLabEncounterArgs))
        return false;
    if (hookId == MCM_HOOK_LAB_ENCOUNTER_OFFERED)
    {
        a->offered = sMcmTw.HasInstanceHookScripts(instance->GetId(), McmTwScripts::INSTANCE_HOOK_LAB_ENCOUNTER_DONE, a->type);
        return true;
    }
    if (hookId == MCM_HOOK_LAB_ENCOUNTER_DONE)
    {
        // the game master that typed the command is the source of the rows' steps
        if (a->gm)
            sMcmTw.StartInstanceHookScripts(instance, McmTwScripts::INSTANCE_HOOK_LAB_ENCOUNTER_DONE, a->type, a->gm, a->gm);
        return true;
    }
    return false;
}
