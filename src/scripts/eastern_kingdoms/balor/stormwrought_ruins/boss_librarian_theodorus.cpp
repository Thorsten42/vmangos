#include "scriptPCH.h"
#include "stormwrought_ruins.h"

struct boss_librarian_theodorusAI : public ScriptedAI
{
    explicit boss_librarian_theodorusAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        Reset();
    }

    bool m_bSummonedElemental;

    void Reset() override
    {
        m_bSummonedElemental = false;
    }

    void Aggro(Unit* /*pWho*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_THEODORUS_AGGRO, m_creature);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_THEODORUS_DEATH, m_creature);
    }

    void UpdateAI(uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (!m_bSummonedElemental && m_creature->GetHealthPercent() <= 50.0f)
        {
            if (DoCastSpellIfCan(m_creature, SPELL_SUMMON_THEODORUS_ELEMENTAL) == CAST_OK)
            {
                DoScriptText(SAY_STORMWROUGHT_THEODORUS_ELEMENTAL, m_creature);
                m_bSummonedElemental = true;
            }
        }

        UpdateSpellsList(uiDiff);
        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_librarian_theodorus(Creature* pCreature)
{
    return new boss_librarian_theodorusAI(pCreature);
}

void AddSC_boss_librarian_theodorus()
{
    Script* pNewscript;

    pNewscript = new Script;
    pNewscript->Name = "boss_librarian_theodorus";
    pNewscript->GetAI = &GetAI_boss_librarian_theodorus;
    pNewscript->RegisterSelf();
}
