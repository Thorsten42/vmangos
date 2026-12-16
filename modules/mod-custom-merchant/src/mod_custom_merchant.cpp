// Custom merchant over the addon bus (prefix TW_Merchant, guild chat, JSON): a creature with rows in `custom_merchant` sells items for
// item barter, honor and arena (conquest) points, gated by an optional condition. `itemextendedcost` gives the prices.
// This core has no spendable honor / conquest points: the module keeps them in `character_merchant_currency` (guid, honor, conquest);
// a GM grants them with `.merchantcurrency <honor> <conquest>` on the selected player. Items use no copper.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Mcm/McmHooks.h"
#include "Chat.h"
#include "Conditions.h"
#include "HonorMgr.h"

#include <array>
#include <map>
#include <string>
#include <vector>

namespace
{
    struct Cost { uint32 item = 0, count = 0; };
    struct Row
    {
        uint32 id = 0, entry = 0, item = 0, count = 1, conditionId = 0, honor = 0, conquest = 0;
        std::array<Cost, 5> costs;
    };

    std::map<uint32, std::vector<Row>> g_byEntry;
    std::map<uint32, Row const*> g_byId;

    void Load()
    {
        g_byEntry.clear();
        g_byId.clear();
        std::unique_ptr<QueryResult> result(WorldDatabase.Query(
            "SELECT cm.`id`, cm.`entry`, cm.`item`, cm.`count`, cm.`condition_id`, IFNULL(iec.`costHonour`, 0), IFNULL(iec.`costArena`, 0), "
            "IFNULL(iec.`requiredItem1`, 0), IFNULL(iec.`requiredItem2`, 0), IFNULL(iec.`requiredItem3`, 0), IFNULL(iec.`requiredItem4`, 0), IFNULL(iec.`requiredItem5`, 0), "
            "IFNULL(iec.`requiredItemCount1`, 0), IFNULL(iec.`requiredItemCount2`, 0), IFNULL(iec.`requiredItemCount3`, 0), IFNULL(iec.`requiredItemCount4`, 0), IFNULL(iec.`requiredItemCount5`, 0) "
            "FROM `custom_merchant` cm LEFT JOIN `itemextendedcost` iec ON iec.`id` = cm.`extendedcost` ORDER BY cm.`entry`, cm.`slot`, cm.`id`"));
        if (!result)
            return;
        uint32 count = 0;
        do
        {
            Field* f = result->Fetch();
            Row r;
            r.id = f[0].GetUInt32(); r.entry = f[1].GetUInt32(); r.item = f[2].GetUInt32(); r.count = f[3].GetUInt32();
            r.conditionId = f[4].GetUInt32(); r.honor = f[5].GetUInt32(); r.conquest = f[6].GetUInt32();
            for (uint32 i = 0; i < 5; ++i) { r.costs[i].item = f[7 + i].GetUInt32(); r.costs[i].count = f[12 + i].GetUInt32(); }
            if (!r.id || !r.entry || !r.count || !sObjectMgr.GetCreatureTemplate(r.entry) || !sObjectMgr.GetItemPrototype(r.item) || g_byId.count(r.id))
            {
                sLog.outErrorDb("custom_merchant: row %u ignored (bad entry, item, count or duplicate id).", r.id);
                continue;
            }
            g_byEntry[r.entry].push_back(r);
            ++count;
        } while (result->NextRow());
        for (auto& e : g_byEntry)
            for (Row const& r : e.second)
                g_byId[r.id] = &r;
        sLog.outString("Loaded %u custom merchant items.", count);
    }

    void Currency(Player* player, uint32& honor, uint32& conquest)
    {
        honor = conquest = 0;
        std::unique_ptr<QueryResult> r(CharacterDatabase.PQuery("SELECT `honor`, `conquest` FROM `character_merchant_currency` WHERE `guid` = %u", player->GetGUIDLow()));
        if (r) { honor = r->Fetch()[0].GetUInt32(); conquest = r->Fetch()[1].GetUInt32(); }
    }

    void Send(Player* player, std::string const& json)
    {
        WorldPacket data;
        std::string text = "TW_Merchant\t" + json;
        ChatHandler::BuildChatPacket(data, CHAT_MSG_GUILD, text.c_str(), LANG_ADDON, player->GetChatTag(), player->GetObjectGuid(), player->GetName());
        player->GetSession()->SendPacket(&data);
    }

    void SendCurrency(Player* player, char const* command)
    {
        uint32 honor, conquest;
        Currency(player, honor, conquest);
        Send(player, std::string("{\"command\":\"") + command + "\",\"totalHonor\":" + std::to_string(honor) + ",\"totalArena\":" + std::to_string(conquest) + "}");
    }

    bool CanUse(Player* player, Creature* creature, Row const& row)
    {
        ItemPrototype const* proto = sObjectMgr.GetItemPrototype(row.item);
        if (!proto)
            return false;
        uint32 faction = proto->RequiredReputationFaction;
        if (!faction && proto->RequiredReputationRank > 0)
            faction = creature->GetFactionTemplateId();
        if (uint32(player->GetReputationRank(faction)) < proto->RequiredReputationRank)
            return false;
        if (proto->RequiredHonorRank && (player->GetHonorMgr().GetRank().rank < uint8(proto->RequiredHonorRank) || player->GetLevel() < proto->RequiredLevel))
            return false;
        if (row.conditionId && !player->IsGameMaster() && !IsConditionSatisfied(row.conditionId, player, creature->GetMap(), creature, CONDITION_FROM_VENDOR))
            return false;
        return true;
    }

    bool Visible(Player* player, Row const& row)
    {
        ItemPrototype const* proto = sObjectMgr.GetItemPrototype(row.item);
        if (!proto)
            return false;
        if (player->IsGameMaster())
            return true;
        if ((proto->AllowableClass & player->GetClassMask()) == 0 && proto->Bonding == BIND_WHEN_PICKED_UP)
            return false;
        return (proto->AllowableRace & player->GetRaceMask()) != 0;
    }

    void SendList(Player* player, Creature* creature)
    {
        auto itr = g_byEntry.find(creature->GetEntry());
        if (itr == g_byEntry.end())
            return;
        std::vector<Row const*> rows;
        for (Row const& r : itr->second)
            if (Visible(player, r))
                rows.push_back(&r);
        for (std::size_t begin = 0; begin < rows.size(); begin += 8)
        {
            std::string json = "{\"command\":\"itemBatch\",\"items\":[";
            for (std::size_t i = begin; i < rows.size() && i < begin + 8; ++i)
            {
                Row const& r = *rows[i];
                if (i > begin) json += ",";
                json += "{\"id\":" + std::to_string(r.id) + ",\"item_id\":" + std::to_string(r.item) + ",\"cost\":0,\"count\":" + std::to_string(r.count) + ",\"ext_cost\":[";
                uint32 n = 0;
                if (r.honor) { json += "{\"type\":2,\"value\":" + std::to_string(r.honor) + "}"; ++n; }
                if (r.conquest) { json += std::string(n ? "," : "") + "{\"type\":3,\"value\":" + std::to_string(r.conquest) + "}"; ++n; }
                for (Cost const& c : r.costs)
                    if (c.item && c.count) { json += std::string(n ? "," : "") + "{\"type\":1,\"value\":" + std::to_string(c.item) + ",\"amount\":" + std::to_string(c.count) + "}"; ++n; }
                json += "],\"ext_cost_count\":" + std::to_string(n) + ",\"can_use\":" + (CanUse(player, creature, r) ? "true" : "false") + "}";
            }
            json += "]}";
            Send(player, json);
        }
    }

    void Buy(Player* player, Creature* creature, uint32 id)
    {
        auto itr = g_byId.find(id);
        if (itr == g_byId.end() || itr->second->entry != creature->GetEntry() || !Visible(player, *itr->second))
        {
            player->SendBuyError(BUY_ERR_CANT_FIND_ITEM, creature, 0, 0);
            return;
        }
        Row const& r = *itr->second;
        if (!CanUse(player, creature, r))
        {
            player->SendBuyError(BUY_ERR_RANK_REQUIRE, creature, r.item, 0);
            return;
        }
        uint32 honor, conquest;
        Currency(player, honor, conquest);
        bool enough = r.honor <= honor && r.conquest <= conquest;
        for (Cost const& c : r.costs)
            if (c.item && c.count && !player->HasItemCount(c.item, c.count))
                enough = false;
        if (!enough)
        {
            player->SendBuyError(BUY_ERR_NOT_ENOUGHT_MONEY, creature, r.item, 0);
            return;
        }
        ItemPosCountVec dest;
        InventoryResult msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, r.item, r.count);
        if (msg != EQUIP_ERR_OK)
        {
            player->SendEquipError(msg, nullptr, nullptr, r.item);
            return;
        }
        if (r.honor || r.conquest)
        {
            // Direct execution with a balance guard: the currency is settled before anything is granted or taken.
            CharacterDatabase.DirectPExecute("UPDATE `character_merchant_currency` SET `honor` = `honor` - %u, `conquest` = `conquest` - %u WHERE `guid` = %u AND `honor` >= %u AND `conquest` >= %u",
                r.honor, r.conquest, player->GetGUIDLow(), r.honor, r.conquest);
            uint32 honorAfter, conquestAfter;
            Currency(player, honorAfter, conquestAfter);
            if (honorAfter != honor - r.honor || conquestAfter != conquest - r.conquest)
            {
                player->SendBuyError(BUY_ERR_NOT_ENOUGHT_MONEY, creature, r.item, 0);
                return;
            }
        }
        for (Cost const& c : r.costs)
            if (c.item && c.count)
                player->DestroyItemCount(c.item, c.count, true);
        Item* item = player->StoreNewItem(dest, r.item, true);
        if (!item)
            return;
        player->SendNewItem(item, r.count, true, false);
        SendCurrency(player, "update");
    }

    ChatCommand Row(char const* name, uint8 sec, bool console, bool (*fn)(ChatHandler*, char*), char const* help)
    {
        ChatCommand c(name, sec, console, nullptr, help, nullptr);
        c.ModuleHandler = fn;
        return c;
    }

    bool HandleGrant(ChatHandler* handler, char* args)
    {
        Player* me = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        Player* target = me ? ObjectAccessor::FindPlayer(me->GetSelectionGuid()) : nullptr;
        uint32 honor = 0, conquest = 0;
        if (!target || !args || sscanf(args, "%u %u", &honor, &conquest) < 1)
        {
            handler->SendSysMessage("Syntax: .merchantcurrency <honor> [conquest] (on the selected player)");
            return true;
        }
        CharacterDatabase.PExecute("INSERT INTO `character_merchant_currency` (`guid`, `honor`, `conquest`) VALUES (%u, %u, %u) ON DUPLICATE KEY UPDATE `honor` = `honor` + %u, `conquest` = `conquest` + %u",
            target->GetGUIDLow(), honor, conquest, honor, conquest);
        handler->PSendSysMessage("Granted %u honor and %u conquest points.", honor, conquest);
        return true;
    }

    std::map<uint32, ObjectGuid> g_talking;   // player guid low -> the creature whose gossip he opened

    class MerchantWorld : public WorldScript
    {
    public:
        MerchantWorld() : WorldScript("mod-custom-merchant_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override { Load(); }
        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            if (id != MCM_HOOK_PLAYER_GOSSIP_HELLO)
                return false;
            auto const* h = static_cast<McmHookPlayerGossipHello const*>(args);
            g_talking[static_cast<Player*>(h->player)->GetGUIDLow()] = static_cast<Creature*>(h->creature)->GetObjectGuid();
            return true;
        }
    };

    class MerchantPlayer : public PlayerScript
    {
    public:
        MerchantPlayer() : PlayerScript("mod-custom-merchant_player", { PLAYERHOOK_ON_ADDON_MESSAGE, PLAYERHOOK_ON_LOGOUT }) {}
        void OnLogout(Player* player) override { g_talking.erase(player->GetGUIDLow()); }

        bool OnAddonMessage(Player* from, std::string const& msg) override
        {
            static char const prefix[] = "TW_Merchant\t";
            if (!from || !from->GetSession() || msg.compare(0, sizeof(prefix) - 1, prefix) != 0)
                return false;
            std::string payload = msg.substr(sizeof(prefix) - 1);
            auto itr = g_talking.find(from->GetGUIDLow());
            if (itr == g_talking.end())
                return true;
            Creature* creature = from->GetNPCIfCanInteractWith(itr->second, UNIT_NPC_FLAG_NONE);
            if (!creature || !g_byEntry.count(creature->GetEntry()))
                return true;
            // the three commands are flat JSON: {"command":"show"|"update"|"buy","idx":<id>}
            if (payload.find("\"show\"") != std::string::npos)
            {
                SendList(from, creature);
                SendCurrency(from, "show");
            }
            else if (payload.find("\"update\"") != std::string::npos)
                SendCurrency(from, "update");
            else if (payload.find("\"buy\"") != std::string::npos)
            {
                std::size_t pos = payload.find("\"idx\"");
                if (pos != std::string::npos && (pos = payload.find(':', pos)) != std::string::npos)
                {
                    char const* digits = payload.c_str() + pos + 1;
                    while (*digits == ' ')
                        ++digits;
                    if (*digits >= '0' && *digits <= '9')
                        Buy(from, creature, uint32(strtoul(digits, nullptr, 10)));
                }
            }
            return true;
        }
    };

    class MerchantCommands : public CommandScript
    {
    public:
        MerchantCommands() : CommandScript("mod-custom-merchant_commands") {}
        std::vector<ChatCommand> GetCommands() const override
        {
            return { Row("merchantcurrency", SEC_GAMEMASTER, false, &HandleGrant, "Syntax: .merchantcurrency <honor> [conquest]") };
        }
    };
}

void Addmod_custom_merchantScripts()
{
    new MerchantWorld();
    new MerchantPlayer();
    new MerchantCommands();
}
