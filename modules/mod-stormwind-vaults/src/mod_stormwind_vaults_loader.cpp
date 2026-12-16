// Stormwind Vaults's scripts, registered from the module: the core has no copy of them. The module holds
// all of map 35's built C++ -- AM1 (handoff/manager-091): Arc'tiras, Aszosh, the Black Bride, Nazorna,
// Tham'Grarr; AM2: Damian, Volkan, the instance and the rat trap. The legacy Script + RegisterSelf
// registers each under the script_name the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_stormwind_vaults
{
    void AddSC_boss_major_resonating_crystalAI();
    void AddSC_boss_aszosh_grimflame();
    void AddSC_boss_black_bride();
    void AddSC_boss_nazorna();
    void AddSC_boss_thamgrarr();
    void AddSC_boss_damian_the_ripper();
    void AddSC_boss_volkan_cruelblade();
    void AddSC_instance_stormwind_vaults();
}

void Addmod_stormwind_vaultsScripts()
{
    // conf/mod-stormwind-vaults.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-stormwind-vaults.Enable", true))
    {
        sLog.outString("[mod-stormwind-vaults] disabled by mod-stormwind-vaults.Enable -- no script registered");
        return;
    }
    mod_stormwind_vaults::AddSC_boss_major_resonating_crystalAI();
    mod_stormwind_vaults::AddSC_boss_aszosh_grimflame();
    mod_stormwind_vaults::AddSC_boss_black_bride();
    mod_stormwind_vaults::AddSC_boss_nazorna();
    mod_stormwind_vaults::AddSC_boss_thamgrarr();
    mod_stormwind_vaults::AddSC_boss_damian_the_ripper();
    mod_stormwind_vaults::AddSC_boss_volkan_cruelblade();
    mod_stormwind_vaults::AddSC_instance_stormwind_vaults();
    sLog.outString("[mod-stormwind-vaults] Stormwind Vaults's scripts registered from the module");
}
