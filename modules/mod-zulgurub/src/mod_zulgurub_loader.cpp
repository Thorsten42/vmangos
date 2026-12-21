// SPDX-License-Identifier: GPL-2.0-or-later
// Zulgurub's scripts, registered from the module: the core has no copy of them (a later step moved the rest of the dungeon's folder in). The legacy Script + RegisterSelf registers each under the script_name
// the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_zulgurub
{
    void AddSC_boss_gahzranka();
    void AddSC_boss_venoxis();
    void AddSC_zulgurub_bat_rider();
    void AddSC_zulgurub_gong();
    void AddSC_zg_trash();
    void AddSC_boss_jeklik();
    void AddSC_zulgurub_brazier_tablets();
    void AddSC_zulgurub_shade_of_jindo();
    void AddSC_zulgurub_ohgan();
    void AddSC_boss_arlokk();
    //void AddSC_boss_grilek();
    void AddSC_boss_hakkar();
    //void AddSC_boss_hazzarah();
    void AddSC_boss_jindo();
    void AddSC_boss_mandokir();
    void AddSC_boss_marli();
    void AddSC_boss_renataki();
    void AddSC_boss_thekal();
    //void AddSC_boss_wushoolay();
    void AddSC_instance_zulgurub();
    void AddSC_zulgurub_pile_dechets();
}

void Addmod_zulgurubScripts()
{
    // conf/mod-zulgurub.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-zulgurub.Enable", true))
    {
        sLog.outString("[mod-zulgurub] disabled by mod-zulgurub.Enable -- no script registered");
        return;
    }
    mod_zulgurub::AddSC_boss_gahzranka();
    mod_zulgurub::AddSC_boss_venoxis();
    mod_zulgurub::AddSC_zulgurub_bat_rider();
    mod_zulgurub::AddSC_zulgurub_gong();
    mod_zulgurub::AddSC_zg_trash();
    mod_zulgurub::AddSC_boss_jeklik();
    mod_zulgurub::AddSC_zulgurub_brazier_tablets();
    mod_zulgurub::AddSC_zulgurub_shade_of_jindo();
    mod_zulgurub::AddSC_zulgurub_ohgan();
    mod_zulgurub::AddSC_boss_arlokk();
    //mod_zulgurub::AddSC_boss_grilek();
    mod_zulgurub::AddSC_boss_hakkar();
    //mod_zulgurub::AddSC_boss_hazzarah();
    mod_zulgurub::AddSC_boss_jindo();
    mod_zulgurub::AddSC_boss_mandokir();
    mod_zulgurub::AddSC_boss_marli();
    mod_zulgurub::AddSC_boss_renataki();
    mod_zulgurub::AddSC_boss_thekal();
    //mod_zulgurub::AddSC_boss_wushoolay();
    mod_zulgurub::AddSC_instance_zulgurub();
    mod_zulgurub::AddSC_zulgurub_pile_dechets();
    sLog.outString("[mod-zulgurub] Zulgurub's scripts registered from the module");
}
