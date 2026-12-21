// SPDX-License-Identifier: GPL-2.0-or-later
// Scarlet Citadel's scripts, registered from the module: the core has no copy of them (a later step moved the instance and Grand Sorcerer Ardaeus in, so the module now holds the whole of
// the map's C++). The legacy Script + RegisterSelf registers each under the script_name
// the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_scarlet_citadel
{
    void AddSC_boss_abbendis();
    void AddSC_trash_mobs_scarlet_citadel();
    void AddSC_trash_bosses_scarlet_citadel();
    void AddSC_boss_daelus();
    void AddSC_boss_mariella();
    void AddSC_boss_ardaeus();
    void AddSC_instance_scarlet_citadel();
}

void Addmod_scarlet_citadelScripts()
{
    // conf/mod-scarlet-citadel.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-scarlet-citadel.Enable", true))
    {
        sLog.outString("[mod-scarlet-citadel] disabled by mod-scarlet-citadel.Enable -- no script registered");
        return;
    }
    mod_scarlet_citadel::AddSC_boss_abbendis();
    mod_scarlet_citadel::AddSC_trash_mobs_scarlet_citadel();
    mod_scarlet_citadel::AddSC_trash_bosses_scarlet_citadel();
    mod_scarlet_citadel::AddSC_boss_daelus();
    mod_scarlet_citadel::AddSC_boss_mariella();
    mod_scarlet_citadel::AddSC_boss_ardaeus();
    mod_scarlet_citadel::AddSC_instance_scarlet_citadel();
    sLog.outString("[mod-scarlet-citadel] Scarlet Citadel's scripts registered from the module");
}
