#include "scriptPCH.h"
#include "stormwrought_ruins.h"

struct boss_subjugator_halthas_shadecrestAI : public ScriptedAI
{
    explicit boss_subjugator_halthas_shadecrestAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        Reset();
    }

    uint32 m_uiDominateMindTimer;

    void Reset() override
    {
        m_uiDominateMindTimer = urand(10000, 11000);
    }

    void Aggro(Unit* /*pWho*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_HALTHAS_AGGRO, m_creature);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        DoScriptText(SAY_STORMWROUGHT_HALTHAS_DEATH, m_creature);
    }

    void UpdateAI(uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_uiDominateMindTimer <= uiDiff)
        {
            // never the one he is fighting
            Unit* pTarget = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 1, SPELL_DOMINATE_MIND, SELECT_FLAG_PLAYER | SELECT_FLAG_IN_LOS);
            if (pTarget && DoCastSpellIfCan(pTarget, SPELL_DOMINATE_MIND) == CAST_OK)
            {
                DoScriptText(SAY_STORMWROUGHT_HALTHAS_DOMINATE, m_creature);
                m_uiDominateMindTimer = urand(14000, 16000);
            }
        }
        else
            m_uiDominateMindTimer -= uiDiff;

        UpdateSpellsList(uiDiff);
        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_subjugator_halthas_shadecrest(Creature* pCreature)
{
    return new boss_subjugator_halthas_shadecrestAI(pCreature);
}

void AddSC_boss_subjugator_halthas_shadecrest()
{
    Script* pNewscript;

    pNewscript = new Script;
    pNewscript->Name = "boss_subjugator_halthas_shadecrest";
    pNewscript->GetAI = &GetAI_boss_subjugator_halthas_shadecrest;
    pNewscript->RegisterSelf();
}
