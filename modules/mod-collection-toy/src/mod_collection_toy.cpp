// SPDX-License-Identifier: GPL-2.0-or-later
// Collection items (toy): the item's use casts spell 46096 (script spell_turtle_toy_collection), which looks the item up in `collection_toy`
// (itemId -> spellId), teaches that spell and takes the item. Duplicate itemIds: the highest spellId wins (as the Tortoise map overwrote).
// The item is taken by the cast itself (Spell::ForceConsumeCastItem, as in Tortoise), not in a later event.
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
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `itemId`, `spellId` FROM `collection_toy` ORDER BY `itemId`, `spellId`"));
        if (!result)
            return;
        do
        {
            Field* fields = result->Fetch();
            g_spells[fields[0].GetUInt32()] = fields[1].GetUInt32();
        } while (result->NextRow());
        sLog.outString("Loaded %u collection_toy rows.", uint32(g_spells.size()));
    }

    struct spell_turtle_toy_collection : public SpellScript
    {
        bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
        {
            Player* player = spell->GetCaster() ? spell->GetCaster()->ToPlayer() : nullptr;
            if (!player || !spell->m_CastItem)
                return false;
            auto itr = g_spells.find(spell->m_CastItem->GetEntry());
            if (itr == g_spells.end())
                return false;

            player->LearnSpell(itr->second, false);

            // as Tortoise: the cast takes the item itself, in this cast (TakeCastItem destroys it and saves the inventory at once, Spell.cpp m_forceConsumeItem) and not in a later event (a logout between the cast and an event kept the item after the spell was learned)
            spell->ForceConsumeCastItem();
            return false;
        }
    };

    SpellScript* GetScript(SpellEntry const*) { return new spell_turtle_toy_collection(); }

    class CollectionWorld : public WorldScript
    {
    public:
        CollectionWorld() : WorldScript("mod-collection-toy_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override { Load(); }
    };
}

void Addmod_collection_toyScripts()
{
    new CollectionWorld();
    Script* script = new Script;
    script->Name = "spell_turtle_toy_collection";
    script->GetSpellScript = &GetScript;
    script->RegisterSelf();
}
