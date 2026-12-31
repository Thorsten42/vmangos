/* Copyright (C) 2006 - 2011 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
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

#include "scriptPCH.h"
#include "blackwing_lair.h"

enum Firemaw : uint32
{
    SPELL_SHADOW_FLAME  = 22539,
    SPELL_WING_BUFFET   = 23339,
    SPELL_FLAME_BUFFET  = 23341,
    SPELL_THRASH        = 3391,

    // Turtle
    NPC_SHADOWFLAME_JET         = 29476,
    SPELL_SHADOWFLAME_BURST     = 46855, // burns the player who stands on the jet
    SPELL_SHADOWFLAME_EXPLOSION = 46856, // burns the whole raid when nobody does
};

// 29476 - Shadowflame Jet
struct npc_shadowflame_jetAI : public ScriptedAI
{
    explicit npc_shadowflame_jetAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        SetCombatMovement(false);
        Reset();
    }

    uint32 m_uiCheckTimer;

    void Reset() override
    {
        m_uiCheckTimer = 4000;
    }

    void AttackStart(Unit* /*pWho*/) override {}
    void MoveInLineOfSight(Unit* /*pWho*/) override {}

    void UpdateAI(uint32 const uiDiff) override
    {
        if (m_uiCheckTimer > uiDiff)
        {
            m_uiCheckTimer -= uiDiff;
            return;
        }
        m_uiCheckTimer = 4000;

        for (const auto& itr : m_creature->GetMap()->GetPlayers())
        {
            Player* pPlayer = itr.getSource();
            if (pPlayer && pPlayer->IsAlive() && !pPlayer->IsGameMaster() && pPlayer->IsWithinDist3d(m_creature->GetPositionX(), m_creature->GetPositionY(), m_creature->GetPositionZ(), 4.0f))
            {
                m_creature->CastSpell(pPlayer, SPELL_SHADOWFLAME_BURST, true);
                return;
            }
        }

        m_creature->CastSpell(m_creature, SPELL_SHADOWFLAME_EXPLOSION, true);
    }
};

CreatureAI* GetAI_npc_shadowflame_jet(Creature* pCreature)
{
    return new npc_shadowflame_jetAI(pCreature);
}

struct boss_firemawAI : public ScriptedAI
{
    boss_firemawAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        m_pInstance = (ScriptedInstance*)pCreature->GetInstanceData();
        Reset();
    }

    ScriptedInstance* m_pInstance;

    uint32 m_uiShadowFlameTimer;
    uint32 m_uiWingBuffetTimer;
    uint32 m_uiFlameBuffetTimer;
    uint32 m_uiJetsTimer;

    void Reset() override
    {
        m_uiJetsTimer        = 0;
        m_uiShadowFlameTimer = 16000;
        m_uiWingBuffetTimer  = 30000;
        m_uiFlameBuffetTimer = 2000;
    }

    void Aggro(Unit* /*pWho*/) override
    {
        if (m_pInstance)
            m_pInstance->SetData(TYPE_FIREMAW, IN_PROGRESS);

        m_creature->SetInCombatWithZone();
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        if (m_pInstance)
            m_pInstance->SetData(TYPE_FIREMAW, DONE);
    }

    void JustReachedHome() override
    {
        if (m_pInstance)
            m_pInstance->SetData(TYPE_FIREMAW, FAIL);
    }

    void SpellHitTarget(Unit* pCaster, SpellEntry const* pSpell) override
    {
        if (pSpell->Id == SPELL_WING_BUFFET)
        {
            if (!pCaster || pCaster->GetTypeId() != TYPEID_PLAYER)
                return;
            if (m_creature->GetThreatManager().getThreat(pCaster))
                m_creature->GetThreatManager().modifyThreatPercent(pCaster, -50);
        }
    }

    // Turtle: jets of shadowflame that somebody has to stand on
    void SummonJets()
    {
        uint32 const count = std::min<uint32>(3, 1 + m_creature->GetMap()->GetPlayersCountExceptGMs() / 15);
        for (uint32 i = 0; i < count; ++i)
        {
            Unit* pTarget = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, nullptr, SELECT_FLAG_PLAYER);
            if (!pTarget)
                return;

            float x, y, z;
            // somewhere near, but not right under the player
            uint32 tries = 0;
            do
                pTarget->GetRandomPoint(pTarget->GetPositionX(), pTarget->GetPositionY(), pTarget->GetPositionZ(), 15.0f, x, y, z);
            while (pTarget->IsWithinDist3d(x, y, z, 6.0f) && ++tries < 10);

            if (Creature* pJet = m_creature->SummonCreature(NPC_SHADOWFLAME_JET, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 13000))
                pJet->SetFactionTemplateId(m_creature->GetFactionTemplateId());
        }
    }

    void UpdateAI(uint32 const uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        // Shadow Flame Timer
        if (m_uiShadowFlameTimer < uiDiff)
        {
            if (DoCastSpellIfCan(m_creature, SPELL_SHADOW_FLAME) == CAST_OK)
            {
                m_uiShadowFlameTimer = 16000;
                m_uiJetsTimer = 2500; // once the flame is out
            }
        }
        else
            m_uiShadowFlameTimer -= uiDiff;

        // Shadowflame Jets Timer
        if (m_uiJetsTimer)
        {
            if (m_uiJetsTimer <= uiDiff)
            {
                SummonJets();
                m_uiJetsTimer = 0;
            }
            else
                m_uiJetsTimer -= uiDiff;
        }

        // Wing Buffet Timer
        if (m_uiWingBuffetTimer < uiDiff)
        {
            if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_WING_BUFFET) == CAST_OK)
                m_uiWingBuffetTimer = 30000;
        }
        else
            m_uiWingBuffetTimer -= uiDiff;

        // Flame Buffet Timer
        if (m_uiFlameBuffetTimer < uiDiff)
        {
            if (DoCastSpellIfCan(m_creature, SPELL_FLAME_BUFFET) == CAST_OK)
                m_uiFlameBuffetTimer = urand(1800, 3000);
        }
        else
            m_uiFlameBuffetTimer -= uiDiff;

        if (m_creature->IsAttackReady() && m_creature->IsNonMeleeSpellCasted(true))
        {
            if (!urand(0, 2))
            {
                DoCastSpellIfCan(m_creature, SPELL_THRASH);
            }
        }

        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_firemaw(Creature* pCreature)
{
    return new boss_firemawAI(pCreature);
}

void AddSC_boss_firemaw()
{
    Script* newscript;
    newscript = new Script;
    newscript->Name = "boss_firemaw";
    newscript->GetAI = &GetAI_boss_firemaw;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "npc_shadowflame_jet";
    newscript->GetAI = &GetAI_npc_shadowflame_jet;
    newscript->RegisterSelf();
}
