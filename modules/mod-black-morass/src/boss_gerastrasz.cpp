/*
 * Copyright (C) 2021-2022 Nolin (nolin.nolin.nolin.nolin@gmail.org)
 *
 * This is private software and may not be shared under any circumstances,
 * absent permission of Nolin.
 */

#include "scriptPCH.h"
#include "black_morass.h"
#include "boss_gerastrasz.hpp"

namespace mod_black_morass
{



class boss_gerastraszAI : public ScriptedAI
{
public:
    explicit boss_gerastraszAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        m_pInstance = static_cast<instance_black_morass*>(pCreature->GetInstanceData());
        boss_gerastraszAI::Reset();
    }

private:

    bool m_bFirstEchoSummoned{};
    bool m_bSecondEchoSummoned{};
    bool m_bThirdEchoSummoned{};

    uint32 m_uiRainOfFire_Timer{};
    uint32 m_uiCleave_Timer{};
    uint32 m_uiBloodFunnel_Timer{};

    ObjectGuid m_guidCurrentEcho{};

    instance_black_morass* m_pInstance{};

public:
    void Reset() override
    {
        m_bFirstEchoSummoned = false;
        m_bSecondEchoSummoned = false;
        m_bThirdEchoSummoned = false;

        m_uiRainOfFire_Timer = urand(10000, 12000);
        m_uiCleave_Timer = urand(3000, 6000);
        m_uiBloodFunnel_Timer = 20000;

        // the echo's guid outlives Reset: ScriptedAI::EnterEvadeMode calls Reset before he runs home, and
        // JustReachedHome needs the guid to despawn the echo (rows 5008002 despawn it at home).
        // Cleared at home, at its death and after the ignite.
    }

    void Aggro(Unit* /*pWho*/) override
    {
        if (!m_pInstance)
            return;

        m_creature->MonsterYell("Who dares disrupt our majestic plan? The master won't like this.");

        m_creature->SetInCombatWithZone();
    }

    void JustReachedHome() override
    {
        if (!m_pInstance)
            return;
        
        if (Creature* pEcho{ GetLivingEcho() })
        {
            pEcho->DisappearAndDie();
        }

        m_guidCurrentEcho.Clear();

        m_creature->MonsterSay("Already? So soon...");
    }

    // the echo alive, or none: a dead or despawned echo's guid must not count, or every later
    // threshold would take the ignite branch.
    Creature* GetLivingEcho() const
    {
        if (m_guidCurrentEcho.IsEmpty())
            return nullptr;

        Creature* pEcho{ m_creature->GetMap()->GetCreature(m_guidCurrentEcho) };
        return pEcho && pEcho->IsAlive() ? pEcho : nullptr;
    }

    // True once the echo is set alight; its guid is cleared then.
    bool IgniteEcho(Creature* pEcho)
    {
        if (DoCastSpellIfCan(m_creature, SPELL_FIRE_NOVA) != CAST_OK)
            return false;

        m_creature->MonsterYell("BAH! USELESS MINION!");
        m_creature->MonsterTextEmote("Commander Gerastrasz ignites his own echo.");
        m_creature->DealDamage(pEcho, pEcho->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);

        m_guidCurrentEcho.Clear();
        return true;
    }

    // An echo the players kill frees the slot for the next threshold's echo.
    void SummonedCreatureJustDied(Creature* pSummoned) override
    {
        if (pSummoned && pSummoned->GetObjectGuid() == m_guidCurrentEcho)
            m_guidCurrentEcho.Clear();
    }

    void SummonEcho()
    {
        if (Unit* pTarget{ m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0) })
        {
            m_creature->MonsterYell("I am eternal!");

            // the echo goes for the attacker it is summoned at (rows 269025: attack target 0, the random
            // hostile it stands on); its own threat list is empty at summon.
            if (Creature* pSummoned{ m_creature->SummonCreature(NPC_ECHO_OF_GERASTRASZ, pTarget->GetPositionX(), pTarget->GetPositionY(), pTarget->GetPositionZ(), pTarget->GetOrientation(), TEMPSUMMON_CORPSE_DESPAWN) })
            {
                if (pSummoned->AI())
                    pSummoned->AI()->AttackStart(pTarget);
            }
        }
    }

    void JustSummoned(Creature* pSummoned) override
    {
        if (pSummoned)
        {
            pSummoned->CastSpell(pSummoned, SPELL_TWIN_TELEPORT_VISUAL, false);
            pSummoned->MonsterTextEmote("Echo of Gerastrasz prepares to sacrifice himself and heal the Commander.");

            m_guidCurrentEcho = pSummoned->GetObjectGuid();

            m_uiBloodFunnel_Timer = 20000;
        }
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_creature->HealthBelowPct(75) && !m_bFirstEchoSummoned)
        {
            // Once per threshold: the living echo set alight, or a new one.
            if (Creature* pEcho{ GetLivingEcho() })
            {
                if (IgniteEcho(pEcho))
                    m_bFirstEchoSummoned = true;
            }
            else
            {
                SummonEcho();
                m_bFirstEchoSummoned = true;
            }
        }

        if (m_creature->HealthBelowPct(50) && !m_bSecondEchoSummoned)
        {
            // Once per threshold: the living echo set alight, or a new one.
            if (Creature* pEcho{ GetLivingEcho() })
            {
                if (IgniteEcho(pEcho))
                    m_bSecondEchoSummoned = true;
            }
            else
            {
                SummonEcho();
                m_bSecondEchoSummoned = true;
            }
        }

        if (m_creature->HealthBelowPct(25) && !m_bThirdEchoSummoned)
        {
            // Once per threshold: the living echo set alight, or a new one.
            if (Creature* pEcho{ GetLivingEcho() })
            {
                if (IgniteEcho(pEcho))
                    m_bThirdEchoSummoned = true;
            }
            else
            {
                SummonEcho();
                m_bThirdEchoSummoned = true;
            }
        }

        if (m_guidCurrentEcho)
        {
            if (m_uiBloodFunnel_Timer < uiDiff)
            {
                if (Creature* pEcho{ GetLivingEcho() })
                {
                    pEcho->AddUnitState(UNIT_STAT_ROOT);
                    pEcho->MonsterTextEmote("Echo of Gerastrasz begins to heal the Commander.");
                    pEcho->CastSpell(m_creature, SPELL_BLOOD_FUNNEL, false);

                    m_uiBloodFunnel_Timer = 10350;
                }
            }
            else
            {
                m_uiBloodFunnel_Timer -= uiDiff;
            }
        }

        if (m_uiRainOfFire_Timer < uiDiff)
        {
            // interrupt only when Rain of Fire goes off (CF_INTERRUPT_PREVIOUS, rows 5008006); a bare
            // InterruptNonMeleeSpells would cut Cleave and Fire Nova on every failed attempt.
            if (DoCastSpellIfCan(m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0), SPELL_RAIN_OF_FIRE, CF_INTERRUPT_PREVIOUS) == CAST_OK)
            {
                m_creature->MonsterYell("The sky will fall upon you, mortals!");
                m_uiRainOfFire_Timer = urand(16000, 24000);
            }
        }
        else
        {
            m_uiRainOfFire_Timer -= uiDiff;
        }

        if (m_uiCleave_Timer < uiDiff)
        {
            if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_CLEAVE) == CAST_OK)
            {
                m_uiCleave_Timer = urand(6000, 8000);
            }
        }
        else
        {
            m_uiCleave_Timer -= uiDiff;
        }

        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_gerastrasz(Creature* pCreature)
{
    return new boss_gerastraszAI(pCreature);
}

void AddSC_boss_gerastrasz()
{
    Script* pNewscript{ new Script };
    pNewscript->Name = "boss_gerastrasz";
    pNewscript->GetAI = &GetAI_boss_gerastrasz;
    pNewscript->RegisterSelf();
}

} // namespace mod_black_morass
