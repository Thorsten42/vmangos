// Collection items (pet): the item's use casts spell 46498 (script spell_turtle_companion_collection), which looks the item up in `collection_pet`
// (itemId -> spellId), teaches that spell and takes the item. Duplicate itemIds: the highest spellId wins (as the Tortoise map overwrote).
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include <memory>

#include <map>

namespace
{
    std::map<uint32, uint32> g_spells;

    void Load()
    {
        g_spells.clear();
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `itemId`, `spellId` FROM `collection_pet` ORDER BY `itemId`, `spellId`"));
        if (!result)
            return;
        do
        {
            Field* fields = result->Fetch();
            g_spells[fields[0].GetUInt32()] = fields[1].GetUInt32();
        } while (result->NextRow());
        sLog.outString("Loaded %u collection_pet rows.", uint32(g_spells.size()));
    }

    struct spell_turtle_companion_collection : public SpellScript
    {
        SpellCastResult OnCheckCast(Spell* spell, bool /*strict*/) const override
        {
            Player* player = spell->GetCaster() ? spell->GetCaster()->ToPlayer() : nullptr;
            if (!player || !spell->m_CastItem)
                return SPELL_FAILED_BAD_TARGETS;
            auto itr = g_spells.find(spell->m_CastItem->GetEntry());
            if (itr != g_spells.end() && player->HasSpell(itr->second))
            {
                if (player->GetSession()) player->GetSession()->SendNotification("You already know this companion.");
                return SPELL_FAILED_DONT_REPORT;
            }
            return SPELL_CAST_OK;
        }

        bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
        {
            Player* player = spell->GetCaster() ? spell->GetCaster()->ToPlayer() : nullptr;
            if (!player || !spell->m_CastItem)
                return false;
            Item* item = spell->m_CastItem;
            auto itr = g_spells.find(item->GetEntry());
            if (itr == g_spells.end())
                return false;

            player->LearnSpell(itr->second, false);

            // take the item after the cast: an item with a charge of -1 is taken by the core itself, then the guid no longer finds it
            ObjectGuid itemGuid = item->GetObjectGuid();
            player->m_Events.AddLambdaEventAtOffset([player, itemGuid]
            {
                if (Item* left = player->GetItemByGuid(itemGuid))
                    player->DestroyItemCount(left->GetEntry(), 1, true);
            }, 0);
            return false;
        }
    };

    SpellScript* GetScript(SpellEntry const*) { return new spell_turtle_companion_collection(); }

    class CollectionWorld : public WorldScript
    {
    public:
        CollectionWorld() : WorldScript("mod-collection-pet_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override { Load(); }
    };
}

void Addmod_collection_petScripts()
{
    new CollectionWorld();
    Script* script = new Script;
    script->Name = "spell_turtle_companion_collection";
    script->GetSpellScript = &GetScript;
    script->RegisterSelf();
}
