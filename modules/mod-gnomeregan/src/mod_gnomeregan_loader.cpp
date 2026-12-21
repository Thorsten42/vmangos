// SPDX-License-Identifier: GPL-2.0-or-later
// Gnomeregan follows upstream vmangos: the rework rows (overlay 98_gnomeregan_upstream.sql) and the core's
// instance script do everything the module's C++ used to do. What stays is the one bit upstream has no code or rows for:
// the Matrix Punchographs' gossip (quest 2930, Data Rescue), registered as matrix_punchograph.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_gnomeregan
{
    void AddSC_gnomeregan_punchograph();
}

void Addmod_gnomereganScripts()
{
    if (!sConfig.GetBoolDefault("mod-gnomeregan.Enable", true))
    {
        sLog.outString("[mod-gnomeregan] disabled by mod-gnomeregan.Enable -- no script registered");
        return;
    }
    mod_gnomeregan::AddSC_gnomeregan_punchograph();
    sLog.outString("[mod-gnomeregan] the Matrix Punchographs registered; the rest of Gnomeregan runs on the upstream rows and the core instance script");
}
