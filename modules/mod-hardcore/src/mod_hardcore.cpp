// The hardcore mode: one life, trade and groups only among hardcore characters.
// The way in is the Mysterious Stranger (creature 81030, script_name
// npc_mysterious_stranger): the reward of quest 80388 "Stay Awhile and Listen..."
// turns the character hardcore (money, items, bank, buyback, received mail and
// group are dropped). The rules are in mod_hardcore_rules.cpp, the death and the
// levels in mod_hardcore_death.cpp, the commands and the chat in
// mod_hardcore_commands.cpp, the status in mod_hardcore_state.cpp; the core only
// fires neutral hooks.
#include "scriptPCH.h"
#include "Config/Config.h"
#include "Mcm/McmHooks.h"
#include "mod_hardcore_internal.h"
#include "../../mod-player-state/src/mod_player_state_api.h"
#include "../../mod-shop/src/mod_shop_api.h"
#include <set>
#include <string>

namespace mod_hardcore
{
    enum
    {
        QUEST_STAY_AWHILE_AND_LISTEN = 80388,
    };

    bool QuestAccept_npc_mysterious_stranger(Player* pPlayer, Creature* pQuestGiver, Quest const* pQuest)
    {
        if (pQuest->GetQuestId() == QUEST_STAY_AWHILE_AND_LISTEN)
        {
            pQuestGiver->HandleEmote(EMOTE_ONESHOT_LAUGH);
            pQuestGiver->MonsterSay("What would misery, frustration, and pain bring you? Fame? Glory?", LANG_UNIVERSAL, pPlayer);
            ChatHandler(pPlayer).SendSysMessage("If you complete this quest you will become mortal. In this mode you only have one life and can only trade and group up with other mortal players. Your bag, bank and mail items will be destroyed.");
        }
        return false;
    }

    bool QuestRewarded_npc_mysterious_stranger(Player* pPlayer, Creature* pQuestGiver, Quest const* pQuest)
    {
        if (pQuest->GetQuestId() == QUEST_STAY_AWHILE_AND_LISTEN)
        {
            pQuestGiver->HandleEmote(EMOTE_ONESHOT_TALK);
            pQuestGiver->MonsterSay("You are aware this won't be easy, now go and stay safe on your journey.", LANG_UNIVERSAL, pPlayer);
            return EnterMode(pPlayer);
        }
        return false;
    }

    // Tortoise Player.h:1138
    constexpr uint32 LOOT_LEDGER_REFUND_TOKENS = 40;
    constexpr uint32 EASTER_EGG_ITEM = 92010;

    // The titles of Tortoise's title system that hardcore characters get (Player.h:811 and :846).
    enum HardcoreTitles : uint8
    {
        TITLE_STILL_ALIVE = 18,
        TITLE_IMMORTAL    = 52,
    };

    // ---- Hardcore titles: Tortoise Player.cpp:25716-25800 (HasTitle, AwardTitle, SendEarnedTitles, ChangeTitle) ----
    // The titles live in `character_titles` (guid, title, active); the active one is PLAYER_BYTES_3 byte 2.
    struct TitleState
    {
        bool loaded = false;
        std::set<uint8> titles;
        uint8 active = 0;
    };

    TitleState& Titles(Player* player)
    {
        TitleState& state = McmObjectData<TitleState>(player, "mod-hardcore.titles");
        if (!state.loaded)
        {
            state.loaded = true;
            std::unique_ptr<QueryResult> result(CharacterDatabase.PQuery("SELECT `title`, `active` FROM `character_titles` WHERE `guid` = %u", player->GetGUIDLow()));
            if (result)
            {
                do
                {
                    Field* fields = result->Fetch();
                    uint8 const title = fields[0].GetUInt8();
                    state.titles.insert(title);
                    if (fields[1].GetUInt8())
                        state.active = title;
                } while (result->NextRow());
            }
        }
        return state;
    }

    bool HasTitle(Player* player, uint8 title)
    {
        return title == 0 || Titles(player).titles.count(title) > 0;
    }

    // Tortoise Player::SendAddonMessage (Player.cpp:25809)
    void SendAddonMessage(Player* player, std::string const& prefix, std::string const& message)
    {
        WorldPacket data;
        std::string const text = prefix + "\t" + message;
        ChatHandler::BuildChatPacket(data, CHAT_MSG_GUILD, text.c_str(), LANG_ADDON, player->GetChatTag(), player->GetObjectGuid(), player->GetName());
        player->GetSession()->SendPacket(&data);
    }

    void SendEarnedTitles(Player* player)
    {
        TitleState& state = Titles(player);
        std::string text = "TW_AVAILABLE_TITLES:0:";
        text += player->GetByteValue(PLAYER_BYTES_3, 2) == 0 ? "1;" : "0;";
        for (uint8 title : state.titles)
            text += std::to_string(title) + ":" + std::to_string(state.active == title ? 1 : 0) + ";";
        text.pop_back();
        SendAddonMessage(player, "TWT_TITLES", text);
    }

    void ChangeTitle(Player* player, uint8 title)
    {
        TitleState& state = Titles(player);
        if (!HasTitle(player, title))
            ChatHandler(player).PSendSysMessage("You have not earned that title.");
        else
        {
            player->SetByteValue(PLAYER_BYTES_3, 2, title);
            state.active = title;
            CharacterDatabase.PExecute("UPDATE `character_titles` SET `active` = 0 WHERE `guid` = %u", player->GetGUIDLow());
            CharacterDatabase.PExecute("UPDATE `character_titles` SET `active` = 1 WHERE `guid` = %u AND `title` = %u", player->GetGUIDLow(), uint32(title));
        }
        SendEarnedTitles(player);
    }

    // A negative title takes the title away (Tortoise: for GMs from .title).
    void AwardTitle(Player* player, int8 title)
    {
        TitleState& state = Titles(player);
        if (title < 0)
        {
            title = -title;
            if (HasTitle(player, uint8(title)))
            {
                state.titles.erase(uint8(title));
                CharacterDatabase.PExecute("DELETE FROM `character_titles` WHERE `guid` = %u AND `title` = %u", player->GetGUIDLow(), uint32(title));
                ChangeTitle(player, 0);
            }
            return;
        }

        if (HasTitle(player, uint8(title)))
            return;

        CharacterDatabase.PExecute("INSERT INTO `character_titles` (`guid`, `title`) VALUES (%u, %u)", player->GetGUIDLow(), uint32(title));
        SendAddonMessage(player, "TWT_TITLES", "newTitle:" + std::to_string(title));
        state.titles.insert(uint8(title));

        // the only title the player has: it is enabled
        if (state.titles.size() == 1)
        {
            ChangeTitle(player, uint8(title));
            return;
        }
        SendEarnedTitles(player);
    }

    // Tortoise Player::HasEarnedTitle, the two hardcore cases (Player.cpp:25557-25570)
    bool HasEarnedHardcoreTitle(Player* player, uint8 title)
    {
        if (HasTitle(player, title))
            return false;
        if (title == TITLE_STILL_ALIVE)
            return player->GetLevel() != PLAYER_MAX_LEVEL && StatusOf(player) == HARDCORE_STATUS_ALIVE;
        if (title == TITLE_IMMORTAL)
            return StatusOf(player) == HARDCORE_STATUS_IMMORTAL;
        return false;
    }

    // ---- Shop refunds for a hardcore character: Tortoise Player.cpp:5942-5996 (death) and 5463-5530 (delete) ----
    // Returns the tokens paid back. Every purchase of the character that is not refunded yet is: an easter egg
    // (92010) costs its price when it was never opened, 40 tokens when it was opened but not given back at the egg
    // refund vendor, nothing when it was; any other item its full price.
    int64 RefundShopPurchases(uint32 accountId, uint32 guidLow, bool& committed)
    {
        committed = true;
        std::vector<std::shared_ptr<ShopLogEntry>> const entries = GetShopLogEntries(accountId);

        uint32 eggCount = 0;
        uint32 refundedEggs = 0;
        std::unique_ptr<QueryResult> eggs(CharacterDatabase.PQuery("SELECT `refunded` FROM `character_egg_loot` WHERE `player_guid` = %u", guidLow));
        if (eggs)
        {
            do
            {
                ++eggCount;
                if (eggs->Fetch()[0].GetUInt32())
                    ++refundedEggs;
            } while (eggs->NextRow());
        }

        int64 totalRefund = 0;
        LoginDatabase.BeginTransaction();
        for (auto const& elem : entries)
        {
            if (elem->charGuid != guidLow || elem->refunded)
                continue;

            if (elem->itemEntry == EASTER_EGG_ITEM)
            {
                if (refundedEggs && eggCount)
                {
                    --refundedEggs;
                    --eggCount;
                }
                else if (eggCount)
                {
                    totalRefund += LOOT_LEDGER_REFUND_TOKENS;
                    --eggCount;
                }
                else
                    totalRefund += elem->itemPrice;
            }
            else
                totalRefund += elem->itemPrice;

            LoginDatabase.PExecute("UPDATE `shop_logs` SET `refunded` = 1 WHERE `id` = %u", elem->id);
        }

        if (totalRefund > 0 && totalRefund < INT_MAX)
            LoginDatabase.PExecute("UPDATE `shop_coins` SET `coins` = `coins` + %i WHERE `id` = %u", int32(totalRefund), accountId);
        committed = LoginDatabase.CommitTransaction();
        return totalRefund;
    }

    class HardcorePlayer : public PlayerScript
    {
    public:
        HardcorePlayer() : PlayerScript("mod-hardcore_player", { PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_SAVE, PLAYERHOOK_ON_LEVEL_CHANGED, PLAYERHOOK_ON_ADDON_MESSAGE }) {}

        void OnLogin(Player* player) override
        {
            // .hcmessages survives the relog: Tortoise keeps it in character_variables (PlayerVariables::HardcoreMessageLevel)
            if (auto level = GetPlayerVariable(player, PlayerVariables::HardcoreMessageLevel))
            {
                int32 const value = atoi(level->c_str());
                if (value > 0)
                    SetMessageLevel(player, value);
            }

            // Tortoise Player.cpp:17269: titles the character has earned and does not have yet
            Titles(player);
            for (uint8 title : { uint8(TITLE_STILL_ALIVE), uint8(TITLE_IMMORTAL) })
                if (HasEarnedHardcoreTitle(player, title))
                    AwardTitle(player, int8(title));
            TitleState& state = Titles(player);
            if (state.active && player->GetByteValue(PLAYER_BYTES_3, 2) != state.active)
                player->SetByteValue(PLAYER_BYTES_3, 2, state.active);
        }

        // A level set with .hcmessages is written with the character; the same row mod-player-state reads.
        void OnSave(Player* player) override
        {
            uint32 const level = MessageLevel(player, 0);
            if (!level)
                return;
            auto saved = GetPlayerVariable(player, PlayerVariables::HardcoreMessageLevel);
            if (saved && uint32(atoi(saved->c_str())) == level)
                return;
            CharacterDatabase.PExecute("REPLACE INTO `character_variables` (`lowGuid`, `variableType`, `value`) VALUES (%u, %u, '%u')",
                player->GetGUIDLow(), uint32(PlayerVariables::HardcoreMessageLevel), level);
            mod_player_state::GetState(player).vars[uint32(PlayerVariables::HardcoreMessageLevel)] = std::to_string(level);
        }

        // Tortoise Player.cpp:3916 "Quick-fix for 'Stay awhile and listen...' (Hardcore Mode)": from level 2 on the
        // entry quest 80388 is taken out of the quest log of every character.
        void OnLevelChanged(Player* player, uint8 /*oldLevel*/) override
        {
            if (player->GetLevel() >= 2)
                player->RemoveQuest(QUEST_STAY_AWHILE_AND_LISTEN);
        }

        // Tortoise ChatHandler.cpp:1432-1458: the title addon asks for the list and picks the active title
        bool OnAddonMessage(Player* from, std::string const& msg) override
        {
            if (!from || !from->GetSession() || !strstr(msg.c_str(), "TW_TITLES"))
                return false;

            if (char const* change = strstr(msg.c_str(), "ChangeTitle:"))
            {
                std::string digits;
                for (char const* p = change + 12; *p && isdigit(uint8(*p)); ++p)
                    digits += *p;
                if (digits.empty() || digits.length() > 3)
                    return true;
                ChangeTitle(from, uint8(std::min(255, atoi(digits.c_str()))));
                return true;
            }
            if (strstr(msg.c_str(), "Titles:List"))
                SendEarnedTitles(from);
            return true;
        }
    };

    uint8 ApiStatusOf(uint32 guidLow) { return StatusOfGuid(guidLow); }
    void ApiSetStatus(Player* player, uint8 status) { if (player) ChangeStatus(player, status); }
    bool ApiSetup(Player* player) { return EnterMode(player); }
    ApiTable const g_api = { sizeof(ApiTable), &ApiStatusOf, &ApiSetStatus, &ApiSetup };

    // The hooks of the core and the query of mod_hardcore_api.h.
    class HardcoreWorld : public WorldScript
    {
    public:
        HardcoreWorld() : WorldScript("mod-hardcore_world", { WORLDHOOK_ON_STARTUP, WORLDHOOK_ON_UPDATE, WORLDHOOK_ON_AFTER_CONFIG_LOAD }) {}

        void OnUpdate(uint32 /*diff*/) override
        {
            OnWorldTick();
        }

        void OnAfterConfigLoad(bool /*reload*/) override
        {
            LoadStateConfig();
        }

        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            if (id == MOD_HARDCORE_API_HOOK)
            {
                if (auto* query = HookArgs<ApiQuery>(args))
                    query->table = &g_api;
                return true;
            }
            if (OnRulesHook(id, args) || OnDeathHook(id, args) || OnCommandsHook(id, args))
                return true;
            if (id == MCM_HOOK_PLAYER_HARDCORE_STATUS && args && args->size >= sizeof(McmHookPlayerHardcoreStatus))
            {
                auto const* hook = static_cast<McmHookPlayerHardcoreStatus const*>(args);
                if (Player* player = static_cast<Player*>(hook->player))
                    OnStatus(player, uint8(hook->old_status), uint8(hook->new_status));
            }
            else if (id == MCM_HOOK_CHAR_DELETE && args && args->size >= sizeof(McmHookCharDelete))
            {
                auto const* hook = static_cast<McmHookCharDelete const*>(args);
                // a hardcore character is always deleted for good (mod_hardcore_death.cpp)
                if (IsHardcoreStatus(StatusOfGuid(hook->guid_low)))
                {
                    bool committed = true;
                    int64 const refund = RefundShopPurchases(hook->account_id, hook->guid_low, committed);
                    if (refund > 0)
                        sLog.outString("[mod-hardcore] character %u of account %u: %lld coins back for deleting it", hook->guid_low, hook->account_id, (long long)refund);
                }
            }
            return false;
        }

    private:
        static void OnStatus(Player* player, uint8 oldStatus, uint8 newStatus)
        {
            // Player::SetupHardcoreMode: Tortoise Player.cpp:25111
            if (oldStatus == HARDCORE_STATUS_NONE && newStatus == HARDCORE_STATUS_ALIVE)
            {
                AwardTitle(player, TITLE_STILL_ALIVE);
                ChangeTitle(player, TITLE_STILL_ALIVE);
            }
            // reaching the top level alive: Tortoise Player.cpp:3883-3886
            else if (newStatus == HARDCORE_STATUS_IMMORTAL)
            {
                if (HasTitle(player, TITLE_STILL_ALIVE))
                    AwardTitle(player, -int8(TITLE_STILL_ALIVE));
                AwardTitle(player, TITLE_IMMORTAL);
                ChangeTitle(player, TITLE_IMMORTAL);
            }
            // the death: the purchases of the character are paid back (Tortoise Player.cpp:5942-5996)
            else if (newStatus == HARDCORE_STATUS_DEAD && player->GetSession())
            {
                bool committed = true;
                int64 const refund = RefundShopPurchases(player->GetSession()->GetAccountId(), player->GetGUIDLow(), committed);
                if (committed)
                {
                    if (refund > 0)
                        sLog.outString("[mod-hardcore] player %s (%u) account %u: %lld coins back for dying", player->GetName(), player->GetGUIDLow(), player->GetSession()->GetAccountId(), (long long)refund);
                    ChatHandler(player).PSendSysMessage("%i tokens have been refunded to your account.", int32(refund));
                }
                else
                    sLog.outError("[mod-hardcore] refund of account %u rolled back", player->GetSession()->GetAccountId());
            }
        }
    };
}

void Addmod_hardcoreScripts()
{
    // conf/mod-hardcore.conf: off, nothing is registered; creature 81030 then
    // gives and rewards quest 80388 without turning anyone hardcore.
    if (!sConfig.GetBoolDefault("mod-hardcore.Enable", true))
    {
        sLog.outString("[mod-hardcore] disabled by mod-hardcore.Enable -- no script registered");
        return;
    }

    // the table the easter egg module writes; the death refund reads it, so it must exist
    CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS `character_egg_loot` (`id` int(10) unsigned NOT NULL, `player_guid` int(10) unsigned NOT NULL, `item_entry` int(10) unsigned NOT NULL, `item_guid` int(10) unsigned NOT NULL, `refunded` tinyint(3) unsigned NOT NULL DEFAULT 0, PRIMARY KEY (`id`), KEY `idx_player` (`player_guid`)) ENGINE=InnoDB DEFAULT CHARSET=utf8");
    CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS `character_titles` (`guid` int(10) unsigned NOT NULL DEFAULT 0, `title` int(10) unsigned NOT NULL DEFAULT 0, `active` tinyint(4) NOT NULL DEFAULT 0, PRIMARY KEY (`guid`, `title`)) ENGINE=InnoDB DEFAULT CHARSET=utf8");
    new mod_hardcore::HardcorePlayer();
    new mod_hardcore::HardcoreWorld();
    mod_hardcore::RegisterRules();
    mod_hardcore::RegisterDeath();
    mod_hardcore::RegisterCommands();

    Script* newscript = new Script;
    newscript->Name = "npc_mysterious_stranger";
    newscript->pQuestAcceptNPC = &mod_hardcore::QuestAccept_npc_mysterious_stranger;
    newscript->pQuestRewardedNPC = &mod_hardcore::QuestRewarded_npc_mysterious_stranger;
    newscript->RegisterSelf();

    sLog.outString("[mod-hardcore] npc_mysterious_stranger registered");
}
