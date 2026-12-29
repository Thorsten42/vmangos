#include "scriptPCH.h"
#include "stormwrought_ruins.h"

struct boss_chieftain_stormsongAI : public ScriptedAI
{
    explicit boss_chieftain_stormsongAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        Reset();
    }

    bool m_bDidThreatReset;

    void Reset() override
    {
        m_bDidThreatReset = false;
    }

    void Aggro(Unit* /*pWho*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_STORMSONG_AGGRO, m_creature);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_STORMSONG_DEATH, m_creature);
    }

    void UpdateAI(uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (!m_bDidThreatReset && m_creature->GetHealthPercent() <= 50.0f)
        {
            DoResetThreat();
            m_bDidThreatReset = true;
        }

        UpdateSpellsList(uiDiff);
        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_chieftain_stormsong(Creature* pCreature)
{
    return new boss_chieftain_stormsongAI(pCreature);
}

void AddSC_boss_chieftain_stormsong()
{
    Script* pNewscript;

    pNewscript = new Script;
    pNewscript->Name = "boss_chieftain_stormsong";
    pNewscript->GetAI = &GetAI_boss_chieftain_stormsong;
    pNewscript->RegisterSelf();
}
