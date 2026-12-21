// SPDX-License-Identifier: GPL-2.0-or-later
// MCM: shared declarations of the script command files (tier S in McmScriptCommandsCore.cpp, tier R in ScriptCommands*.cpp)
#ifndef MANGOS_MCM_SCRIPTCOMMON_H
#define MANGOS_MCM_SCRIPTCOMMON_H

#include <atomic>
#include "Map.h"
#include "McmTwScriptInfo.h"
#include "Spells/Spell.h"
#include "McmTwCore.h"
#include "McmTwUnsupported.h"
#include "McmTwGenericInstance.h"
#include "Util.h"
#include "Group/Group.h"
#include "World.h"
#include "McmTwCompat.h"
#include "ObjectMgr.h"
#include "McmTwScripts.h"
#include "Spells/Spell.h"
#include "McmSeams.h"
#include "ScriptMgr.h"
#include "GridSearchers.h"
#include "InstanceData.h"
#include "CreatureEventAI.h"
#include "CreatureAIImpl.h"
#include "NullCreatureAI.h"
#include "GameEventMgr.h"
#include "DynamicObject.h"   // SCRIPT_COMMAND_DYNOBJECT
#include "Corpse.h"          // SCRIPT_COMMAND_RESURRECT_PLAYER reads the corpse's map
#include "Chat.h"            // TALK chat type 9 sends a system message through ChatHandler
#include <algorithm>         // std::find
#include "CreatureGroups.h" 
#include "LootMgr.h"           // RollReferenceLootItem
#include "Spell.h"            // CAST_SPELL mode 3 builds its Spell itself
#include "MoveMapSharedDefines.h"   // NAV_GROUND (TEMP_SUMMON 0x100)
#include "World.h"            // GuidObjectScaling.h calls sWorld

// Script commands should return false by default.
// If they return true the rest of the script is aborted.
inline bool ShouldAbortScript(const TwScriptInfo& script)
{
    // the step failed, whether or not it aborts the script (Map::ScriptsProcess reads this after the command)
    MCM_SEAM_STEP_FAILED();
    return (script.raw.data[4] & SF_GENERAL_ABORT_ON_FAILURE) != 0;
}

// Where a step puts something, by its eScriptPosition (tier S: defined in McmScriptCommandsCore.cpp)
bool McmResolveScriptPosition(uint32 type, TwScriptInfo const& script, WorldObject* source, WorldObject* target, float& x, float& y, float& z, float& o);
// The script id a start command runs, by its choice flags (tier S)
uint32 McmChooseScriptIdToStart(TwScriptInfo const& script);

#endif
