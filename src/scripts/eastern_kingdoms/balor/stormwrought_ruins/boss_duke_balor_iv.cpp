#include "scriptPCH.h"
#include "stormwrought_ruins.h"

struct boss_duke_balor_ivAI : public ScriptedAI
{
    explicit boss_duke_balor_ivAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        Reset();
    }

    void Reset() override {}

    void Aggro(Unit* /*pWho*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_DUKE_BALOR_AGGRO, m_creature);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_DUKE_BALOR_DEATH, m_creature);
    }

    void UpdateAI(uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        UpdateSpellsList(uiDiff);
        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_duke_balor_iv(Creature* pCreature)
{
    return new boss_duke_balor_ivAI(pCreature);
}

void AddSC_boss_duke_balor_iv()
{
    Script* pNewscript;

    pNewscript = new Script;
    pNewscript->Name = "boss_duke_balor_iv";
    pNewscript->GetAI = &GetAI_boss_duke_balor_iv;
    pNewscript->RegisterSelf();
}
