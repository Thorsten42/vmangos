// Gnomeregan's scripts, registered from the module: the module holds the whole of map 90's C++
// (AM1, handoff/manager-091: the Matrix Punchographs; AM2: the instance, Emi Shortfuse, Kernobee, Thermaplugg
// and the buttons). The legacy Script + RegisterSelf registers each under the script_name the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_gnomeregan
{
    void AddSC_gnomeregan_punchograph();
    void AddSC_gnomeregan();
    void AddSC_boss_thermaplugg();
    void AddSC_instance_gnomeregan();
}

void Addmod_gnomereganScripts()
{
    // conf/mod-gnomeregan.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-gnomeregan.Enable", true))
    {
        sLog.outString("[mod-gnomeregan] disabled by mod-gnomeregan.Enable -- no script registered");
        return;
    }
    mod_gnomeregan::AddSC_gnomeregan_punchograph();
    mod_gnomeregan::AddSC_gnomeregan();
    mod_gnomeregan::AddSC_boss_thermaplugg();
    mod_gnomeregan::AddSC_instance_gnomeregan();
    sLog.outString("[mod-gnomeregan] Gnomeregan's scripts registered from the module");
}
