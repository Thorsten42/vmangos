/*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation; either version 2 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software
* Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

// Script command 160 (docs/script-table-groups.md).

#include "McmTwDefine.h"
#include "McmTwScriptInfo.h"
#include "Map.h"
#include "ScriptMgr.h"
#include "Unit.h"
#include "McmSeams.h"

// Script commands should return false by default.
// If they return true the rest of the script is aborted.

namespace
{
    bool AttackStateStepFailed(const TwScriptInfo& script)
    {
        // the step failed, whether or not it aborts the script (Map::ScriptsProcess reads this after the command)
        MCM_SEAM_STEP_FAILED();
        return (script.raw.data[4] & SF_GENERAL_ABORT_ON_FAILURE) != 0;
    }
}

// SCRIPT_COMMAND_ATTACK_STATE_UPDATE (160): the attacker state update packet from the source to the target, with no damage dealt and no state changed.
bool Map::ScriptCommand_AttackStateUpdate(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pAttacker = ToUnit(source);
    if (!pAttacker)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ATTACK_STATE_UPDATE (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return AttackStateStepFailed(script);
    }

    Unit* pVictim = ToUnit(target);
    if (!pVictim)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ATTACK_STATE_UPDATE (script id %u) call for a nullptr or non-unit target (TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
        return AttackStateStepFailed(script);
    }

    // (hitInfo, victim, swing type 0, school mask, damage, absorb, resist, victim state, blocked)
    pAttacker->SendAttackStateUpdate(script.attackStateUpdate.hitInfo, pVictim, SPELL_SCHOOL_MASK_NORMAL, uint32(script.attackStateUpdate.damage), 0, 0,
        VictimState(script.attackStateUpdate.victimState), 0);
    return false;
}
