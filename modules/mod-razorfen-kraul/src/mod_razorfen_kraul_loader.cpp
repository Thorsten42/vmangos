// SPDX-License-Identifier: GPL-2.0-or-later
// Razorfen Kraul's scripts, registered from the module: the core has no copy of them (a later step moved Willix and the gopher in).
// The legacy Script + RegisterSelf registers each under the script_name the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_razorfen_kraul
{
    void AddSC_instance_razorfen_kraul();
    void AddSC_razorfen_kraul();
    void AddSC_razorfen_kraul_quests();
}

void Addmod_razorfen_kraulScripts()
{
    // conf/mod-razorfen-kraul.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-razorfen-kraul.Enable", true))
    {
        sLog.outString("[mod-razorfen-kraul] disabled by mod-razorfen-kraul.Enable -- no script registered");
        return;
    }
    mod_razorfen_kraul::AddSC_instance_razorfen_kraul();
    mod_razorfen_kraul::AddSC_razorfen_kraul();
    mod_razorfen_kraul::AddSC_razorfen_kraul_quests();
    sLog.outString("[mod-razorfen-kraul] Razorfen Kraul's scripts registered from the module");
}
