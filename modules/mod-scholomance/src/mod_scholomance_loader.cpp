// SPDX-License-Identifier: GPL-2.0-or-later
// Scholomance's scripts, registered from the module: the module holds the whole of map 289's C++
// (Gandling, the bosses, Jandice, Ras, the corpses, the brazier, Blackwood, the door;
// The second move: the instance, Vectus and the students, and the unregistered Kormok). The legacy Script + RegisterSelf
// registers each under the script_name the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_scholomance
{
    void AddSC_boss_darkmaster_gandling();
    void AddSC_boss_theolenkrastinov();
    void AddSC_boss_illuciabarov();
    void AddSC_boss_instructormalicia();
    void AddSC_boss_lordalexeibarov();
    void AddSC_boss_lorekeeperpolkelt();
    void AddSC_boss_rasfrost();
    void AddSC_boss_theravenian();
    void AddSC_scholo_trash();
    void AddSC_boss_jandicebarov();
    void AddSC_scholomance_herald_blackwood_door();
    void AddSC_boss_vectus();
    void AddSC_instance_scholomance();
}

void Addmod_scholomanceScripts()
{
    // conf/mod-scholomance.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-scholomance.Enable", true))
    {
        sLog.outString("[mod-scholomance] disabled by mod-scholomance.Enable -- no script registered");
        return;
    }
    mod_scholomance::AddSC_boss_darkmaster_gandling();
    mod_scholomance::AddSC_boss_theolenkrastinov();
    mod_scholomance::AddSC_boss_illuciabarov();
    mod_scholomance::AddSC_boss_instructormalicia();
    mod_scholomance::AddSC_boss_lordalexeibarov();
    mod_scholomance::AddSC_boss_lorekeeperpolkelt();
    mod_scholomance::AddSC_boss_rasfrost();
    mod_scholomance::AddSC_boss_theravenian();
    mod_scholomance::AddSC_scholo_trash();
    mod_scholomance::AddSC_boss_jandicebarov();
    mod_scholomance::AddSC_scholomance_herald_blackwood_door();
    mod_scholomance::AddSC_boss_vectus();
    mod_scholomance::AddSC_instance_scholomance();
    sLog.outString("[mod-scholomance] Scholomance's scripts registered from the module");
}
