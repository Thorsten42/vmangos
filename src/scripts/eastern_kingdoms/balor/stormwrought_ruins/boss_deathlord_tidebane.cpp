#include "scriptPCH.h"
#include "stormwrought_ruins.h"

struct boss_deathlord_tidebaneAI : public ScriptedAI
{
    explicit boss_deathlord_tidebaneAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        Reset();
    }

    uint32 m_uiWailOfSoulsTimer;

    void Reset() override
    {
        m_uiWailOfSoulsTimer = urand(23000, 25000);
    }

    void Aggro(Unit* /*pWho*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_TIDEBANE_AGGRO, m_creature);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_TIDEBANE_DEATH, m_creature);
    }

    void UpdateAI(uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_uiWailOfSoulsTimer <= uiDiff)
        {
            if (DoCastSpellIfCan(m_creature, SPELL_WAIL_OF_SOULS) == CAST_OK)
            {
                DoScriptText(SAY_STORMWROUGHT_TIDEBANE_WAIL, m_creature);
                m_uiWailOfSoulsTimer = urand(22000, 30000);
            }
        }
        else
            m_uiWailOfSoulsTimer -= uiDiff;

        UpdateSpellsList(uiDiff);
        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_deathlord_tidebane(Creature* pCreature)
{
    return new boss_deathlord_tidebaneAI(pCreature);
}

void AddSC_boss_deathlord_tidebane()
{
    Script* pNewscript;

    pNewscript = new Script;
    pNewscript->Name = "boss_deathlord_tidebane";
    pNewscript->GetAI = &GetAI_boss_deathlord_tidebane;
    pNewscript->RegisterSelf();
}
