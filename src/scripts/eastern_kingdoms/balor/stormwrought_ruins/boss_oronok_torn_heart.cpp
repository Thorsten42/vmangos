#include "scriptPCH.h"
#include "stormwrought_ruins.h"

struct boss_oronok_torn_heartAI : public ScriptedAI
{
    explicit boss_oronok_torn_heartAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        Reset();
    }

    void Reset() override {}

    void Aggro(Unit* /*pWho*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_ORONOK_AGGRO, m_creature);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_ORONOK_DEATH, m_creature);
    }

    void UpdateAI(uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        UpdateSpellsList(uiDiff);
        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_oronok_torn_heart(Creature* pCreature)
{
    return new boss_oronok_torn_heartAI(pCreature);
}

void AddSC_boss_oronok_torn_heart()
{
    Script* pNewscript;

    pNewscript = new Script;
    pNewscript->Name = "boss_oronok_torn_heart";
    pNewscript->GetAI = &GetAI_boss_oronok_torn_heart;
    pNewscript->RegisterSelf();
}
