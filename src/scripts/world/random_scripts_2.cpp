// TortoiseWoW: scripts from TortoiseWoW's random_scripts_2.cpp that Turtle's world
// DB assigns and the core lacks (the others are ported elsewhere). Not ported:
// npc_quest_reward_swap (no quest in Turtle's data has the reward swap flag 0x200).

#include "scriptPCH.h"

struct zebrian_the_madAI : public ScriptedAI
{
    zebrian_the_madAI(Creature *c) : ScriptedAI(c)
    {
        Reset();
    }

    void Aggro(Unit *who) override
    {
        m_creature->MonsterYell("Don't touch my Zebra! I found it, ME! You will never get your hands on it.");
    }

    void Reset() override
    {
        m_creature->EnableMoveInLosEvent();
    }

    void JustRespawned() override
    {
        // unused
    }

    void KilledUnit(Unit* victim) override
    {
        m_creature->MonsterYell("Loser!");
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        m_creature->MonsterSay("I knew this day would come...");
    }

    void MoveInLineOfSight(Unit* pWho) override
    {
        if (pWho && pWho->IsPlayer())
        {
            if (Player* player = pWho->ToPlayer())
            {
                if (!player->HasItemCount(18662) && !player->HasAura(8067)) // Heavy Leather Ball and Party Fever
                {
                    player->AddAura(8067);
                    m_creature->CastSpell(player, 23135, true);
                    m_creature->HandleEmoteCommand(EMOTE_ONESHOT_LAUGH);
                    ChatHandler(player).PSendSysMessage("|cffff8040Zebrian the Mad throws you a smelly ball. And laughs at you.|r");
                }
            }
        }
    }

    void UpdateAI(const uint32 diff) override
    {
        //Return since we have no target
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        DoMeleeAttackIfReady();
    }

};

CreatureAI* GetAI_zebrian_the_mad(Creature *_Creature)
{
    return new zebrian_the_madAI(_Creature);
}

struct npc_duke_dreadmooreAI : public ScriptedAI
{
    npc_duke_dreadmooreAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        Reset();
    }

    void Reset() override
    {
        m_creature->SetHealthPercent(20.1f);
    }

    void EnterCombat(Unit* pVictim) override
    {
        DoScriptText(30237, m_creature);
    }

    void JustDied(Unit* pKiller) override
    {
        DoScriptText(30238, m_creature);
    }
};

CreatureAI* GetAI_npc_duke_dreadmoore(Creature* pCreature)
{
    return new npc_duke_dreadmooreAI(pCreature);
}

void AddSC_random_scripts_2()
{
    Script* newscript;

    newscript = new Script;
    newscript->Name = "zebrian_the_mad";
    newscript->GetAI = &GetAI_zebrian_the_mad;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "npc_duke_dreadmoore";
    newscript->GetAI = &GetAI_npc_duke_dreadmoore;
    newscript->RegisterSelf();
}
