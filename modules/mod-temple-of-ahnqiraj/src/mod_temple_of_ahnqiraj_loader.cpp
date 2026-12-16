// Temple Of Ahnqiraj's scripts, registered from the module: the core has no copy of them (AM1,
// handoff/manager-091; AM2 moved the rest of the dungeon's folder in). The legacy Script + RegisterSelf registers each under the script_name
// the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_temple_of_ahnqiraj
{
    void AddSC_temple_of_ahnqiraj_hatchling();
    void AddSC_temple_of_ahnqiraj_huhuran();
    void AddSC_temple_of_ahnqiraj_mindslayer();
    void AddSC_temple_of_ahnqiraj_ouro_mounds();
    void AddSC_temple_of_ahnqiraj_viscidus_globs();
    void AddSC_boss_ouro();
    void AddSC_boss_cthun();
    void AddSC_boss_viscidus();
    void AddSC_boss_fankriss();
    void AddSC_boss_huhuran();
    void AddSC_bug_trio();
    void AddSC_boss_sartura();
    void AddSC_boss_skeram();
    void AddSC_boss_twinemperors();
    void AddSC_mob_anubisath_sentinel();
    void AddSC_instance_temple_of_ahnqiraj();
}

void Addmod_temple_of_ahnqirajScripts()
{
    // conf/mod-temple-of-ahnqiraj.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-temple-of-ahnqiraj.Enable", true))
    {
        sLog.outString("[mod-temple-of-ahnqiraj] disabled by mod-temple-of-ahnqiraj.Enable -- no script registered");
        return;
    }
    mod_temple_of_ahnqiraj::AddSC_temple_of_ahnqiraj_hatchling();
    mod_temple_of_ahnqiraj::AddSC_temple_of_ahnqiraj_huhuran();
    mod_temple_of_ahnqiraj::AddSC_temple_of_ahnqiraj_mindslayer();
    mod_temple_of_ahnqiraj::AddSC_temple_of_ahnqiraj_ouro_mounds();
    mod_temple_of_ahnqiraj::AddSC_temple_of_ahnqiraj_viscidus_globs();
    mod_temple_of_ahnqiraj::AddSC_boss_ouro();
    mod_temple_of_ahnqiraj::AddSC_boss_cthun();
    mod_temple_of_ahnqiraj::AddSC_boss_viscidus();
    mod_temple_of_ahnqiraj::AddSC_boss_fankriss();
    mod_temple_of_ahnqiraj::AddSC_boss_huhuran();
    mod_temple_of_ahnqiraj::AddSC_bug_trio();
    mod_temple_of_ahnqiraj::AddSC_boss_sartura();
    mod_temple_of_ahnqiraj::AddSC_boss_skeram();
    mod_temple_of_ahnqiraj::AddSC_boss_twinemperors();
    mod_temple_of_ahnqiraj::AddSC_mob_anubisath_sentinel();
    mod_temple_of_ahnqiraj::AddSC_instance_temple_of_ahnqiraj();
    sLog.outString("[mod-temple-of-ahnqiraj] Temple Of Ahnqiraj's scripts registered from the module");
}
