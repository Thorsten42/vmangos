// SPDX-License-Identifier: GPL-2.0-or-later
// mod-hardcore inside: what its files share. Other modules use mod_hardcore_api.h.
#pragma once

#include "scriptPCH.h"
#include "mod_hardcore_api.h"
#include <ctime>

namespace mod_hardcore
{
    // the arguments of a hook, nullptr when they are shorter than the module knows them
    template <class T>
    T* HookArgs(McmHookArgs const* args)
    {
        return args && args->size >= sizeof(T) ? static_cast<T*>(const_cast<McmHookArgs*>(args)) : nullptr;
    }

    // ---- the status (mod_hardcore_state.cpp) ----
    uint8 StatusOf(Player const* player);
    uint8 StatusOfGuid(uint32 guidLow);
    void ChangeStatus(Player* player, uint8 status);
    // `characters`.`mortality_status`: read at startup, written with the character, cleared for a new one
    void LoadStatuses();
    void SaveStatus(Player const* player);
    void ClearStatus(uint32 guidLow);
    void RegisterStatusStore(bool enabled);
    // the titles and the refund that follow a change (mod_hardcore.cpp)
    void OnStatusChanged(Player* player, uint8 oldStatus, uint8 newStatus);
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
    // Hardcore.DiffProtection: no hardcore death while the world updates slowly
    void LoadStateConfig();
    void OnWorldTick(uint32 diff);
    bool HitsDiffThreshold();
    // a lethal hit that the slow-world protection refused: one line a second with the counter and the last diff
    void DiffVetoLog(Unit const* victim);

    // ---- death, level, the way in (mod_hardcore_death.cpp) ----
    void RegisterDeath();
    bool OnDeathHook(uint32 id, McmHookArgs const* args);
    // the way into the mode; false when the character is hardcore already
    bool EnterMode(Player* player);
    // a mangos_string to every player whose message level (default defaultMinLevel) is at most level
    void SendHardcoreWorldText(int32 stringId, uint32 level, uint32 defaultMinLevel, ...);

    // ---- commands, chat, GM and session rules (mod_hardcore_commands.cpp) ----
    void RegisterCommands();
    bool OnCommandsHook(uint32 id, McmHookArgs const* args);

    // ---- the rules (mod_hardcore_rules.cpp) ----
    void RegisterRules();
    bool OnRulesHook(uint32 id, McmHookArgs const* args);
}
