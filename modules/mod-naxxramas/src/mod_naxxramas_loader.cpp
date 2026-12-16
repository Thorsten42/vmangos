// Naxxramas's scripts, registered from the module: the core has no copy of them (AM1,
// handoff/manager-091). The legacy Script + RegisterSelf registers each under the script_name
// the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_naxxramas
{
    void AddSC_naxxramas_crypt_guards();
    void AddSC_naxxramas_faerlina_rp();
    void AddSC_naxxramas_plague_cloud();
    void AddSC_naxxramas_shadow_fissure();
    void AddSC_naxxramas_spirits_slimes();
    void AddSC_naxxramas_zombie_chow();
    void AddSC_naxxramas_gargoyles_warriors();
    void AddSC_naxxramas_maggots();
    void AddSC_naxxramas_grobbulus();
    void AddSC_naxxramas_faerlina();
    void AddSC_naxxramas_omarion();
    void AddSC_boss_anubrekhan();
    void AddSC_boss_four_horsemen();
    void AddSC_boss_faerlina();
    void AddSC_boss_gluth();
    void AddSC_boss_gothik();
    void AddSC_boss_kelthuzad();
    void AddSC_boss_loatheb();
    void AddSC_boss_maexxna();
    void AddSC_boss_noth();
    void AddSC_boss_heigan();
    void AddSC_boss_patchwerk();
    void AddSC_boss_grobbulus();
    void AddSC_boss_thaddius();
    void AddSC_boss_razuvious();
    void AddSC_boss_sapphiron();
    void AddSC_instance_naxxramas();
}

void Addmod_naxxramasScripts()
{
    // conf/mod-naxxramas.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-naxxramas.Enable", true))
    {
        sLog.outString("[mod-naxxramas] disabled by mod-naxxramas.Enable -- no script registered");
        return;
    }
    mod_naxxramas::AddSC_naxxramas_crypt_guards();
    mod_naxxramas::AddSC_naxxramas_faerlina_rp();
    mod_naxxramas::AddSC_naxxramas_plague_cloud();
    mod_naxxramas::AddSC_naxxramas_shadow_fissure();
    mod_naxxramas::AddSC_naxxramas_spirits_slimes();
    mod_naxxramas::AddSC_naxxramas_zombie_chow();
    mod_naxxramas::AddSC_naxxramas_gargoyles_warriors();
    mod_naxxramas::AddSC_naxxramas_maggots();
    mod_naxxramas::AddSC_naxxramas_grobbulus();
    mod_naxxramas::AddSC_naxxramas_faerlina();
    mod_naxxramas::AddSC_naxxramas_omarion();
    mod_naxxramas::AddSC_boss_anubrekhan();
    mod_naxxramas::AddSC_boss_four_horsemen();
    mod_naxxramas::AddSC_boss_faerlina();
    mod_naxxramas::AddSC_boss_gluth();
    mod_naxxramas::AddSC_boss_gothik();
    mod_naxxramas::AddSC_boss_kelthuzad();
    mod_naxxramas::AddSC_boss_loatheb();
    mod_naxxramas::AddSC_boss_maexxna();
    mod_naxxramas::AddSC_boss_noth();
    mod_naxxramas::AddSC_boss_heigan();
    mod_naxxramas::AddSC_boss_patchwerk();
    mod_naxxramas::AddSC_boss_grobbulus();
    mod_naxxramas::AddSC_boss_thaddius();
    mod_naxxramas::AddSC_boss_razuvious();
    mod_naxxramas::AddSC_boss_sapphiron();
    mod_naxxramas::AddSC_instance_naxxramas();
    sLog.outString("[mod-naxxramas] Naxxramas's scripts registered from the module");
}
