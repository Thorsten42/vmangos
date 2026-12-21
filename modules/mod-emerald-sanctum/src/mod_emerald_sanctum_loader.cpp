// SPDX-License-Identifier: GPL-2.0-or-later
// Emerald Sanctum's scripts, registered from the module: all of map 807's C++ is here -- the first move: the
// trash and Erennius, the second move the instance, Solnius and the auras' dispel
// counterpart. The legacy Script + RegisterSelf registers each under the world database's name.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_emerald_sanctum
{
    void AddSC_sanctum_creatures();
    void AddSC_instance_emerald_sanctum();
    void AddSC_boss_solnius();
    void AddSC_emerald_sanctum_spells();
}

void Addmod_emerald_sanctumScripts()
{
    // conf/mod-emerald-sanctum.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-emerald-sanctum.Enable", true))
    {
        sLog.outString("[mod-emerald-sanctum] disabled by mod-emerald-sanctum.Enable -- no script registered");
        return;
    }
    mod_emerald_sanctum::AddSC_sanctum_creatures();
    mod_emerald_sanctum::AddSC_instance_emerald_sanctum();
    mod_emerald_sanctum::AddSC_boss_solnius();
    mod_emerald_sanctum::AddSC_emerald_sanctum_spells();
    sLog.outString("[mod-emerald-sanctum] Emerald Sanctum's scripts registered from the module");
}
