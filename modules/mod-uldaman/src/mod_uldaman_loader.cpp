// SPDX-License-Identifier: GPL-2.0-or-later
// Uldaman's scripts, registered from the module: the core has no copy of them.
// A later step moved the instance, Archaedas, the Keystone and the altars' events in, so the module holds the whole of
// map 70's C++. The legacy Script + RegisterSelf registers each under the script_name the world database gives.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_uldaman
{
    void AddSC_boss_ironaya();
    void AddSC_uldaman_creatures();
    void AddSC_instance_uldaman();
    void AddSC_uldaman();
    void AddSC_boss_archaedas();
}

void Addmod_uldamanScripts()
{
    // conf/mod-uldaman.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-uldaman.Enable", true))
    {
        sLog.outString("[mod-uldaman] disabled by mod-uldaman.Enable -- no script registered");
        return;
    }
    mod_uldaman::AddSC_boss_ironaya();
    mod_uldaman::AddSC_uldaman_creatures();
    mod_uldaman::AddSC_instance_uldaman();
    mod_uldaman::AddSC_uldaman();
    mod_uldaman::AddSC_boss_archaedas();
    sLog.outString("[mod-uldaman] Uldaman's scripts registered from the module");
}
