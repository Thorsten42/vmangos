// SPDX-License-Identifier: GPL-2.0-or-later
// The per-character variables and the saved talent specializations of TortoiseWoW, kept in the module: the core has
// no member for them. Everything here is inline and header-only, so a module that wants a variable or a spec just
// includes this file; the state lives in the player's keyed module data (McmObjectData), whoever created it.
// The module's scripts (mod_player_state.cpp) save it with the player and make a free respec free.
#pragma once

#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Chat.h"
#include "Mcm/McmStore.h"
#include "Mcm/McmHooks.h"
#include <array>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include <algorithm>
#include <memory>

#define MOD_PLAYER_STATE_KEY "mod-player-state.state"

// Same ids as the character_variables.variableType of Tortoise.
enum class PlayerVariables : uint32
{
    HardcoreMessagesEnabled = 1,
    HardcoreMessageLevel,
    UnlockedSpecTabs,
    FreeTalentResets,
    OriginalSkinByte,
    PendingChallengeMask,
    // not a Tortoise id: "1" = the character hides its honor rank title (mod-miscellaneous; was `characters`.`ignore_titles`)
    IgnoreTitles = 1000,
    // not a Tortoise id: "1" = the character switched its experience gain off with .xp off (mod-xp-rules; was `characters`.`xp_gain` = 0)
    XpGainOff = 1001,
};

namespace mod_player_state
{

constexpr uint32 MAX_SPECS = 4;

struct State
{
    bool varsLoaded = false;
    std::map<uint32, std::string> vars;
    std::set<uint32> dirty;
    bool specsLoaded = false;
    std::array<std::vector<uint32>, MAX_SPECS> specs;      // the learned talent spell ids of each saved spec
};

inline State& GetState(Player const* player)
{
    return McmObjectData<State>(const_cast<Player*>(player), MOD_PLAYER_STATE_KEY);
}

inline void LoadVariables(Player const* player, State& state)
{
    if (state.varsLoaded)
        return;
    state.varsLoaded = true;
    std::unique_ptr<QueryResult> result(CharacterDatabase.PQuery("SELECT `variableType`, `value` FROM `character_variables` WHERE `lowGuid` = %u", player->GetGUIDLow()));
    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            state.vars[fields[0].GetUInt32()] = fields[1].GetCppString();
        } while (result->NextRow());
    }
}

// The talent spell ids of the character's class, every rank, in talent store order.
template<typename Func>
inline void ForEachClassTalentRank(Player const* player, Func&& func)
{
    for (uint32 i = 0; i < sTalentStore.GetNumRows(); ++i)
    {
        TalentEntry const* talentInfo = sTalentStore.LookupEntry(i);
        if (!talentInfo)
            continue;
        TalentTabEntry const* talentTabInfo = sTalentTabStore.LookupEntry(talentInfo->TalentTab);
        if (!talentTabInfo || (player->GetClassMask() & talentTabInfo->ClassMask) == 0)
            continue;
        for (uint32 j = 0; j < MAX_TALENT_RANK; ++j)
            if (talentInfo->RankID[j])
                func(talentInfo->RankID[j], uint32(talentTabInfo->tabpage), j + 1);
    }
}

inline void CountSpentInSpec(Player const* player, std::vector<uint32> const& spells, uint32 (&tree)[3])
{
    tree[0] = tree[1] = tree[2] = 0;
    ForEachClassTalentRank(player, [&](uint32 spellId, uint32 tab, uint32 rank)
    {
        if (tab < 3 && std::find(spells.begin(), spells.end(), spellId) != spells.end())
            tree[tab] += rank;
    });
}

inline void LoadSpecs(Player* player, State& state)
{
    if (state.specsLoaded)
        return;
    state.specsLoaded = true;
    for (auto& spec : state.specs)
        spec.clear();

    std::unique_ptr<QueryResult> result(CharacterDatabase.PQuery("SELECT `spell`, `spec` FROM `character_spell_dual_spec` WHERE `guid` = %u", player->GetGUIDLow()));
    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 const spec = fields[1].GetUInt32();
            if (spec < 1 || spec > MAX_SPECS)
                continue;
            state.specs[spec - 1].push_back(fields[0].GetUInt32());
        } while (result->NextRow());
    }

    // At the highest level a saved spec that spent fewer points than the character has (talent points of an older
    // level, a spell rank that is gone) is dropped.
    uint32 const maxLevel = sWorld.getConfig(CONFIG_UINT32_MAX_PLAYER_LEVEL);
    if (player->GetLevel() != maxLevel || maxLevel < 10)
        return;
    uint32 const points = maxLevel - 9;
    for (uint32 i = 0; i < MAX_SPECS; ++i)
    {
        uint32 tree[3];
        CountSpentInSpec(player, state.specs[i], tree);
        uint32 const spent = tree[0] + tree[1] + tree[2];
        if (spent > 0 && spent < points)
        {
            CharacterDatabase.PExecute("DELETE FROM `character_spell_dual_spec` WHERE `guid` = %u AND `spec` = %u", player->GetGUIDLow(), i + 1);
            state.specs[i].clear();
            player->m_Events.AddLambdaEventAtOffset([player]()
            {
                if (player->IsInWorld())
                    ChatHandler(player).SendSysMessage("Your saved dual spec has been reset.");
            }, 500);
        }
    }
}

} // namespace mod_player_state

// Tortoise's Player::GetPlayerVariable: the value of a variable of the character, if it has one.
inline std::optional<std::string> GetPlayerVariable(Player const* player, PlayerVariables type)
{
    auto& state = mod_player_state::GetState(player);
    mod_player_state::LoadVariables(player, state);
    auto itr = state.vars.find(uint32(type));
    if (itr == state.vars.end())
        return std::nullopt;
    return itr->second;
}

// Tortoise's Player::SetPlayerVariable: the value is saved with the character (REPLACE at its next save).
inline void SetPlayerVariable(Player* player, PlayerVariables type, std::string const& value)
{
    auto& state = mod_player_state::GetState(player);
    mod_player_state::LoadVariables(player, state);
    state.vars[uint32(type)] = value.substr(0, 255);
    state.dirty.insert(uint32(type));
}

// The variable as a number, def when it has none or it is not one.
inline int32 GetPlayerVariableInt(Player const* player, PlayerVariables type, int32 def = 0)
{
    auto value = GetPlayerVariable(player, type);
    if (!value)
        return def;
    try { return std::stoi(*value); }
    catch (...) { return def; }
}

// Whether spec 1..4 is saved.
inline bool HasSavedTalentSpec(Player* player, uint8 spec)
{
    if (spec < 1 || spec > mod_player_state::MAX_SPECS)
        return false;
    auto& state = mod_player_state::GetState(player);
    mod_player_state::LoadSpecs(player, state);
    return !state.specs[spec - 1].empty();
}

// "(a/b/c)": the talent points spent in each tree of saved spec 1..4, "" when it is not saved.
inline std::string SpecTalentPoints(Player* player, uint8 spec)
{
    if (!HasSavedTalentSpec(player, spec))
        return "";
    uint32 tree[3];
    mod_player_state::CountSpentInSpec(player, mod_player_state::GetState(player).specs[spec - 1], tree);
    return "(" + std::to_string(tree[0]) + "/" + std::to_string(tree[1]) + "/" + std::to_string(tree[2]) + ")";
}

// Saves the talents the character has learned as spec 1..4. False when there is nothing to save.
inline bool SaveTalentSpec(Player* player, uint8 spec)
{
    if (spec < 1 || spec > mod_player_state::MAX_SPECS)
        return false;

    auto& state = mod_player_state::GetState(player);
    mod_player_state::LoadSpecs(player, state);

    std::vector<uint32> learned;
    mod_player_state::ForEachClassTalentRank(player, [&](uint32 spellId, uint32, uint32)
    {
        if (player->HasSpell(spellId))
            learned.push_back(spellId);
    });

    if (learned.empty())
    {
        ChatHandler(player).SendSysMessage("No learned talents found.");
        return false;
    }

    CharacterDatabase.BeginTransaction();
    CharacterDatabase.PExecute("DELETE FROM `character_spell_dual_spec` WHERE `guid` = %u AND `spec` = %u", player->GetGUIDLow(), uint32(spec));
    for (uint32 spellId : learned)
        CharacterDatabase.PExecute("REPLACE INTO `character_spell_dual_spec` (`guid`, `spell`, `spec`) VALUES (%u, %u, %u)", player->GetGUIDLow(), spellId, uint32(spec));
    CharacterDatabase.CommitTransaction();
    state.specs[spec - 1] = std::move(learned);

    if (spec == 1)
        ChatHandler(player).SendSysMessage("Primary Specialization Saved.");
    else if (spec == 2)
        ChatHandler(player).SendSysMessage("Secondary Specialization Saved.");

    player->CastSpell(player, 14867, true); // visual
    return true;
}

// Resets the talents without cost and learns the saved spec 1..4.
inline bool ActivateTalentSpec(Player* player, uint8 spec)
{
    if (!HasSavedTalentSpec(player, spec))
    {
        ChatHandler(player).SendSysMessage("Specialization not saved.");
        return false;
    }

    player->ResetTalents(true);

    for (uint32 spellId : mod_player_state::GetState(player).specs[spec - 1])
        player->LearnSpell(spellId, false, true);

    if (spec == 1)
        ChatHandler(player).SendSysMessage("Primary Specialization Activated.");
    else if (spec == 2)
        ChatHandler(player).SendSysMessage("Secondary Specialization Activated.");

    // powers back to 0 and a short stun, as Tortoise does
    if (player->GetPowerType() == POWER_RAGE)
        player->SetPower(POWER_RAGE, 0);
    else if (player->GetPowerType() == POWER_MANA)
        player->SetPower(POWER_MANA, 0);
    player->AddAura(27880);

    player->SaveToDB();
    return true;
}
