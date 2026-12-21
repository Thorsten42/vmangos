// SPDX-License-Identifier: GPL-2.0-or-later
// Transmogrification (TW_TRANSMOG addon protocol). A character learns the appearance of every item it equips; a Fashion Coin
// (item 51217) lets it show a learned appearance on an equipped item of a compatible type. The appearance is stored per item
// instance (`mod_transmog_item`) and shown by changing the entry the core writes into PLAYER_VISIBLE_ITEM_* (McmRegisterVisibleItemEntry);
// no clone item templates exist, the client sees the source item's own entry.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Mcm/McmExtensions.h"
#include "Mcm/McmHooks.h"
#include "Chat.h"
#include <cstdlib>
#include <cstring>
#include <memory>

#include <map>
#include <set>
#include <unordered_map>
#include <vector>

namespace
{
    uint32 const FASHION_COIN = 51217;

    struct Applied { uint32 owner; uint32 source; };
    std::unordered_map<uint32, Applied> g_applied;                 // item guid low -> appearance
    std::unordered_map<uint32, std::set<uint32>> g_collection;     // character guid low -> learned item entries

    uint8 const Slots[] =
    {
        EQUIPMENT_SLOT_HEAD, EQUIPMENT_SLOT_SHOULDERS, EQUIPMENT_SLOT_BODY, EQUIPMENT_SLOT_CHEST, EQUIPMENT_SLOT_WAIST,
        EQUIPMENT_SLOT_LEGS, EQUIPMENT_SLOT_FEET, EQUIPMENT_SLOT_WRISTS, EQUIPMENT_SLOT_HANDS, EQUIPMENT_SLOT_BACK,
        EQUIPMENT_SLOT_MAINHAND, EQUIPMENT_SLOT_OFFHAND, EQUIPMENT_SLOT_RANGED, EQUIPMENT_SLOT_TABARD
    };

    uint8 ClientSlot(uint8 s)
    {
        switch (s)
        {
            case EQUIPMENT_SLOT_HEAD: return 1;
            case EQUIPMENT_SLOT_SHOULDERS: return 3;
            case EQUIPMENT_SLOT_BODY: return 4;
            case EQUIPMENT_SLOT_CHEST: return 5;
            case EQUIPMENT_SLOT_WAIST: return 6;
            case EQUIPMENT_SLOT_LEGS: return 7;
            case EQUIPMENT_SLOT_FEET: return 8;
            case EQUIPMENT_SLOT_WRISTS: return 9;
            case EQUIPMENT_SLOT_HANDS: return 10;
            case EQUIPMENT_SLOT_BACK: return 15;
            case EQUIPMENT_SLOT_MAINHAND: return 16;
            case EQUIPMENT_SLOT_OFFHAND: return 17;
            case EQUIPMENT_SLOT_RANGED: return 18;
            case EQUIPMENT_SLOT_TABARD: return 19;
        }
        return 0;
    }

    bool Transmoggable(ItemPrototype const* p)
    {
        switch (p->InventoryType)
        {
            case INVTYPE_HEAD: case INVTYPE_SHOULDERS: case INVTYPE_BODY: case INVTYPE_CHEST: case INVTYPE_WAIST: case INVTYPE_LEGS:
            case INVTYPE_FEET: case INVTYPE_WRISTS: case INVTYPE_HANDS: case INVTYPE_CLOAK: case INVTYPE_ROBE: case INVTYPE_TABARD:
            case INVTYPE_SHIELD: case INVTYPE_HOLDABLE:
                if (p->Class == ITEM_CLASS_WEAPON)
                    return false;
                return true;
            default:
                break;
        }
        if (p->Class != ITEM_CLASS_WEAPON)
            return false;
        switch (p->SubClass)
        {
            case ITEM_SUBCLASS_WEAPON_AXE: case ITEM_SUBCLASS_WEAPON_AXE2: case ITEM_SUBCLASS_WEAPON_BOW: case ITEM_SUBCLASS_WEAPON_GUN:
            case ITEM_SUBCLASS_WEAPON_MACE: case ITEM_SUBCLASS_WEAPON_MACE2: case ITEM_SUBCLASS_WEAPON_POLEARM: case ITEM_SUBCLASS_WEAPON_SWORD:
            case ITEM_SUBCLASS_WEAPON_SWORD2: case ITEM_SUBCLASS_WEAPON_STAFF: case ITEM_SUBCLASS_WEAPON_FIST: case ITEM_SUBCLASS_WEAPON_MISC:
            case ITEM_SUBCLASS_WEAPON_DAGGER: case ITEM_SUBCLASS_WEAPON_CROSSBOW: case ITEM_SUBCLASS_WEAPON_WAND:
                return true;
        }
        return false;
    }

    bool ChestOrRobe(uint32 t) { return t == INVTYPE_CHEST || t == INVTYPE_ROBE; }
    bool OneHand(uint32 s) { return s == ITEM_SUBCLASS_WEAPON_AXE || s == ITEM_SUBCLASS_WEAPON_MACE || s == ITEM_SUBCLASS_WEAPON_SWORD; }
    bool TwoHand(uint32 s) { return s == ITEM_SUBCLASS_WEAPON_AXE2 || s == ITEM_SUBCLASS_WEAPON_MACE2 || s == ITEM_SUBCLASS_WEAPON_SWORD2; }

    bool ValidFor(ItemPrototype const* src, ItemPrototype const* dest)
    {
        if (!src || !dest)
            return false;
        if (src->Class == ITEM_CLASS_WEAPON && dest->Class == ITEM_CLASS_WEAPON)
        {
            if (dest->SubClass == ITEM_SUBCLASS_WEAPON_FIST && src->SubClass == ITEM_SUBCLASS_WEAPON_FIST)
            {
                if (dest->InventoryType == INVTYPE_WEAPON || dest->InventoryType == INVTYPE_WEAPONMAINHAND)
                    return src->InventoryType == INVTYPE_WEAPON || src->InventoryType == INVTYPE_WEAPONMAINHAND;
                if (dest->InventoryType == INVTYPE_WEAPONOFFHAND)
                    return src->InventoryType == INVTYPE_WEAPONOFFHAND;
            }
            if (dest->InventoryType == INVTYPE_RANGED || dest->InventoryType == INVTYPE_RANGEDRIGHT)
                return dest->InventoryType == src->InventoryType && dest->SubClass == src->SubClass;
            if (dest->SubClass == ITEM_SUBCLASS_WEAPON_DAGGER) return src->SubClass == ITEM_SUBCLASS_WEAPON_DAGGER;
            if (dest->SubClass == ITEM_SUBCLASS_WEAPON_STAFF) return src->SubClass == ITEM_SUBCLASS_WEAPON_STAFF;
            if (dest->SubClass == ITEM_SUBCLASS_WEAPON_POLEARM) return src->SubClass == ITEM_SUBCLASS_WEAPON_POLEARM;
            if (OneHand(dest->SubClass)) return OneHand(src->SubClass);
            if (TwoHand(dest->SubClass)) return TwoHand(src->SubClass);
            return false;
        }
        if (ChestOrRobe(dest->InventoryType))
            return ChestOrRobe(src->InventoryType);
        return src->InventoryType == dest->InventoryType;
    }

    // an appearance is known when the character learned any item with the same display, class and subclass
    bool Has(Player* p, uint32 entry)
    {
        ItemPrototype const* n = sObjectMgr.GetItemPrototype(entry);
        if (!n)
            return true;
        for (uint32 id : g_collection[p->GetGUIDLow()])
        {
            ItemPrototype const* c = sObjectMgr.GetItemPrototype(id);
            if (c && c->DisplayInfoID == n->DisplayInfoID && c->Class == n->Class && c->SubClass == n->SubClass)
                return true;
        }
        return false;
    }

    void Send(Player* player, std::string const& message)
    {
        WorldPacket data;
        std::string text = "TW_TRANSMOG\t" + message;
        ChatHandler::BuildChatPacket(data, CHAT_MSG_GUILD, text.c_str(), LANG_ADDON, player->GetChatTag(), player->GetObjectGuid(), player->GetName());
        player->GetSession()->SendPacket(&data);
    }

    void Learn(Player* p, uint32 entry)
    {
        ItemPrototype const* proto = sObjectMgr.GetItemPrototype(entry);
        if (!proto || !Transmoggable(proto) || Has(p, entry))
            return;
        g_collection[p->GetGUIDLow()].insert(entry);
        CharacterDatabase.PExecute("INSERT IGNORE INTO `character_transmogs` (`guid`, `itemId`) VALUES (%u, %u)", p->GetGUIDLow(), entry);
        Send(p, "NewTransmog:" + std::to_string(entry));
    }

    uint32 VisibleEntry(Item const* item, uint32 entry)
    {
        auto itr = g_applied.find(item->GetGUIDLow());
        return itr == g_applied.end() ? entry : itr->second.source;
    }

    void Refresh(Player* p, uint8 slot)
    {
        if (Item* item = p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            p->SetVisibleItemSlot(slot, item);
    }

    // fields of a "Command:a:b:c" text, starting at the command
    std::vector<std::string> Fields(std::string const& msg, char const* command)
    {
        std::vector<std::string> out;
        std::size_t pos = msg.find(command);
        if (pos == std::string::npos)
            return out;
        std::string rest = msg.substr(pos);
        std::size_t start = 0;
        while (true)
        {
            std::size_t c = rest.find(':', start);
            out.push_back(rest.substr(start, c == std::string::npos ? std::string::npos : c - start));
            if (c == std::string::npos)
                break;
            start = c + 1;
        }
        return out;
    }

    // 0 ok, 1 no item, 2 bad slot, 3 not learned, 4 no source, 5 not valid, 11 no coin
    uint8 Apply(Player* p, uint8 slot, uint32 sourceEntry)
    {
        if (slot >= EQUIPMENT_SLOT_END)
            return 2;
        Item* dest = p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        if (!dest || !dest->GetProto())
            return 1;
        if (sourceEntry)
        {
            if (!p->HasItemCount(FASHION_COIN, 1))
                return 11;
            if (!Has(p, sourceEntry))
                return 3;
            ItemPrototype const* src = sObjectMgr.GetItemPrototype(sourceEntry);
            if (!src)
                return 4;
            if (!ValidFor(src, dest->GetProto()))
                return 5;
            p->DestroyItemCount(FASHION_COIN, 1, true);
            g_applied[dest->GetGUIDLow()] = { p->GetGUIDLow(), sourceEntry };
            CharacterDatabase.PExecute("REPLACE INTO `mod_transmog_item` (`item_guid`, `owner_guid`, `source_item`) VALUES (%u, %u, %u)",
                dest->GetGUIDLow(), p->GetGUIDLow(), sourceEntry);
            if (!dest->IsSoulBound())
                dest->SetBinding(true);
        }
        else
        {
            g_applied.erase(dest->GetGUIDLow());
            CharacterDatabase.PExecute("DELETE FROM `mod_transmog_item` WHERE `item_guid` = %u", dest->GetGUIDLow());
        }
        Refresh(p, slot);
        dest->SetState(ITEM_CHANGED, p);
        return 0;
    }

    std::string Status(Player* p)
    {
        std::string s;
        for (uint8 slot : Slots)
        {
            Item* item = p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            auto itr = item ? g_applied.find(item->GetGUIDLow()) : g_applied.end();
            if (itr != g_applied.end())
                s += std::to_string(ClientSlot(slot)) + ":" + std::to_string(itr->second.source) + ",";
            else
                s += "0:0,";
        }
        s.pop_back();
        return s;
    }

    void SendAvailable(Player* p, uint8 clientSlot, uint32 destEntry)
    {
        ItemPrototype const* dest = sObjectMgr.GetItemPrototype(destEntry);
        if (!dest)
        {
            Send(p, "SendAvailableTransmogs:Error:CantFindProto");
            return;
        }
        std::vector<uint32> list;
        for (uint32 id : g_collection[p->GetGUIDLow()])
            if (ValidFor(sObjectMgr.GetItemPrototype(id), dest))
                list.push_back(id);
        uint32 const total = uint32(list.size());
        if (list.empty())
            list.push_back(0);
        std::string head = "AvailableTransmogs:" + std::to_string(clientSlot) + ":" + std::to_string(total) + ":";
        Send(p, head + "start");
        std::string msg = head;
        bool any = false;
        for (uint32 id : list)
        {
            msg += std::to_string(id) + ":";
            any = true;
            if (msg.length() > 1000)
            {
                msg.pop_back();
                Send(p, msg);
                msg = head;
                any = false;
            }
        }
        if (any)
        {
            msg.pop_back();
            Send(p, msg);
        }
        Send(p, head + "end");
    }

    // The appearance of itemId is gone: out of the collection (memory and character_transmogs) and off every item of the player
    // that shows it (mod_transmog_item); an equipped one is redrawn.
    void RemoveAppearance(Player* p, uint32 itemId)
    {
        uint32 const guid = p->GetGUIDLow();
        g_collection[guid].erase(itemId);
        CharacterDatabase.PExecute("DELETE FROM `character_transmogs` WHERE `guid` = %u AND `itemId` = %u", guid, itemId);

        std::vector<uint32> items;
        for (auto const& entry : g_applied)
            if (entry.second.owner == guid && entry.second.source == itemId)
                items.push_back(entry.first);
        for (uint32 itemGuid : items)
        {
            g_applied.erase(itemGuid);
            CharacterDatabase.PExecute("DELETE FROM `mod_transmog_item` WHERE `item_guid` = %u", itemGuid);
            if (Item* item = p->GetItemByGuid(ObjectGuid(HIGHGUID_ITEM, itemGuid)))
            {
                item->SetState(ITEM_CHANGED, p);
                if (item->IsEquipped())
                    Refresh(p, uint8(item->GetSlot()));
            }
        }
    }

    class TransmogPlayer : public PlayerScript
    {
    public:
        TransmogPlayer() : PlayerScript("mod-transmog_player", { PLAYERHOOK_ON_ADDON_MESSAGE, PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_LOGOUT }) {}

        void OnLogin(Player* p) override
        {
            uint32 guid = p->GetGUIDLow();
            std::set<uint32>& coll = g_collection[guid];
            coll.clear();
            if (std::unique_ptr<QueryResult> r{ CharacterDatabase.PQuery("SELECT `itemId` FROM `character_transmogs` WHERE `guid` = %u", guid) })
                do coll.insert(r->Fetch()[0].GetUInt32()); while (r->NextRow());
            if (std::unique_ptr<QueryResult> r{ CharacterDatabase.PQuery("SELECT `item_guid`, `source_item` FROM `mod_transmog_item` WHERE `owner_guid` = %u", guid) })
                do
                {
                    Field* f = r->Fetch();
                    g_applied[f[0].GetUInt32()] = { guid, f[1].GetUInt32() };
                } while (r->NextRow());
            for (uint8 slot : Slots)
                Refresh(p, slot);
        }

        void OnLogout(Player* p) override
        {
            uint32 guid = p->GetGUIDLow();
            g_collection.erase(guid);
            for (auto itr = g_applied.begin(); itr != g_applied.end();)
                itr = itr->second.owner == guid ? g_applied.erase(itr) : ++itr;
        }

        bool OnAddonMessage(Player* from, std::string const& msg) override
        {
            if (!from || !from->GetSession() || !strstr(msg.c_str(), "TW_TRANSMOG"))
                return false;
            if (strstr(msg.c_str(), "DoTransmog:"))
            {
                auto f = Fields(msg, "DoTransmog:");
                if (f.size() != 4)
                    Send(from, "DoTransmog:Error:WrongSyntax(" + msg + ")");
                else
                    Send(from, "TransmogResult:" + f[1] + ":" + f[3] + ":" + std::to_string(Apply(from, uint8(atoi(f[1].c_str())), uint32(atoi(f[2].c_str())))));
            }
            else if (strstr(msg.c_str(), "ResetTransmog:"))
            {
                auto f = Fields(msg, "ResetTransmog:");
                if (f.size() != 3)
                    Send(from, "ResetTransmog:Error:WrongSyntax(" + msg + ")");
                else
                    Send(from, "ResetResult:" + f[1] + ":" + f[2] + ":" + std::to_string(Apply(from, uint8(atoi(f[1].c_str())), 0)));
            }
            else if (strstr(msg.c_str(), "GetAvailableTransmogsItemIDs:"))
            {
                auto f = Fields(msg, "GetAvailableTransmogsItemIDs:");
                if (f.size() != 4)
                    Send(from, "GetAvailableTransmogsItemIDs:Error:WrongSyntax(" + msg + ")");
                else
                    SendAvailable(from, uint8(atoi(f[1].c_str())), uint32(atoi(f[3].c_str())));
            }
            else if (strstr(msg.c_str(), "GetTransmogStatus"))
                Send(from, "TransmogStatus:" + Status(from));
            else if (strstr(msg.c_str(), "GetSetsStatus:"))
                Send(from, "SetsStatus:1");
            return true;
        }
    };

    class TransmogWorld : public WorldScript
    {
    public:
        TransmogWorld() : WorldScript("mod-transmog_world") {}

        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            if (id == MCM_HOOK_PLAYER_REMOVE_TRANSMOGS_TO_ITEM && args->size >= sizeof(McmHookPlayerRemoveTransmogs))
            {
                // an item was refunded: its appearance leaves the collection and every item that shows it goes back to its own look
                McmHookPlayerRemoveTransmogs const* h = static_cast<McmHookPlayerRemoveTransmogs const*>(args);
                if (Player* p = static_cast<Player*>(h->player))
                    RemoveAppearance(p, h->item_id);
                return true;
            }
            if (id != MCM_HOOK_PLAYER_EQUIP_ITEM || args->size < sizeof(McmHookPlayerEquipItem))
                return false;
            McmHookPlayerEquipItem const* h = static_cast<McmHookPlayerEquipItem const*>(args);
            Player* p = static_cast<Player*>(h->player);
            Item* item = static_cast<Item*>(h->item);
            if (p && item && g_collection.count(p->GetGUIDLow()))
                Learn(p, item->GetEntry());
            return false;
        }
    };

    bool HandleClear(ChatHandler* handler, char* /*args*/)
    {
        Player* me = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        Player* target = me ? ObjectAccessor::FindPlayer(me->GetSelectionGuid()) : nullptr;
        if (!target)
            return false;
        uint32 guid = target->GetGUIDLow();
        g_collection[guid].clear();
        CharacterDatabase.PExecute("DELETE FROM `character_transmogs` WHERE `guid` = %u", guid);
        handler->PSendSysMessage("Transmog collection of %s cleared.", target->GetName());
        return true;
    }

    ChatCommand Row(char const* name, uint8 sec, bool console, bool (*fn)(ChatHandler*, char*), char const* help)
    {
        ChatCommand c(name, sec, console, nullptr, help, nullptr);
        c.ModuleHandler = fn;
        return c;
    }

    ChatCommand End() { return ChatCommand(nullptr, 0, false, nullptr, "", nullptr); }

    class TransmogCommands : public CommandScript
    {
    public:
        TransmogCommands() : CommandScript("mod-transmog_commands") {}
        std::vector<ChatCommand> GetCommands() const override
        {
            static ChatCommand sub[] = { Row("clear", SEC_GAMEMASTER, false, &HandleClear, "Syntax: .transmog clear"), End() };
            static ChatCommand top[] = { ChatCommand("transmog", SEC_GAMEMASTER, false, nullptr, "", sub), End() };
            return { top[0] };
        }
    };
}

void Addmod_transmogScripts()
{
    new TransmogPlayer();
    new TransmogWorld();
    new TransmogCommands();
    McmRegisterVisibleItemEntry(&VisibleEntry);
}
