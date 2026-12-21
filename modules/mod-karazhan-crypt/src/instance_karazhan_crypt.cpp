// SPDX-License-Identifier: GPL-2.0-or-later
#include "scriptPCH.h"
#include <sstream>
#include <string>

namespace mod_karazhan_crypt
{


template <typename Functor>
void DoAfterTime(Player* player, uint32 p_time, Functor&& function)
{
    player->m_Events.AddEvent(new LambdaBasicEvent<Functor>(std::move(function)), player->m_Events.CalculateTime(p_time));
}

struct instance_karazhan_crypt : public ScriptedInstance
{
    explicit instance_karazhan_crypt(Map* p_Map) : ScriptedInstance(p_Map)
    {
        Initialize();
    };

    uint64 hivaxxis_door_guid;
    uint64 alarus_door_guid;

    // DONE once Marrowspike (0) / Alarus (1) died and opened their door; saved, so that after a load
    // the door is not created shut again in its template state (the Tomb would seal Hivaxxis).
    uint32 m_auiEncounter[2];
    std::string strInstData;

    void Initialize() override
    {
        hivaxxis_door_guid = 0;
        alarus_door_guid = 0;
        m_auiEncounter[0] = m_auiEncounter[1] = NOT_STARTED;
    }

    void SaveDoorOpen(uint32 uiIndex)
    {
        if (m_auiEncounter[uiIndex] == DONE)
            return;

        m_auiEncounter[uiIndex] = DONE;

        OUT_SAVE_INST_DATA;

        std::ostringstream saveStream;
        saveStream << m_auiEncounter[0] << " " << m_auiEncounter[1];
        strInstData = saveStream.str();

        SaveToDB();
        OUT_SAVE_INST_DATA_COMPLETE;
    }

    const char* Save() override { return strInstData.c_str(); }

    void Load(const char* chrIn) override
    {
        if (!chrIn)
        {
            OUT_LOAD_INST_DATA_FAIL;
            return;
        }

        OUT_LOAD_INST_DATA(chrIn);

        std::istringstream loadStream(chrIn);
        loadStream >> m_auiEncounter[0] >> m_auiEncounter[1];

        // Only DONE means an open door; anything else (a missing value, another script's store) is shut.
        for (uint32& i : m_auiEncounter)
            if (i != DONE)
                i = NOT_STARTED;

        // Save() returns strInstData: refill it, or a save before the next death would store "" over the loaded one.
        std::ostringstream saveStream;
        saveStream << m_auiEncounter[0] << " " << m_auiEncounter[1];
        strInstData = saveStream.str();

        OUT_LOAD_INST_DATA_COMPLETE;
    }

    void OnObjectCreate(GameObject* pGo) override
    {
        // Load() ran before the grids: a door its boss's death opened stands open again.
        if (pGo->GetEntry() == 177312)
        {
            hivaxxis_door_guid = pGo->GetGUID();
            if (m_auiEncounter[0] == DONE)
                pGo->SetGoState(GO_STATE_ACTIVE);
        }
        if (pGo->GetEntry() == 2006634)
        {
            alarus_door_guid = pGo->GetGUID();
            if (m_auiEncounter[1] == DONE)
                pGo->SetGoState(GO_STATE_ACTIVE);
        }
    }

    void OnCreatureEnterCombat(Creature* pCreature) override
    {
        // The core flags the creature in combat before this hook runs (Creature::OnEnterCombat), so an
        // IsInCombat() test here would never let the zone pull through.
        if (pCreature->IsAlive())
            pCreature->SetInCombatWithZone();

        switch (pCreature->GetEntry())
        {
        case 92935: // Guard Captain Gort
            pCreature->MonsterSay(66105);
            break;
        }        
    }

    void OnCreatureDeath(Creature* boss) override
    {
        switch (boss->GetEntry())
        {
        case 91920:
        {
            SaveDoorOpen(0);
            GameObject* hivaxxis_door = instance->GetGameObject(hivaxxis_door_guid);
            if (hivaxxis_door && hivaxxis_door->GetGoState() !=  GO_STATE_ACTIVE)
            {
                hivaxxis_door->UseDoorOrButton(10800);
                boss->MonsterTextEmote(66108);
                boss->PlayDirectMusic(6762);
            }
            break;
        }
        case 91928:
        {
            SaveDoorOpen(1);
            GameObject* alarus_door = instance->GetGameObject(alarus_door_guid);
            if (alarus_door && alarus_door->GetGoState() != GO_STATE_ACTIVE)
            {
                alarus_door->UseDoorOrButton(10800);
                boss->MonsterSay(66106);
                boss->PlayDirectMusic(6762);
            }
            break;
        }
        case 92935: // Guard Captain Gort
        {
            boss->MonsterSay(66107);
            boss->PlayDirectMusic(6762);
            break;
        }
        }
    }
};

InstanceData* GetInstanceData_instance_karazhan_crypt(Map* p_Map) { return new instance_karazhan_crypt(p_Map); }

struct tomb_batAI : public ScriptedAI
{
    tomb_batAI(Creature* c) : ScriptedAI(c) { Reset(); }

    void Reset() 
    {
        m_creature->SetFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_DEAD | UNIT_DYNFLAG_TAPPED);
        m_creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        m_creature->SetStandState(UNIT_STAND_STATE_DEAD);
    }
    void UpdateAI(const uint32 diff)
    {
        GameObject* bat_event_activated = me->FindNearestGameObject(177301, 30.0f);

        if (bat_event_activated)
        {
            m_creature->RemoveFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_DEAD | UNIT_DYNFLAG_TAPPED);
            m_creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            m_creature->SetStandState(UNIT_STAND_STATE_STAND);

            if (!m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
            {
                if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim()) return;
                DoMeleeAttackIfReady();
            }
        }
    }
    void JustDied(Unit*) override 
    {
        m_creature->SetRespawnTime(1800); // 30 minutes
    }
    void JustRespawned() { Reset(); }
};

CreatureAI* GetAI_tomb_bat(Creature* _Creature) { return new tomb_batAI(_Creature); }

bool GOHello_necrotic_rune(Player* pPlayer, GameObject* pGo)
{
    if (!pPlayer->IsInCombat())
    {
        pGo->UseDoorOrButton(10800);
        pPlayer->HandleEmote(EMOTE_ONESHOT_KNEEL);

        // The Crypt Watcher may be gone (dead, despawned, out of range): then no line, no crash.
        if (Creature* alarus_trigger = pGo->FindNearestCreature(91931, 300.0F))
        {
            switch (pGo->GetEntry())
            {
            case 177302: alarus_trigger->MonsterYell("Those runes hold the remains of heroes of many good deeds, much better than you adventurer types will ever be."); break;
            case 177306: alarus_trigger->MonsterYell("Do my words fall on deaf ears? Or are you just doing this out of spite?"); break;
            case 177308: alarus_trigger->MonsterYell("Is this why you've come here, to defile sacred graves in search of precious baubles?"); break;
            }
        }
    }
    else
    {
        // true: the use is handled, the core's door branch does not open the rune anyway.
        pPlayer->GetSession()->SendNotification("You are in combat.");
        return true;
    }
    return true;
}

struct trigger_summon_alarusAI : public ScriptedAI
{
    trigger_summon_alarusAI(Creature* c) : ScriptedAI(c) { Reset(); }

    void Reset() {}
    void UpdateAI(const uint32 diff)
    {
        GameObject* alarus_spawned = me->FindNearestGameObject(177304, 20.0f);

        if (!alarus_spawned)
        {
            GameObject* necrotic_rune_1 = me->FindNearestGameObject(177302, 300.0f);
            GameObject* necrotic_rune_2 = me->FindNearestGameObject(177305, 300.0f);
            GameObject* necrotic_rune_3 = me->FindNearestGameObject(177306, 300.0f);
            GameObject* necrotic_rune_4 = me->FindNearestGameObject(177307, 300.0f);
            GameObject* necrotic_rune_5 = me->FindNearestGameObject(177308, 300.0f);
            GameObject* necrotic_rune_6 = me->FindNearestGameObject(177309, 300.0f);

            if ((necrotic_rune_1 && necrotic_rune_2 && necrotic_rune_3 && necrotic_rune_4 && necrotic_rune_5 && necrotic_rune_6) &&                
                (necrotic_rune_1->GetGoState() == GO_STATE_ACTIVE) && 
                (necrotic_rune_2->GetGoState() == GO_STATE_ACTIVE) && 
                (necrotic_rune_3->GetGoState() == GO_STATE_ACTIVE) && 
                (necrotic_rune_4->GetGoState() == GO_STATE_ACTIVE) && 
                (necrotic_rune_5->GetGoState() == GO_STATE_ACTIVE) && 
                (necrotic_rune_6->GetGoState() == GO_STATE_ACTIVE))
            {
                Creature* alarus_spawned_npc = me->FindNearestCreature(91928, 100.0f);

                if (!alarus_spawned_npc)
                {
                    Creature* alarus = me->SummonCreature(91928, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation(), TEMPSUMMON_DEAD_DESPAWN, 300 * IN_MILLISECONDS);
                    me->SummonGameObject(177304, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3600, true);

                    if (alarus)
                        alarus->MonsterYell("It seems words alone aren't enough to deter you. Find me, and meet your untimely end!");
                }           
            }
        }
    }
    void JustRespawned() { Reset(); }
};

CreatureAI* GetAI_trigger_summon_alarus(Creature* _Creature) { return new trigger_summon_alarusAI(_Creature); }

struct skeletal_remainsAI : public ScriptedAI
{
    skeletal_remainsAI(Creature* c) : ScriptedAI(c) { Reset(); }

    void Reset()
    {
        m_creature->SetFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_DEAD | UNIT_DYNFLAG_TAPPED);
        m_creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        m_creature->SetStandState(UNIT_STAND_STATE_DEAD);
    }
    void UpdateAI(const uint32 diff)
    {
        GameObject* remains_activated = me->FindNearestGameObject(177311, 30.0f);

        if (remains_activated)
        {
            m_creature->RemoveFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_DEAD | UNIT_DYNFLAG_TAPPED);
            m_creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            m_creature->SetStandState(UNIT_STAND_STATE_STAND);

            if (!m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
            {
                if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim()) return;
                DoMeleeAttackIfReady();
            }
        }
    }
    void JustDied(Unit*) override
    {
        m_creature->SetRespawnTime(1800); // 30 minutes
    }
    void JustRespawned() { Reset(); }
};

CreatureAI* GetAI_skeletal_remains(Creature* _Creature) { return new skeletal_remainsAI(_Creature); }

void AddSC_instance_karazhan_crypt()
{
    Script* newscript;

    newscript = new Script;
    newscript->Name = "instance_karazhan_crypt";
    newscript->GetInstanceData = &GetInstanceData_instance_karazhan_crypt;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "skeletal_remains";
    newscript->GetAI = &GetAI_skeletal_remains;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "trigger_summon_alarus";
    newscript->GetAI = &GetAI_trigger_summon_alarus;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "necrotic_rune";
    newscript->pGOHello = &GOHello_necrotic_rune;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "tomb_bat";
    newscript->GetAI = &GetAI_tomb_bat;
    newscript->RegisterSelf();
}

} // namespace mod_karazhan_crypt
