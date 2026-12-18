#pragma once
// Read before any core header, by the force-included compat header. Defines the member lists that the core's
// classes pull in at their MCM_COMPAT_*_MEMBERS hook (an empty hook for every other build). The members are
// plain functions, no data: no class gets bigger, and a translation unit that does not include this header
// sees the classes as the core builds them. Bodies that need more than the class own are defined after the
// core headers, in mcm_tortoisebots_compat.h.
//
// Challenges and the hardcore mode are not in the core. HasChallenge / IsHardcore / the cached hardcore status
// forward to mod-hardcore and mod-challenge-modes through their API headers; without those modules they answer
// "no challenge". Their ids and status values are the ones the characters' data carries.

#include <cstdint>
#include <string>

// A float rate the module reads of the world config that this core has no setting for; the rate is 1.
enum McmTbMissingFloatConfig
{
    CONFIG_FLOAT_RATE_HONOR = 0,
    CONFIG_FLOAT_RATE_REPUTATION_LOWLEVEL_QUEST = 1,
};

#define MCM_COMPAT_PLAYER_MEMBERS \
    bool HasChallenge(uint32 challenge) const; \
    bool IsHardcore() const; \
    void SendAddonMessage(std::string prefix, std::string message); \
    time_t GetLoginTime() const { return m_loginTime; } \
    bool& McmTbInstanceValid() { static bool unused = true; return unused; } \
    uint32 McmTbWatchingCinematic() const { return 0; } \
    float McmTbModMeleeHitChance() const; \
    float McmTbModRangedHitChance() const; \
    void SetGMSocials(bool /*on*/, bool /*init*/ = false) {} \
    bool HasGMDisabledSocials() const { return false; } \
    void TransmogSetVisibleItemSlot(uint8 slot, Item const* item) { SetVisibleItemSlot(slot, item); } \
    void CleanupFlagsOnTaxiPathFinished() {} \
    void AutoUnequipItemFromSlot(uint32 slot, bool /*sendMail*/) { AutoUnequipItemFromSlot(slot); } \
    ObjectGuid GetDividerGuid() const { return ObjectGuid(); } \
    void SetDividerGuid(ObjectGuid) {} \
    void SendPlaySpellVisual(uint32 visualId) const;

#define MCM_COMPAT_UNIT_MEMBERS \
    bool IsTargetable(bool forAttack, bool isAttackerPlayer, bool forAoE = false, bool checkAlive = true) const; \
    int32 GetTotalAuraRangeModifier(AuraType) const { return 0; } \
    time_t GetSpellCooldownDelay(uint32 spellId) const; \
    void RemoveAllSpellCooldown() { RemoveAllCooldowns(); }

#define MCM_COMPAT_ITEM_MEMBERS \
    static Item* CreateItem(uint32 item, uint32 count, Player const* player); \
    uint32 GetOriginMapId() const { return 0xFFFFFFFFu; } \
    bool CanTradeSoulBoundToPlayer(ObjectGuid) const { return false; }

#define MCM_COMPAT_BAG_MEMBERS \
    void StoreItem(uint8 slot, Item* item, bool /*update*/) { StoreItem(slot, item); } \
    void RemoveItem(uint8 slot, bool /*update*/) { RemoveItem(slot); }

#define MCM_COMPAT_PET_MEMBERS \
    bool unlearnSpell(uint32 spellId, bool learnPrevious) { return UnlearnSpell(spellId, learnPrevious); }

#define MCM_COMPAT_OBJECTMGR_MEMBERS \
    template <typename ConditionSourceT> \
    bool IsConditionSatisfied(uint32 conditionId, WorldObject const* target, Map const* map, WorldObject const* source, ConditionSourceT conditionSource) const; \
    void const* GetItemTransmogrifyTemplate(uint32) const { return nullptr; } \
    PlayerCacheData* GetPlayerDataByName(std::string const& name) \
    { return const_cast<PlayerCacheData*>(static_cast<ObjectMgr const*>(this)->GetPlayerDataByName(name)); }

#define MCM_COMPAT_PLAYERCACHEDATA_MEMBERS \
    uint8 McmTbHardcoreStatus() const;

#define MCM_COMPAT_SCRIPTMGR_MEMBERS \
    uint32 GetAreaTriggerScriptId(uint32 triggerId) const;

#define MCM_COMPAT_SPELLMGR_MEMBERS \
    SkillRaceClassInfoEntry const* GetSkillRaceClassInfo(uint32 skillId, uint32 race, uint32 playerClass) const;

#define MCM_COMPAT_WORLD_MEMBERS \
    uint32 GetAverageDiff() const { return m_currentDiff; } \
    uint32 GetContentPhase() const { return 99; } \
    float getConfig(McmTbMissingFloatConfig) const { return 1.0f; }

#define MCM_COMPAT_REPUTATIONMGR_MEMBERS \
    bool IsAtWar(FactionEntry const* factionEntry) const;

#define MCM_COMPAT_CHANNEL_MEMBERS \
    void Join(ObjectGuid guid, char const* password, bool /*checkPassword*/) { Join(guid, password); } \
    void AsyncSay(ObjectGuid guid, char const* what, uint32 lang = LANG_UNIVERSAL) { Say(guid, what, lang); }

#define MCM_COMPAT_CHANNELMGR_MEMBERS \
    Channel* GetOrCreateChannel(std::string const& name, bool allowAreaDependantChans = true) { return GetJoinChannel(name, allowAreaDependantChans); }

#define MCM_COMPAT_WORLDSESSION_MEMBERS \
    void SendAuctionOutbiddedMail(AuctionEntry* auction);

#define MCM_COMPAT_MEMBERSLOT_MEMBERS \
    void SetPublicNote(std::string const& note) { SetPNOTE(note); }

#define MCM_COMPAT_LFGMGR_MEMBERS \
    bool IsPlayerInQueue(ObjectGuid const& guid) const;

#define MCM_COMPAT_ITEMPROTOTYPE_MEMBERS \
    uint32 McmTbDestItemId() const { return 0; }
