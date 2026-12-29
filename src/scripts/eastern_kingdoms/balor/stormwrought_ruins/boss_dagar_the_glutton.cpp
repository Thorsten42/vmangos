#include "scriptPCH.h"
#include "stormwrought_ruins.h"

struct boss_dagar_the_gluttonAI : public ScriptedAI
{
    explicit boss_dagar_the_gluttonAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        Reset();
    }

    void Reset() override {}

    void Aggro(Unit* /*pWho*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_DAGAR_AGGRO, m_creature);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_DAGAR_DEATH, m_creature);
    }

    void UpdateAI(uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        UpdateSpellsList(uiDiff);
        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_dagar_the_glutton(Creature* pCreature)
{
    return new boss_dagar_the_gluttonAI(pCreature);
}

void AddSC_boss_dagar_the_glutton()
{
    Script* pNewscript;

    pNewscript = new Script;
    pNewscript->Name = "boss_dagar_the_glutton";
    pNewscript->GetAI = &GetAI_boss_dagar_the_glutton;
    pNewscript->RegisterSelf();
}
