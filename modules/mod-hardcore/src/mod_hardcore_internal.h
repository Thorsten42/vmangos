// mod-hardcore inside: what its files share. Other modules use mod_hardcore_api.h.
#pragma once

#include "mod_hardcore_api.h"
#include <ctime>

namespace mod_hardcore
{
    // ---- the status (mod_hardcore_state.cpp) ----
    uint8 StatusOf(Player const* player);
    uint8 StatusOfGuid(uint32 guidLow);
    void ChangeStatus(Player* player, uint8 status);
    inline bool IsHc(Player const* player) { return player && IsHardcoreStatus(StatusOf(player)); }
    inline bool IsHc(Unit const* unit) { return unit && unit->IsPlayer() && IsHc(static_cast<Player const*>(unit)); }
    inline bool IsHcInferno(Player const* player) { return player && StatusOf(player) == HARDCORE_STATUS_INFERNO; }

    // ---- what a character has besides the status, by guid (any thread) ----
    // a short safety after login, a lost socket or a transport (no environmental damage, no proximity aggro)
    void SetImmunity(Player const* player, uint32 seconds);
    bool HasImmunity(Unit const* unit);
    // .hcmessages: from which level of the character concerned the player sees hardcore announcements
    uint32 MessageLevel(Player const* player, uint32 defaultLevel);
    void SetMessageLevel(Player const* player, int32 level);
    // the timers of Player::Update: the logout of a dead character, the inventory save after the setup
    void SetKickTimer(Player const* player, uint32 ms);
    void ScheduleItemSave(Player const* player);
    void UpdateTimers(Player* player, uint32 diff);
    void Forget(Player const* player);

    // ---- the rules (mod_hardcore_rules.cpp) ----
    void RegisterRules();
    bool OnRulesHook(uint32 id, McmHookArgs const* args);

    // ---- the titles and the refunds (mod_hardcore.cpp) ----
    void OnStatusChanged(Player* player, uint8 oldStatus, uint8 newStatus);
}
