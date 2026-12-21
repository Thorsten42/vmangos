// SPDX-License-Identifier: GPL-2.0-or-later
// Chronoboon Displacer: the world buffs of a character kept in `character_aura_suspended` (chronoboon_world_buffs.cpp).
#ifndef MOD_MISCELLANEOUS_CHRONOBOON_WORLD_BUFFS_H
#define MOD_MISCELLANEOUS_CHRONOBOON_WORLD_BUFFS_H

class Player;

namespace mod_miscellaneous
{
    bool SuspendWorldBuffs(Player* player);
    bool RestoreSuspendedWorldBuffs(Player* player);
}

#endif
