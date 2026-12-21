// SPDX-License-Identifier: GPL-2.0-or-later
// Zulfarrak's scripts, registered from the module: the core has no copy of them (a later step moved the tablet, the ward and the header in).
// The legacy Script + RegisterSelf registers each under the script_name the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_zulfarrak
{
    void AddSC_zulfarrak();
    void AddSC_instance_zulfarrak();
    void AddSC_farraki_arena();
    void AddSC_zulfarrak_tablet_ward();
}

void Addmod_zulfarrakScripts()
{
    // conf/mod-zulfarrak.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-zulfarrak.Enable", true))
    {
        sLog.outString("[mod-zulfarrak] disabled by mod-zulfarrak.Enable -- no script registered");
        return;
    }
    mod_zulfarrak::AddSC_zulfarrak();
    mod_zulfarrak::AddSC_instance_zulfarrak();
    mod_zulfarrak::AddSC_farraki_arena();
    mod_zulfarrak::AddSC_zulfarrak_tablet_ward();
    sLog.outString("[mod-zulfarrak] Zulfarrak's scripts registered from the module");
}
