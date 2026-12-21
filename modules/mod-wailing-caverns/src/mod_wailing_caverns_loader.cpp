// SPDX-License-Identifier: GPL-2.0-or-later
// Wailing Caverns's scripts, registered from the module: the core has no copy of them (a later step moved the Disciple and the header in).
// The legacy Script + RegisterSelf registers each under the script_name the world database gives it.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_wailing_caverns
{
    void AddSC_instance_wailing_caverns();
    void AddSC_wailing_caverns();
    void AddSC_wailing_caverns_disciple();
}

void Addmod_wailing_cavernsScripts()
{
    // conf/mod-wailing-caverns.conf: off, nothing is registered -- the world database's names find no script.
    if (!sConfig.GetBoolDefault("mod-wailing-caverns.Enable", true))
    {
        sLog.outString("[mod-wailing-caverns] disabled by mod-wailing-caverns.Enable -- no script registered");
        return;
    }
    mod_wailing_caverns::AddSC_instance_wailing_caverns();
    mod_wailing_caverns::AddSC_wailing_caverns();
    mod_wailing_caverns::AddSC_wailing_caverns_disciple();
    sLog.outString("[mod-wailing-caverns] Wailing Caverns's scripts registered from the module");
}
