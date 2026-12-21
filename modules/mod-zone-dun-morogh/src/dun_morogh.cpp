// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Dun Morogh
 */

#include "scriptPCH.h"

namespace mod_zone_dun_morogh
{


/*######
## npc_narm_faulk
######*/

#define SAY_HEAL    -1000187

struct npc_narm_faulkAI : ScriptedAI
{
    uint32 lifeTimer;
    bool spellHit;

    npc_narm_faulkAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        npc_narm_faulkAI::Reset();
    }

    void Reset() override
    {
        lifeTimer = 120000;
        m_creature->SetUInt32Value(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_DEAD);
        m_creature->SetStandState(UNIT_STAND_STATE_DEAD);
        spellHit = false;
    }

    // The guard and the timer belong to one life: a Narm killed after his rescue thanks the next
    // rescuer again and stands his full time. Reset is not called on a death or on a resurrection.
    void JustDied(Unit* /*killer*/) override
    {
        lifeTimer = 120000;
        spellHit = false;
    }

    void MoveInLineOfSight(Unit *who) override { }

    void UpdateAI(uint32 const diff) override
    {
        if (m_creature->IsStandingUp())
        {
            if (lifeTimer < diff)
                m_creature->AI()->EnterEvadeMode();
            else
                lifeTimer -= diff;
        }
    }

    void SpellHit(SpellCaster* pCaster, SpellEntry const* Spellkind) override
    {
        Unit* pUnitCaster = ToUnit(pCaster);
        if (!pUnitCaster)
            return;

        // The Symbol of Life's own effect has already raised him by the time this runs: the core's
        // resurrection stands him up and clears the dead look, so only the thanks is left to do here.
        if (Spellkind->Id == 8593 && !spellHit)
        {
            DoScriptText(SAY_HEAL, m_creature, pUnitCaster);
            spellHit = true;
        }
    }
};

CreatureAI* GetAI_npc_narm_faulk(Creature* pCreature)
{
    return new npc_narm_faulkAI(pCreature);
}

void AddSC_dun_morogh()
{
    Script* newscript;

    newscript = new Script;
    newscript->Name = "npc_narm_faulk";
    newscript->GetAI = &GetAI_npc_narm_faulk;
    newscript->RegisterSelf();
}

} // namespace mod_zone_dun_morogh
