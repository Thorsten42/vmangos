// SPDX-License-Identifier: GPL-2.0-or-later
// Tortoise special, turtle and gameobject spell scripts as one module for the MCM core.
#include "mod_spells_special.h"
#include "Config/Config.h"

void Addmod_spells_specialScripts()
{
    using namespace mod_spells_special;
    if (!sConfig.GetBoolDefault("mod-spells-special.Enable", true))
    {
        sLog.outString("[mod-spells-special] disabled by mod-spells-special.Enable -- no script registered");
        return;
    }
    RegisterSpecialScripts();
    RegisterTurtleScripts();
    RegisterGoScripts();
    sLog.outString("[mod-spells-special] Tortoise special, turtle and gameobject scripts registered from the module");
}
