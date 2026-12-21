// SPDX-License-Identifier: GPL-2.0-or-later
// Shell coin price broadcast: every AnnounceMinutes the world's price is logged to logs_shellcoin and the online players
// who carry a coin are told when it changed. The count and the price functions are in mod_shell_coin_api.h.
#include "mod_shell_coin_api.h"
#include "ScriptObjects.h"
#include "Chat.h"
#include "WorldSession.h"
#include "Config/Config.h"
#include <algorithm>
#include <ctime>

namespace mod_shell_coin
{
    static uint32 g_intervalMs = 10 * 60 * 1000;
    static uint32 g_timer = 0;
    static int32 g_lastPrice = 0;

    static bool HandleShellcoin(ChatHandler* handler, char* /*args*/)
    {
        uint32 const sell = uint32(GetShellCoinSellPrice());
        uint32 const buy = uint32(GetShellCoinBuyPrice());
        handler->PSendSysMessage("Shellcoin buy price : %uG,%uS,%uC", buy / GOLD, (buy % GOLD) / SILVER, (buy % GOLD) % SILVER);
        handler->PSendSysMessage("Shellcoin sell price : %uG,%uS,%uC", sell / GOLD, (sell % GOLD) / SILVER, (sell % GOLD) % SILVER);
        return true;
    }

    class ShellCoinWorld : public WorldScript
    {
    public:
        ShellCoinWorld() : WorldScript("mod-shell-coin_world", { WORLDHOOK_ON_STARTUP, WORLDHOOK_ON_UPDATE }) {}

        void OnStartup() override
        {
            int32 const count = ResyncCount();
            g_lastPrice = (count + 1) * SHELL_COIN_BASE_PRICE;
            sLog.outString("[mod-shell-coin] %d shell coins in the world, buy price %d copper", count, g_lastPrice);
        }

        void OnUpdate(uint32 diff) override
        {
            g_timer += diff;
            if (g_timer < g_intervalMs)
                return;
            g_timer = 0;

            int32 const count = GetShellCoinCount();
            int32 const price = (count + 1) * SHELL_COIN_BASE_PRICE;
            if (g_lastPrice && price != g_lastPrice)
            {
                std::string message;
                if (price > g_lastPrice)
                    message = "Shellcoin price has increased to " + MoneyToString(price) + " (up " + std::to_string(int32((float(price) / float(g_lastPrice)) * 100.0f - 100.0f)) + "%).";
                else
                    message = "Shellcoin price has decreased to " + MoneyToString(price) + " (down " + std::to_string(int32(100.0f - (float(price) / float(g_lastPrice)) * 100.0f)) + "%).";
                // only the players who carry a coin are told
                for (auto const& itr : sWorld.GetAllSessions())
                {
                    Player* player = itr.second ? itr.second->GetPlayer() : nullptr;
                    if (player && player->IsInWorld() && player->HasItemCount(ITEM_SHELL_COIN, 1, true))
                        ChatHandler(player).SendSysMessage(message.c_str());
                }
            }
            CharacterDatabase.PExecute("INSERT INTO `logs_shellcoin` (`time`, `count`, `price`) VALUES (%u, %d, %d)", uint32(time(nullptr)), count, price);
            g_lastPrice = price;
        }
    };

    class ShellCoinCommands : public CommandScript
    {
    public:
        ShellCoinCommands() : CommandScript("mod-shell-coin_commands") {}
        std::vector<ChatCommand> GetCommands() const override
        {
            ChatCommand c("shellcoin", SEC_PLAYER, true, nullptr, "Syntax: .shellcoin", nullptr);
            c.ModuleHandler = &HandleShellcoin;
            return { c };
        }
    };
}

void Addmod_shell_coinScripts()
{
    if (!sConfig.GetBoolDefault("mod-shell-coin.Enable", true))
    {
        sLog.outString("[mod-shell-coin] disabled by mod-shell-coin.Enable -- no price broadcast, no .shellcoin");
        return;
    }
    mod_shell_coin::CreateTable();
    uint32 const minutes = std::max<uint32>(1, sConfig.GetIntDefault("mod-shell-coin.AnnounceMinutes", 10));
    mod_shell_coin::g_intervalMs = minutes * 60 * 1000;
    new mod_shell_coin::ShellCoinWorld();
    new mod_shell_coin::ShellCoinCommands();
    sLog.outString("[mod-shell-coin] registered, announce every %u minutes", minutes);
}
