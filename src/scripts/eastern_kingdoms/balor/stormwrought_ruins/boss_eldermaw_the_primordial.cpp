#include "scriptPCH.h"
#include "stormwrought_ruins.h"

struct boss_eldermaw_the_primordialAI : public ScriptedAI
{
    explicit boss_eldermaw_the_primordialAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        Reset();
    }

    bool m_bCalledPrimordial;

    void Reset() override
    {
        m_bCalledPrimordial = false;
    }

    void JustSummoned(Creature* pSummoned) override
    {
        if (Unit* pVictim = m_creature->GetVictim())
            pSummoned->AI()->AttackStart(pVictim);
    }

    void UpdateAI(uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (!m_bCalledPrimordial && m_creature->GetHealthPercent() <= 50.0f)
        {
            m_bCalledPrimordial = true;
            DoCastSpellIfCan(m_creature, SPELL_CALL_OF_THE_PRIMORDIAL, CF_TRIGGERED);
            DoCastSpellIfCan(m_creature, SPELL_PRIMORDIAL_REGENERATION, CF_TRIGGERED);
        }

        UpdateSpellsList(uiDiff);
        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_eldermaw_the_primordial(Creature* pCreature)
{
    return new boss_eldermaw_the_primordialAI(pCreature);
}

void AddSC_boss_eldermaw_the_primordial()
{
    Script* pNewscript;

    pNewscript = new Script;
    pNewscript->Name = "boss_eldermaw_the_primordial";
    pNewscript->GetAI = &GetAI_boss_eldermaw_the_primordial;
    pNewscript->RegisterSelf();
}
