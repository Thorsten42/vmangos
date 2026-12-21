// SPDX-License-Identifier: GPL-2.0-or-later
// mod-tortoise-db-scripts: the TW condition types that this core does not number the same way (11, 24, 44, 59, 60 and up), registered as MCM conditions
// 1000 + the TW number. The functions are generated from the TW evaluators and validators (tools/gen_conditions.py).
// MCM tier R: the condition evaluators (the rows layer, built only with MCM_ROWS_LAYER).
#include "McmTwDefine.h"
#include "McmProfile.h"
#include "Util.h"
#include "Utilities/Random.h"
#include "McmTwGenericInstance.h"
#include "McmTwCompat.h"
#include "Conditions.h"
#include "Unit.h"
#include "Player.h"
#include "GameEventMgr.h"
#include "LocalClock.h"
#include "SpellAuras.h"
#include "InstanceData.h"
#include "HardcodedEvents.h"
#include "World.h"
#include "BattleGround.h"
#include "CreatureGroups.h"
#include "Group.h"
#include "ScriptObjects.h"
#include "ScriptMgr.h"
#include "ScriptedInstance.h"

#include "Mcm/McmExtensions.h"
#include "McmTwConditionConsts.h"
#include "Log.h"

namespace
{
#include "McmTwConditionsGen.inc"
}

namespace McmTw
{
    void RegisterConditions()
    {
        RegisterGenerated();
    }
}
