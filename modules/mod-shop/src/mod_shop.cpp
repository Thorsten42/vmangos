// Cash shop over the addon bus (prefix TW_SHOP, guild chat): Balance, Categories, Entries:<category>, Buy:<item>. The catalogue comes
// from world `shop_categories` / `shop_items`; the coins and the purchase log live in the auth database (`shop_coins`, `shop_logs`).
// The queries run on the world thread (no worker thread): a purchase is one UPDATE and one SELECT. `.shop reload` rereads the catalogue.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Chat.h"
#include "WorldSession.h"
#include "Config/Config.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace
{
    struct Entry
    {
        uint32 id, category, item, modelId, displayId, price;
        float x, y, z, rotation;
        std::string cached;
    };
    struct Category { std::string name, icon; std::vector<Entry> items; };

    std::map<uint32, Category> g_categories;
    std::map<uint32, Entry const*> g_byItem;
    uint32 g_region = 0;

    void Load()
    {
        g_categories.clear();
        g_byItem.clear();
        g_region = uint32(sConfig.GetIntDefault("mod-shop.Region", 0));
        std::unique_ptr<QueryResult> cats(WorldDatabase.Query("SELECT `id`, `name`, `icon` FROM `shop_categories`"));
        if (!cats)
            return;
        do
        {
            Field* f = cats->Fetch();
            Category& c = g_categories[f[0].GetUInt32()];
            c.name = f[1].GetCppString();
            c.icon = f[2].GetCppString();
        } while (cats->NextRow());

        std::unique_ptr<QueryResult> items(WorldDatabase.Query("SELECT `id`, `category`, `item`, `model_id`, `item_id`, `price`, `region_locked`, `position_x`, `position_y`, `position_z`, `rotation` FROM `shop_items` ORDER BY `id`"));
        if (!items)
            return;
        std::vector<Entry> all;
        do
        {
            Field* f = items->Fetch();
            Entry e;
            e.id = f[0].GetUInt32(); e.category = f[1].GetUInt32(); e.item = f[2].GetUInt32(); e.modelId = f[3].GetUInt32();
            e.displayId = f[4].GetUInt32(); e.price = f[5].GetUInt32();
            uint32 regionLocked = f[6].GetUInt32();
            e.x = f[7].GetFloat(); e.y = f[8].GetFloat(); e.z = f[9].GetFloat(); e.rotation = f[10].GetFloat();
            if (!e.price || (regionLocked && regionLocked != g_region) || !g_categories.count(e.category) || !sObjectMgr.GetItemPrototype(e.item))
            {
                sLog.outErrorDb("mod-shop: shop item %u skipped (no price, other region, unknown category or item).", e.id);
                continue;
            }
            all.push_back(e);
        } while (items->NextRow());

        for (Entry& e : all)
        {
            if (g_byItem.count(e.item))
                continue;
            ItemPrototype const* proto = sObjectMgr.GetItemPrototype(e.item);
            char buffer[1024];
            snprintf(buffer, sizeof(buffer), "Entries:%u=%u=%s=%u=%s=%u=%u=%u=%.02f=%.02f=%.02f=%.02f=%u=%s=%u",
                e.category, 0, proto->Name1 ? proto->Name1 : "", e.price, proto->Description ? proto->Description : "", e.item, e.modelId, e.displayId,
                e.x, e.y, e.z, e.rotation, 0, "", 0);
            e.cached = buffer;
            Category& c = g_categories[e.category];
            c.items.push_back(e);
        }
        for (auto& c : g_categories)
            for (Entry const& e : c.second.items)
                g_byItem[e.item] = &e;
        sLog.outString("Loaded %u shop categories, %u shop items.", uint32(g_categories.size()), uint32(g_byItem.size()));
    }

    void Send(Player* player, std::string const& message)
    {
        WorldPacket data;
        std::string text = "TW_SHOP\t" + message;
        ChatHandler::BuildChatPacket(data, CHAT_MSG_GUILD, text.c_str(), LANG_ADDON, player->GetChatTag(), player->GetObjectGuid(), player->GetName());
        player->GetSession()->SendPacket(&data);
    }

    int64 Coins(uint32 account)
    {
        std::unique_ptr<QueryResult> result(LoginDatabase.PQuery("SELECT `coins` FROM `shop_coins` WHERE `id` = %u", account));
        return result ? result->Fetch()[0].GetInt32() : 0;
    }

    uint32 ParseNumber(std::string const& msg, char const* after)
    {
        std::size_t pos = msg.find(after);
        if (pos == std::string::npos)
            return 0;
        pos += strlen(after);
        std::string digits;
        while (pos < msg.size() && msg[pos] >= '0' && msg[pos] <= '9' && digits.size() < 9)
            digits += msg[pos++];
        return digits.empty() ? 0 : uint32(std::stoul(digits));
    }

    void Buy(Player* player, uint32 itemId)
    {
        auto itr = g_byItem.find(itemId);
        if (itr == g_byItem.end())
        {
            Send(player, "BuyResult:itemnotinshop");
            return;
        }
        uint32 account = player->GetSession()->GetAccountId();
        uint32 price = itr->second->price;
        ItemPosCountVec dest;
        if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) != EQUIP_ERR_OK)
        {
            Send(player, "BuyResult:bagsfulloralreadyhaveitem");
            return;
        }
        int64 const before = Coins(account);
        if (before < int64(price))
        {
            Send(player, "BuyResult:notenoughtokens");
            return;
        }
        // Direct execution: the balance is settled before the item is granted, so two quick Buy messages cannot both pass.
        LoginDatabase.DirectPExecute("UPDATE `shop_coins` SET `coins` = `coins` - %u WHERE `id` = %u AND `coins` >= %u", price, account, price);
        if (Coins(account) != before - int64(price))
        {
            Send(player, "BuyResult:notenoughtokens");
            return;
        }
        LoginDatabase.PExecute("INSERT INTO `shop_logs` (`time`, `guid`, `account`, `item`, `price`, `refunded`, `realm_id`) VALUES (UNIX_TIMESTAMP(), %u, %u, %u, %u, 0, %u)",
            player->GetGUIDLow(), account, itemId, price, uint32(sConfig.GetIntDefault("RealmID", 1)));
        Item* item = player->StoreNewItem(dest, itemId, true);
        if (!item)
        {
            Send(player, "BuyResult:dberrorcantprocess");
            return;
        }
        player->SendNewItem(item, 1, true, false);
        Send(player, "BuyResult:ok");
        Send(player, "Balance:" + std::to_string(Coins(account)));
    }

    bool HandleReload(ChatHandler* handler, char* /*args*/)
    {
        Load();
        handler->PSendSysMessage("Shop reloaded: %u items.", uint32(g_byItem.size()));
        return true;
    }

    ChatCommand Row(char const* name, uint8 sec, bool console, bool (*fn)(ChatHandler*, char*), char const* help)
    {
        ChatCommand c(name, sec, console, nullptr, help, nullptr);
        c.ModuleHandler = fn;
        return c;
    }
    ChatCommand End() { return ChatCommand(nullptr, 0, false, nullptr, "", nullptr); }

    class ModShopWorld : public WorldScript
    {
    public:
        ModShopWorld() : WorldScript("mod-shop_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override { Load(); }
    };

    class ModShopPlayer : public PlayerScript
    {
    public:
        ModShopPlayer() : PlayerScript("mod-shop_player", { PLAYERHOOK_ON_ADDON_MESSAGE }) {}

        bool OnAddonMessage(Player* from, std::string const& msg) override
        {
            if (!from || !from->GetSession() || !strstr(msg.c_str(), "TW_SHOP"))
                return false;
            if (strstr(msg.c_str(), "Balance"))
                Send(from, "Balance:" + std::to_string(Coins(from->GetSession()->GetAccountId())));
            else if (strstr(msg.c_str(), "Categories"))
            {
                std::string out = "Categories:";
                for (auto const& c : g_categories)
                    out += std::to_string(c.first) + "=0=" + c.second.name + "=" + c.second.icon + ";";
                Send(from, out);
            }
            else if (strstr(msg.c_str(), "Entries:"))
            {
                uint32 category = ParseNumber(msg, "Entries:");
                Send(from, "Entries:" + std::to_string(category) + "=start");
                auto itr = g_categories.find(category);
                if (itr != g_categories.end())
                    for (Entry const& e : itr->second.items)
                        Send(from, e.cached);
                Send(from, "Entries:" + std::to_string(category) + "=end");
            }
            else if (strstr(msg.c_str(), "Buy:"))
            {
                if (uint32 itemId = ParseNumber(msg, "Buy:"))
                    Buy(from, itemId);
            }
            return true;
        }
    };

    class ModShopCommands : public CommandScript
    {
    public:
        ModShopCommands() : CommandScript("mod-shop_commands") {}
        std::vector<ChatCommand> GetCommands() const override
        {
            static ChatCommand sub[] = { Row("reload", SEC_ADMINISTRATOR, true, &HandleReload, "Syntax: .shop reload"), End() };
            static ChatCommand top[] = { ChatCommand("shop", SEC_ADMINISTRATOR, true, nullptr, "", sub), End() };
            return { top[0] };
        }
    };
}

void Addmod_shopScripts()
{
    if (!sConfig.GetBoolDefault("mod-shop.Enable", true))
        return;
    new ModShopWorld();
    new ModShopPlayer();
    new ModShopCommands();
}
