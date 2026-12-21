// SPDX-License-Identifier: GPL-2.0-or-later
// The War Effort's NPC scripts, registered from the module: the core has no copy of them. The event's state, its commands and its world states stay in the core
// (src/scripts/events/war_effort_state.*). The legacy Script + RegisterSelf registers each under
// the script_name the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_event_war_effort
{
    void AddSC_war_effort();
}

void Addmod_event_war_effortScripts()
{
    // conf/mod-event-war-effort.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-event-war-effort.Enable", true))
    {
        sLog.outString("[mod-event-war-effort] disabled by mod-event-war-effort.Enable -- no script registered");
        return;
    }
    mod_event_war_effort::AddSC_war_effort();
    sLog.outString("[mod-event-war-effort] the War Effort's NPC scripts registered from the module");
}
