// SPDX-License-Identifier: GPL-2.0-or-later
// The shell coin of TortoiseWoW: one item whose vendor price rises with the number of coins in the world. The core has
// no member for it, so the count lives in one row of the characters table `mod_shell_coin` and every module (the
// vendor script in mod-miscellaneous, the broadcast in mod-shell-coin) reads and moves it through this header. The row,
// not a static, is the shared state: each module is its own dll and an inline static would be one copy per dll.
#pragma once

#include "scriptPCH.h"
#include <algorithm>
#include <climits>
#include <memory>

#define ITEM_SHELL_COIN 81118
#define SHELL_COIN_BASE_PRICE 20
#define SHELL_COIN_MAX_COUNT ((INT_MAX / SHELL_COIN_BASE_PRICE) - 1)

namespace mod_shell_coin
{

inline void CreateTable()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS `mod_shell_coin` (`id` tinyint(3) unsigned NOT NULL, `count` int(11) NOT NULL DEFAULT 0, PRIMARY KEY (`id`)) ENGINE=InnoDB DEFAULT CHARSET=utf8");
    CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS `logs_shellcoin` (`time` bigint(20) NOT NULL DEFAULT 0, `count` int(11) NOT NULL DEFAULT 0, `price` int(11) NOT NULL DEFAULT 0, KEY `time` (`time`)) ENGINE=InnoDB DEFAULT CHARSET=utf8");
}

// The coins in all the characters' stores (Tortoise ObjectMgr::LoadShellCoinCount), written as the world's count.
inline int32 ResyncCount()
{
    CreateTable();
    int64 total = 0;
    std::unique_ptr<QueryResult> result(CharacterDatabase.PQuery("SELECT SUM(`count`) FROM `item_instance` WHERE `item_id` = %u", uint32(ITEM_SHELL_COIN)));
    if (result)
        total = result->Fetch()[0].GetInt64();
    int32 const count = int32(std::min<int64>(total, SHELL_COIN_MAX_COUNT));
    CharacterDatabase.DirectPExecute("REPLACE INTO `mod_shell_coin` (`id`, `count`) VALUES (1, %d)", count);
    return count;
}

} // namespace mod_shell_coin

// Tortoise sObjectMgr.GetShellCoinCount()
inline int32 GetShellCoinCount()
{
    mod_shell_coin::CreateTable();
    std::unique_ptr<QueryResult> result(CharacterDatabase.PQuery("SELECT `count` FROM `mod_shell_coin` WHERE `id` = 1"));
    if (!result)
        return mod_shell_coin::ResyncCount();
    return std::max<int32>(0, result->Fetch()[0].GetInt32());
}

inline int32 GetShellCoinSellPrice() { return GetShellCoinCount() * SHELL_COIN_BASE_PRICE; }
inline int32 GetShellCoinBuyPrice() { return (GetShellCoinCount() + 1) * SHELL_COIN_BASE_PRICE; }

// One coin more or less in the world, clamped to 0..SHELL_COIN_MAX_COUNT (one statement, so two vendors cannot lose a step).
inline void IncreaseShellCoinCount()
{
    GetShellCoinCount();
    CharacterDatabase.DirectPExecute("UPDATE `mod_shell_coin` SET `count` = `count` + 1 WHERE `id` = 1 AND `count` < %d", SHELL_COIN_MAX_COUNT);
}

inline void DecreaseShellCoinCount()
{
    GetShellCoinCount();
    CharacterDatabase.DirectPExecute("UPDATE `mod_shell_coin` SET `count` = `count` - 1 WHERE `id` = 1 AND `count` > 0");
}

// Tortoise World::AddShellCoinOwner: nothing to do here; the price broadcast looks for a coin in the bags of the online
// players when it runs, so there is no owner set to keep.
inline void AddShellCoinOwner(ObjectGuid /*guid*/) {}
