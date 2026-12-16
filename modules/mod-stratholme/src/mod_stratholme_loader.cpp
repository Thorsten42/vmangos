// Stratholme's scripts, registered from the module: the module holds the whole of the map's C++
// (AM1, handoff/manager-091, the first ten files; AM2 the last six, the instance among them).
// The legacy Script + RegisterSelf registers each under the script_name the world database
// gives it. boss_order_of_silver_hand.cpp is compiled but neither declared nor called here: the
// core's ScriptLoader never did either, so its boss_silver_hand_bosses stays unregistered.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_stratholme
{
    void AddSC_boss_atiesh();
    void AddSC_boss_cannon_master_willey();
    void AddSC_boss_magistrate_barthilas();
    void AddSC_boss_maleki_the_pallid();
    void AddSC_boss_nerubenkan();
    void AddSC_boss_postmaster_malown();
    void AddSC_boss_ramstein_the_gorger();
    void AddSC_boss_timmy_the_cruel();
    void AddSC_stratholme();
    void AddSC_boss_dathrohan_balnazzar();
    void AddSC_boss_baroness_anastari();
    void AddSC_boss_sc_attunement();
    void AddSC_instance_stratholme();
    void AddSC_stratholme_aurius_phantoms();
}

void Addmod_stratholmeScripts()
{
    // conf/mod-stratholme.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-stratholme.Enable", true))
    {
        sLog.outString("[mod-stratholme] disabled by mod-stratholme.Enable -- no script registered");
        return;
    }
    mod_stratholme::AddSC_boss_atiesh();
    mod_stratholme::AddSC_boss_cannon_master_willey();
    mod_stratholme::AddSC_boss_magistrate_barthilas();
    mod_stratholme::AddSC_boss_maleki_the_pallid();
    mod_stratholme::AddSC_boss_nerubenkan();
    mod_stratholme::AddSC_boss_postmaster_malown();
    mod_stratholme::AddSC_boss_ramstein_the_gorger();
    mod_stratholme::AddSC_boss_timmy_the_cruel();
    mod_stratholme::AddSC_stratholme();
    mod_stratholme::AddSC_boss_dathrohan_balnazzar();
    mod_stratholme::AddSC_boss_baroness_anastari();
    mod_stratholme::AddSC_boss_sc_attunement();
    mod_stratholme::AddSC_instance_stratholme();
    mod_stratholme::AddSC_stratholme_aurius_phantoms();
    sLog.outString("[mod-stratholme] Stratholme's scripts registered from the module");
}
