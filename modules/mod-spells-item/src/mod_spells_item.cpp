// SPDX-License-Identifier: GPL-2.0-or-later
// Tortoise item spell scripts as a module for the MCM core: registration entry.
// The script bodies are in mod_spells_item_*.cpp, one file per item group.
#include "mod_spells_item.h"

// Tortoise spell_item.cpp:1505 (AddSC_item_spell_scripts)
void Addmod_spells_itemScripts()
{
    using namespace mod_spells_item;
    // conf/mod-spells-item.conf: off, nothing is registered -- the core's own item spell scripts stay bound.
    if (!sConfig.GetBoolDefault("mod-spells-item.Enable", true))
    {
        sLog.outString("[mod-spells-item] disabled by mod-spells-item.Enable -- no script registered");
        return;
    }
    RegisterItemProcsA();
    RegisterItemProcsB();
    RegisterItemGadgets();
    RegisterItemQuest();
    RegisterItemSummons();
    RegisterItemMisc();
    sLog.outString("[mod-spells-item] Tortoise item spell scripts registered from the module");
}
