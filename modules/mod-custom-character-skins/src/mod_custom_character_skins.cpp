// SPDX-License-Identifier: GPL-2.0-or-later
// Skin tokens: spell 56053 (script spell_item_skin_change_token) sets the skin byte of PLAYER_BYTES from `custom_character_skins`
// (token item -> male / female skin) and forces a client texture reload. Skins above the stock ChrSections need the Turtle client files.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Chat.h"
#include "mod_custom_character_skins_api.h"
#include "../../mod-player-state/src/mod_player_state_api.h"
#include <memory>

#include <map>

namespace
{
    struct Skin { uint8 male; uint8 female; };
    std::map<uint32, Skin> g_skins;

    void Load()
    {
        g_skins.clear();
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `token_id`, `skin_male`, `skin_female` FROM `custom_character_skins`"));
        if (!result)
            return;
        do
        {
            Field* fields = result->Fetch();
            g_skins[fields[0].GetUInt32()] = { uint8(fields[1].GetUInt32()), uint8(fields[2].GetUInt32()) };
        } while (result->NextRow());
        sLog.outString("Loaded %u custom character skins.", uint32(g_skins.size()));
    }

    struct spell_item_skin_change_token : public SpellScript
    {
        SpellCastResult OnCheckCast(Spell* spell, bool /*strict*/) const override
        {
            Player* player = spell->GetCaster() ? spell->GetCaster()->ToPlayer() : nullptr;
            if (!player)
                return SPELL_FAILED_BAD_TARGETS;
            if (!player->IsInCombat() && !player->IsTaxiFlying())
                return SPELL_CAST_OK;
            player->GetSession()->SendNotification("You cannot use this right now.");
            return SPELL_FAILED_DONT_REPORT;
        }

        bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
        {
            Player* player = spell->GetCaster() ? spell->GetCaster()->ToPlayer() : nullptr;
            if (!player || !spell->m_CastItem)
                return false;
            auto itr = g_skins.find(spell->m_CastItem->GetEntry());
            if (itr == g_skins.end())
                return false;

            uint8 skin = player->GetGender() == GENDER_MALE ? itr->second.male : itr->second.female;
            if (!skin)
            {
                ChatHandler(player).SendSysMessage("This skin is not supported by your character's gender.");
                return false;
            }
            // the skin the character had before any token, so a refund can put it back (not when it already wears a token skin)
            uint8 const current = player->GetByteValue(PLAYER_BYTES, 0);
            bool wearsToken = false;
            for (auto const& entry : g_skins)
            {
                uint8 const tokenSkin = player->GetGender() == GENDER_MALE ? entry.second.male : entry.second.female;
                if (tokenSkin && current == tokenSkin)
                    wearsToken = true;
            }
            if (!wearsToken || !GetPlayerVariable(player, PlayerVariables::OriginalSkinByte))
                SetPlayerVariable(player, PlayerVariables::OriginalSkinByte, std::to_string(current));
            player->SetByteValue(PLAYER_BYTES, 0, skin);
            player->SetDisplayId(15435);
            if (skin == 6 && player->GetRace() == RACE_UNDEAD)
                player->SetByteValue(PLAYER_BYTES_2, 0, 0);
            Player* target = player;
            player->m_Events.AddLambdaEventAtOffset([target] { target->DeMorph(); }, 250);
            return false;
        }
    };

    SpellScript* GetScript_SkinChangeToken(SpellEntry const*) { return new spell_item_skin_change_token(); }

    class ModSkinsWorld : public WorldScript
    {
    public:
        ModSkinsWorld() : WorldScript("mod-custom-character-skins_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override { Load(); }
    };
}

void Addmod_custom_character_skinsScripts()
{
    new ModSkinsWorld();
    Script* script = new Script;
    script->Name = "spell_item_skin_change_token";
    script->GetSpellScript = &GetScript_SkinChangeToken;
    script->RegisterSelf();
}
