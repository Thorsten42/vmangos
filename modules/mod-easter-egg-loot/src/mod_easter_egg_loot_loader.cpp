// SPDX-License-Identifier: GPL-2.0-or-later
// The easter eggs' scripts, registered from the module: the core has no copy of them. The legacy Script + RegisterSelf registers each under the script_name the world
// database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_easter_egg_loot
{
    void AddSC_easter_egg_loot();
}

void Addmod_easter_egg_lootScripts()
{
    // conf/mod-easter-egg-loot.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-easter-egg-loot.Enable", true))
    {
        sLog.outString("[mod-easter-egg-loot] disabled by mod-easter-egg-loot.Enable -- no script registered");
        return;
    }
    mod_easter_egg_loot::AddSC_easter_egg_loot();
    sLog.outString("[mod-easter-egg-loot] the easter eggs' scripts registered from the module");
}
