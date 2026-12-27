/* The hunt for the Gemstone of Zhan in the Tower of Karazhan (quest 41395, part of the chain for
 * the Scepter of Medivh). Ghosts and furniture trade one hidden item for the next until the three
 * shards for the Pedestal Plaque are found. TortoiseWoW has the items and most of the texts, but no
 * script. Order, trades and the missing texts come from a recording of the original raid.
 */

#include "scriptPCH.h"
#include "Language.h"

namespace
{
struct Trade
{
    uint32 entry;       // the ghost or the object
    bool isObject;
    uint32 needs;       // shown to the owner of this item, who keeps it
    uint32 gives;
    uint32 greeting;    // npc_text
    uint32 option;      // broadcast_text
    uint32 answer;      // npc_text, 0 closes the window
};

Trade const TRADES[] =
{
    { 2020120, true,  41434, 41435, 9200010, 9200011, 0 },        // Observatory Wardrobe: rusty key, coat
    { 62002,   false, 41435, 41436, 62002,   9200012, 9200013 },  // Wilbert Astray: coat, book
    { 2020121, true,  41436, 41437, 9200014, 9200015, 0 },        // Inconspicuous Pedestal: book, magnifying glass
    { 62001,   false, 41437, 41438, 62001,   9200016, 9200017 },  // Horatio Millstein: glass, stone tooth
    { 2020117, true,  60955, 41431, 9200018, 9200019, 0 },        // Half-empty Fruitbowl: Tel'Abim banana, ring
    { 2020123, true,  4471,  41440, 9200020, 9200021, 0 },        // Cold Campfire: flint and tinder, crystal
    { 61997,   false, 41431, 41432, 61997,   9200022, 9200023 },  // Amaldea Clotilde: ring, dagger
    { 2020118, true,  41432, 41433, 9200024, 9200025, 0 },        // Ordinary Painting: dagger, Palatinate Shard
    { 61999,   false, 41440, 41441, 61999,   9200026, 9200027 },  // Stewardess Arseid: crystal, silver key
    { 2020122, true,  41441, 41442, 9200028, 9200029, 0 },        // Tiny Chest: silver key, wine
    { 62003,   false, 41442, 41443, 62003,   9200030, 9200031 },  // Winston Selnate: wine, eggs
    { 2020119, true,  41438, 41439, 9200032, 9200033, 0 },        // Marble Lion Statue: stone tooth, Cobalt Shard
    { 62079,   false, 41443, 41444, 9200034, 9200035, 0 },        // Specterwing: eggs, Cardinal Shard
};

Trade const* FindTrade(uint32 entry, bool isObject)
{
    for (Trade const& trade : TRADES)
        if (trade.entry == entry && trade.isObject == isObject)
            return &trade;
    return nullptr;
}

bool CanTrade(Player const* player, Trade const& trade)
{
    return player->HasItemCount(trade.needs, 1) && !player->HasItemCount(trade.gives, 1, true);
}

bool Greet(Player* player, Trade const* trade, ObjectGuid guid)
{
    if (!trade)
        return false;
    if (CanTrade(player, *trade))
        player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, trade->option, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
    player->SEND_GOSSIP_MENU(trade->greeting, guid);
    return true;
}

bool MakeTrade(Player* player, Trade const* trade, ObjectGuid guid, uint32 action)
{
    if (!trade || action != GOSSIP_ACTION_INFO_DEF)
        return false;
    player->PlayerTalkClass->ClearMenus();
    if (CanTrade(player, *trade) && player->AddItem(trade->gives) && trade->answer)
        player->SEND_GOSSIP_MENU(trade->answer, guid);
    else
        player->CLOSE_GOSSIP_MENU();
    return true;
}

bool GossipHello_gemstone_of_zhan(Player* player, Creature* creature)
{
    if (creature->IsQuestGiver())
        player->PrepareQuestMenu(creature->GetGUID());
    return Greet(player, FindTrade(creature->GetEntry(), false), creature->GetObjectGuid());
}

bool GossipSelect_gemstone_of_zhan(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
{
    return MakeTrade(player, FindTrade(creature->GetEntry(), false), creature->GetObjectGuid(), action);
}

bool GOHello_gemstone_of_zhan(Player* player, GameObject* go)
{
    player->PlayerTalkClass->ClearMenus();
    return Greet(player, FindTrade(go->GetEntry(), true), go->GetObjectGuid());
}

bool GOSelect_gemstone_of_zhan(Player* player, GameObject* go, uint32 /*sender*/, uint32 action)
{
    return MakeTrade(player, FindTrade(go->GetEntry(), true), go->GetObjectGuid(), action);
}
}

void AddSC_gemstone_of_zhan()
{
    Script* script = new Script;
    script->Name = "npc_gemstone_of_zhan";
    script->pGossipHello = &GossipHello_gemstone_of_zhan;
    script->pGossipSelect = &GossipSelect_gemstone_of_zhan;
    script->RegisterSelf();

    script = new Script;
    script->Name = "go_gemstone_of_zhan";
    script->pGOHello = &GOHello_gemstone_of_zhan;
    script->pGOGossipSelect = &GOSelect_gemstone_of_zhan;
    script->RegisterSelf();
}
