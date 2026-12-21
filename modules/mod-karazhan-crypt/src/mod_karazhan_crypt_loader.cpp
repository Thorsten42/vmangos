// SPDX-License-Identifier: GPL-2.0-or-later
// Karazhan Crypt's scripts, registered from the module: the core has no copy of them. The module
// holds all of the dungeon's built C++ (the instance, the Necrotic Runes,
// the Crypt Watcher, the Skeletal Remains, the Tomb Bats; the second move: the two trigger objects and the
// Karazhan Crypt Gate, which stands on map 0, in Deadwind Pass). The legacy Script + RegisterSelf
// registers each under the script_name the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_karazhan_crypt
{
    void AddSC_instance_karazhan_crypt();
    void AddSC_karazhan_crypt_triggers();
}

void Addmod_karazhan_cryptScripts()
{
    // conf/mod-karazhan-crypt.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-karazhan-crypt.Enable", true))
    {
        sLog.outString("[mod-karazhan-crypt] disabled by mod-karazhan-crypt.Enable -- no script registered");
        return;
    }
    mod_karazhan_crypt::AddSC_instance_karazhan_crypt();
    mod_karazhan_crypt::AddSC_karazhan_crypt_triggers();
    sLog.outString("[mod-karazhan-crypt] Karazhan Crypt's scripts registered from the module");
}
