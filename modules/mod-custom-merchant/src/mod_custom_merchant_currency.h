// SPDX-License-Identifier: GPL-2.0-or-later
// The spendable PvP currency of a character (honor and conquest points), shared by the modules that give or take it.
// The state lives on the Player in the core's keyed store (one copy for every module that includes this header) and every
// change is written through to `character_merchant_currency` (guid, honor, conquest, weekly_honor, week_begin_day).
// A change of honor sends the TW_HONOR addon message (guild chat): "TW_HONOR\tS2C_HONOR_RESPONSE;<honor>".
//
//   uint32 added = mod_custom_merchant::AddSpendableHonor(player, 188, weekBeginDay, 20000);   // weekly cap
//   mod_custom_merchant::ModifySpendableHonor(player, -500);                                     // GM, no cap
//
// Use it only from the thread of the player's map (the keyed store is not locked).
#ifndef MOD_CUSTOM_MERCHANT_CURRENCY_H
#define MOD_CUSTOM_MERCHANT_CURRENCY_H

#include "Mcm/McmStore.h"
#include "Chat.h"
#include "Player.h"
#include "World.h"
#include "WorldSession.h"
#include "Database/DatabaseEnv.h"
#include <algorithm>

#include <cstdint>
#include <memory>
#include <string>

namespace mod_custom_merchant
{
    struct PvpCurrency
    {
        bool loaded = false;
        uint32 honor = 0;
        uint32 conquest = 0;
        uint32 weeklyHonor = 0;     // honor credited since weekBeginDay (the weekly cap counts it)
        uint32 weekBeginDay = 0;    // game day of the honor week weeklyHonor belongs to
    };

    // The table and its weekly columns (data/sql/character has the same); safe to run at every start, from any module.
    inline void EnsurePvpCurrencyTable()
    {
        CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS `character_merchant_currency` (`guid` int(10) unsigned NOT NULL, "
            "`honor` int(10) unsigned NOT NULL DEFAULT 0, `conquest` int(10) unsigned NOT NULL DEFAULT 0, "
            "`weekly_honor` int(10) unsigned NOT NULL DEFAULT 0, `week_begin_day` int(10) unsigned NOT NULL DEFAULT 0, "
            "PRIMARY KEY (`guid`)) ENGINE=InnoDB DEFAULT CHARSET=utf8");
        char const* const columns[] = { "weekly_honor", "week_begin_day" };
        for (char const* column : columns)
        {
            std::unique_ptr<QueryResult> r(CharacterDatabase.PQuery("SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() "
                "AND TABLE_NAME = 'character_merchant_currency' AND COLUMN_NAME = '%s'", column));
            if (!r)
                CharacterDatabase.DirectPExecute("ALTER TABLE `character_merchant_currency` ADD COLUMN `%s` int(10) unsigned NOT NULL DEFAULT 0", column);
        }
    }

    inline PvpCurrency& GetPvpCurrency(Player* player)
    {
        PvpCurrency& c = McmObjectData<PvpCurrency>(player, "mod-custom-merchant.currency");
        if (!c.loaded)
        {
            c.loaded = true;
            std::unique_ptr<QueryResult> r(CharacterDatabase.PQuery("SELECT `honor`, `conquest`, `weekly_honor`, `week_begin_day` FROM `character_merchant_currency` WHERE `guid` = %u",
                player->GetGUIDLow()));
            if (r)
            {
                Field* f = r->Fetch();
                c.honor = f[0].GetUInt32();
                c.conquest = f[1].GetUInt32();
                c.weeklyHonor = f[2].GetUInt32();
                c.weekBeginDay = f[3].GetUInt32();
            }
        }
        return c;
    }

    // Written at once (not queued): a relog reads it back right away and a purchase must not outrun it.
    inline void SavePvpCurrency(Player* player, PvpCurrency const& c)
    {
        CharacterDatabase.DirectPExecute("INSERT INTO `character_merchant_currency` (`guid`, `honor`, `conquest`, `weekly_honor`, `week_begin_day`) VALUES (%u, %u, %u, %u, %u) "
            "ON DUPLICATE KEY UPDATE `honor` = VALUES(`honor`), `conquest` = VALUES(`conquest`), `weekly_honor` = VALUES(`weekly_honor`), `week_begin_day` = VALUES(`week_begin_day`)",
            player->GetGUIDLow(), c.honor, c.conquest, c.weeklyHonor, c.weekBeginDay);
    }

    inline void SendHonorCurrencyUpdate(Player* player)
    {
        if (!player->GetSession())
            return;
        std::string text = "TW_HONOR\tS2C_HONOR_RESPONSE;" + std::to_string(GetPvpCurrency(player).honor);
        WorldPacket data;
        ChatHandler::BuildChatPacket(data, CHAT_MSG_GUILD, text.c_str(), LANG_ADDON, player->GetChatTag(), player->GetObjectGuid(), player->GetName());
        player->GetSession()->SendPacket(&data);
    }

    // A new honor week (weekBeginDay differs from the stored one; 0 = the current game day) starts the weekly count again.
    inline void ResetCurrencyWeekIfNeeded(PvpCurrency& c, uint32 weekBeginDay)
    {
        if (!weekBeginDay)
            weekBeginDay = sWorld.GetGameDay();
        if (c.weekBeginDay != weekBeginDay)
        {
            c.weekBeginDay = weekBeginDay;
            c.weeklyHonor = 0;
        }
    }

    // Adds earned honor up to the weekly cap (0 = no cap); returns what was credited (0 once the cap is reached).
    inline uint32 AddSpendableHonor(Player* player, uint32 amount, uint32 weekBeginDay, uint32 weeklyCap)
    {
        PvpCurrency& c = GetPvpCurrency(player);
        ResetCurrencyWeekIfNeeded(c, weekBeginDay);
        if (!amount || (weeklyCap && c.weeklyHonor >= weeklyCap))
            return 0;
        uint32 add = weeklyCap ? std::min(amount, weeklyCap - c.weeklyHonor) : amount;
        uint64 honor = uint64(c.honor) + add;
        c.honor = honor > UINT32_MAX ? UINT32_MAX : uint32(honor);
        c.weeklyHonor += add;
        SavePvpCurrency(player, c);
        SendHonorCurrencyUpdate(player);
        return add;
    }

    // A change outside the weekly cap (a GM, a purchase); the balance stays within 0 and the uint32 range.
    inline uint32 ModifySpendableHonor(Player* player, int64 delta)
    {
        PvpCurrency& c = GetPvpCurrency(player);
        int64 honor = int64(c.honor) + delta;
        c.honor = honor < 0 ? 0 : (honor > int64(UINT32_MAX) ? UINT32_MAX : uint32(honor));
        SavePvpCurrency(player, c);
        SendHonorCurrencyUpdate(player);
        return c.honor;
    }

    inline uint32 ModifyConquest(Player* player, int64 delta)
    {
        PvpCurrency& c = GetPvpCurrency(player);
        int64 conquest = int64(c.conquest) + delta;
        c.conquest = conquest < 0 ? 0 : (conquest > int64(UINT32_MAX) ? UINT32_MAX : uint32(conquest));
        SavePvpCurrency(player, c);
        return c.conquest;
    }

    // Takes both prices or nothing; false = the balance is too low.
    inline bool SpendPvpCurrency(Player* player, uint32 honor, uint32 conquest)
    {
        PvpCurrency& c = GetPvpCurrency(player);
        if (c.honor < honor || c.conquest < conquest)
            return false;
        if (!honor && !conquest)
            return true;
        c.honor -= honor;
        c.conquest -= conquest;
        SavePvpCurrency(player, c);
        if (honor)
            SendHonorCurrencyUpdate(player);
        return true;
    }
}

#endif
