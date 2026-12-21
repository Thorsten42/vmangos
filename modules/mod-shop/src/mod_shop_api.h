// SPDX-License-Identifier: GPL-2.0-or-later
// The purchase log of the cash shop and the shop catalogue lookup, for a module that works on a purchase (the refund
// NPC in mod-miscellaneous). Header only. Nothing is cached: the log is read from the auth table `shop_logs` and the
// catalogue entry from the world table `shop_items` when asked, so a purchase mod-shop wrote a moment ago is seen.
#pragma once

#include "scriptPCH.h"
#include "Config/Config.h"
#include <memory>
#include <optional>
#include <vector>
#include <ctime>

// Strings of the world table mangos_string (1604-1609); the module cannot add values to the core's Language.h.
enum ShopLanguage : int32
{
    LANG_SHOP_ITEM_NOT_ELIGIBLE = 1604,
    LANG_SHOP_ITEM_NOT_FOUND    = 1605,
    LANG_SHOP_ITEM_REFUNDED     = 1606,
    LANG_SHOP_ITEM_CANT_REMOVE  = 1607,
    LANG_YES                    = 1608,
    LANG_NO                     = 1609,
};

// Tortoise ShopLogEntry (ObjectMgr.h:107).
struct ShopLogEntry
{
    uint32 id = 0;
    uint32 accountId = 0;
    uint32 charGuid = 0;
    uint32 itemEntry = 0;
    uint32 itemPrice = 0;
    bool refunded = false;
    time_t dateUnix = 0;
};

// The part of a shop_items row the refund rules look at.
struct ShopEntryInfo
{
    uint32 Category = 0;
    uint32 Item = 0;
};

namespace mod_shop_api
{
    inline std::shared_ptr<ShopLogEntry> ReadLogEntry(Field* f)
    {
        auto entry = std::make_shared<ShopLogEntry>();
        entry->id = f[0].GetUInt32();
        entry->dateUnix = time_t(f[1].GetUInt32());
        entry->accountId = f[2].GetUInt32();
        entry->charGuid = f[3].GetUInt32();
        entry->itemEntry = f[4].GetUInt32();
        entry->itemPrice = f[5].GetUInt32();
        entry->refunded = f[6].GetUInt32() != 0;
        return entry;
    }

    inline uint32 RealmId() { return uint32(sConfig.GetIntDefault("RealmID", 1)); }
}

// Tortoise sObjectMgr.GetShopLogEntries(accountId): the account's purchases of this realm, oldest first.
inline std::vector<std::shared_ptr<ShopLogEntry>> GetShopLogEntries(uint32 accountId)
{
    std::vector<std::shared_ptr<ShopLogEntry>> out;
    std::unique_ptr<QueryResult> result(LoginDatabase.PQuery("SELECT `id`, `time`, `account`, `guid`, `item`, `price`, `refunded` FROM `shop_logs` WHERE `account` = %u AND (`realm_id` = %u OR `realm_id` = 0) ORDER BY `time`, `id`", accountId, mod_shop_api::RealmId()));
    if (result)
    {
        do
            out.push_back(mod_shop_api::ReadLogEntry(result->Fetch()));
        while (result->NextRow());
    }
    return out;
}

// Tortoise sObjectMgr.GetShopLogEntry(id): null when there is no such purchase on this realm.
inline std::shared_ptr<ShopLogEntry> GetShopLogEntry(uint32 id)
{
    std::unique_ptr<QueryResult> result(LoginDatabase.PQuery("SELECT `id`, `time`, `account`, `guid`, `item`, `price`, `refunded` FROM `shop_logs` WHERE `id` = %u AND (`realm_id` = %u OR `realm_id` = 0)", id, mod_shop_api::RealmId()));
    return result ? mod_shop_api::ReadLogEntry(result->Fetch()) : nullptr;
}

// Tortoise sObjectMgr.GetShopEntryInfo(item): the shop_items row that sells the item, if any.
inline std::optional<ShopEntryInfo> GetShopEntryInfo(uint32 item)
{
    std::unique_ptr<QueryResult> result(WorldDatabase.PQuery("SELECT `category`, `item` FROM `shop_items` WHERE `item` = %u ORDER BY `id` LIMIT 1", item));
    if (!result)
        return std::nullopt;
    ShopEntryInfo info;
    info.Category = result->Fetch()[0].GetUInt32();
    info.Item = result->Fetch()[1].GetUInt32();
    return info;
}

// Tortoise CONFIG_UINT32_SHOP_REFUND_WINDOW (Shop.RefundWindow, two days): how long after a purchase it can be refunded.
inline uint32 GetShopRefundWindow()
{
    return uint32(sConfig.GetIntDefault("mod-shop.RefundWindowSeconds", 2 * 24 * 60 * 60));
}
