// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "scriptPCH.h"
#include "Maps/GridNotifiers.h"
#include "Config/Config.h"
#include <ctime>
#include <memory>
#include <optional>
#include <unordered_map>
#include <algorithm>

// What this module's scripts take from Tortoise's core and the MCM core does not give under the same name, rebuilt from the MCM core's own API.
// Whatever needs a core-side change is not here; it is left unported and listed in the module's README.

namespace mod_miscellaneous
{

// Runs function on the entity's own event queue after p_time ms.
template <typename EntityT, typename Functor>
void DoAfterTime(EntityT* entity, uint32 p_time, Functor&& function)
{
    entity->m_Events.AddEvent(new LambdaBasicEvent<Functor>(std::move(function)), entity->m_Events.CalculateTime(p_time));
}

// Tortoise's GameObject::Deactivate(seconds): the object cannot be used for that long, then it can again (the core there also puts the object in the activated state).
inline void DeactivateGameObject(GameObject* go, uint32 seconds)
{
    go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NO_INTERACT);
    DoAfterTime(go, seconds * IN_MILLISECONDS, [go]() { go->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_NO_INTERACT); });
}

// Tortoise's Player::HasSpellCooldown(spellId): the spell is not ready.
inline bool HasSpellCooldown(Player* player, uint32 spellId)
{
    SpellEntry const* spellInfo = sSpellMgr.GetSpellEntry(spellId);
    return spellInfo && !player->IsSpellReady(spellInfo);
}

// Tortoise's Player::AddSpellCooldown(spellId, itemId, expireTime): the cooldown runs until the unix time expireTime.
inline void AddSpellCooldown(Player* player, uint32 spellId, uint32 /*itemId*/, time_t expireTime)
{
    SpellEntry const* spellInfo = sSpellMgr.GetSpellEntry(spellId);
    time_t const now = time(nullptr);
    if (spellInfo && expireTime > now)
        player->AddCooldown(spellInfo, nullptr, false, uint32(expireTime - now) * IN_MILLISECONDS);
}

// Tortoise's Player::RemoveSpellCooldown(spellId, updateClient).
inline void RemoveSpellCooldown(Player* player, uint32 spellId, bool updateClient = true)
{
    if (SpellEntry const* spellInfo = sSpellMgr.GetSpellEntry(spellId))
        player->RemoveSpellCooldown(spellInfo, updateClient);
}

// Tortoise's world config CONFIG_BOOL_PTR, the mangosd.conf key "PTR".
inline bool IsPtr()
{
    return sConfig.GetBoolDefault("PTR", false);
}

// The MCM core's names for the Tortoise saved variables of the Master Angler tournament (same ids, same meaning).
constexpr uint32 VAR_TOURNAMENT = VAR_STV_FISHING_PREV_WIN_TIME;     // last quest completion time
constexpr uint32 VAR_TOURN_GOES = VAR_STV_FISHING_ANNOUNCE_EVENT_BEGIN;  // tournament was started already
constexpr uint32 VAR_TOURN_OVER = VAR_STV_FISHING_ANNOUNCE_POOLS_DESPAN; // tournament is over

// Tortoise's quest special flag of the quests whose rewards can be swapped (the core's database check only logs a flag above its own set).
constexpr QuestSpecialFlags QUEST_SPECIAL_FLAG_CAN_SWAP_REWARDS = QuestSpecialFlags(0x200);

// Tortoise's MaNGOS::AnyPlayerInObjectRangeCheck(obj, range, is3D, checkAlive): the MCM core's always asks for the player to be alive.
class AnyPlayerInObjectRangeCheck
{
public:
    AnyPlayerInObjectRangeCheck(WorldObject const* obj, float range, bool is3D = true, bool checkAlive = true) : i_obj(obj), i_range(range), i_is3D(is3D), i_checkAlive(checkAlive) {}
    WorldObject const& GetFocusObject() const { return *i_obj; }
    bool operator()(Player* player)
    {
        if (i_checkAlive && !player->IsAlive())
            return false;
        return i_obj->IsWithinDistInMap(player, i_range, i_is3D);
    }
private:
    WorldObject const* i_obj;
    float i_range;
    bool i_is3D;
    bool i_checkAlive;
};

// Tortoise's Player::AddRestBonus / GetRestBonusCap for the rest in a tent: the MCM core keeps the rest pool in XP and clamps it in SetRestBonus.
constexpr float RESTED_XP_TENT_CAP = 0.25f;
constexpr float RESTED_XP_TENT_RATE = 0.000575f;
constexpr float RESTED_XP_CLIENT_RATIO = 0.5f;

inline void AddTentRestBonus(Player* player)
{
    float const bonus = sObjectMgr.GetXPForLevel(player->GetLevel()) * RESTED_XP_TENT_RATE;
    float const cap = player->GetUInt32Value(PLAYER_NEXT_LEVEL_XP) * RESTED_XP_TENT_CAP * RESTED_XP_CLIENT_RATIO;
    if (bonus <= 0.0f || player->GetRestBonus() >= cap)
        return;
    player->SetRestBonus(std::min(player->GetRestBonus() + bonus, cap));
}

// Tortoise's ReputationMgr::SetSingleReputation: the faction's standing set to a value with no spillover to the factions tied to it.
inline void SetSingleReputation(Player* player, FactionEntry const* factionEntry, int32 standing)
{
    ReputationMgr& mgr = player->GetReputationMgr();
    mgr.ModifyReputation(factionEntry, standing - mgr.GetReputation(factionEntry), true);
}

// Tortoise's Player::UpdateAppearance: the player's display shown again after its skin/face bytes changed.
inline void UpdateAppearance(Player* player)
{
    player->SetDisplayId(4);
    player->DirectSendPublicValueUpdate(UNIT_FIELD_DISPLAYID);
    player->DeMorph();
}

// Tortoise's MountManager / CompanionManager / ToyManager: collection item -> spell, read once from the collection_* tables of mod-collection-mount/pet/toy.
class CollectionSpells
{
public:
    explicit CollectionSpells(char const* table) : m_table(table) {}

    std::optional<uint32> GetSpellId(uint32 itemId)
    {
        if (!m_loaded)
            Load();
        if (auto itr = m_spells.find(itemId); itr != m_spells.end())
            return itr->second;
        return {};
    }

private:
    void Load()
    {
        m_loaded = true;
        std::unique_ptr<QueryResult> result(WorldDatabase.PQuery("SELECT `itemId`, `spellId` FROM `%s`", m_table));
        if (!result)
            return;
        do
        {
            Field* fields = result->Fetch();
            m_spells[fields[0].GetUInt32()] = fields[1].GetUInt32();
        } while (result->NextRow());
    }

    char const* m_table;
    bool m_loaded = false;
    std::unordered_map<uint32, uint32> m_spells;
};

struct MountCollection { std::optional<uint32> GetMountSpellId(uint32 itemId) { return s.GetSpellId(itemId); } CollectionSpells s{"collection_mount"}; };
struct CompanionCollection { std::optional<uint32> GetCompanionSpellId(uint32 itemId) { return s.GetSpellId(itemId); } CollectionSpells s{"collection_pet"}; };
struct ToyCollection { std::optional<uint32> GetToySpellId(uint32 itemId) { return s.GetSpellId(itemId); } CollectionSpells s{"collection_toy"}; };

inline MountCollection sMountMgr;
inline CompanionCollection sCompanionMgr;
inline ToyCollection sToyMgr;

}
