# MCM-ADAPTER: the module contract of this core (vmangos upstream series)

This is the contract between the core and a dynamic module. It describes what the code in this branch does; where a line says "documented, not enforced" the core does not check it.

## Identity is data, read from the file
A module carries one `McmModuleInfo` blob (`src/game/Mcm/McmModuleInfo.h`) in a named section of its file (`.mcminfo` on PE, `mcminfo` on ELF). The loader reads the blob from the FILE and decides before `LoadLibrary`, so no module code runs before a refusal. The decision is one pure function, `McmGateDecide` (`src/game/Mcm/McmGate.h`), tested by `tools/mcm/gate_test.cpp` (22 rows).

Load decision, first match wins: no blob; `struct_size` too small; name differs from the file name; `core_family` differs; toolchain tag differs; `api_major` differs; strict fingerprint differs; `api_minor_required` above the core minor; a required capability the core lacks. All refuse. `api_minor_built` below the core minor loads. No switch turns a refusal into a warning. A static-CRT core (`-mt` in the tag) loads no dynamic module.

## Fingerprints and tag (`src/game/Mcm/abi_layout.h`, constexpr, header-only)
* Strict: sizeof of 17 classes, the reserved-block offsets of `WorldObject` and `Unit`, name and value of every hook enum, sizeof of 45 script families, `MCM_API_MAJOR`.
* Toolchain tag: compiler, pointer size, CRT (`md`/`mt`), iterator debug level, Eluna, `SUPPORTED_CLIENT_BUILD` (`-cb<build>`), release or debug.
* Known limit: the runtime strict hash does not see a virtual added to a class whose sizeof is unchanged. Only the offline dump (`tools/mcm/abi_dump.py`, `abi/layout-*.txt`, `abi/enums.txt`) catches that. Regenerate and diff the baseline in every change that touches a reachable class.
* Known limit: the ELF reader is written but untested (no Linux in the lab).

## Additive and breaking
Additive (minor bump): a new exported function, a new hook id, a new capability, a new enum value at the end, a member taken from a reserved block or kept in the store. Breaking (major bump): a new, removed or reordered virtual in a reachable class; a member added to or resized in a strict class outside its reserved block; a changed signature; a renumbered enum; a compiler, STL or CRT change.

## Reserved block and store
`MCM_RESERVED_BLOCK` is the last, private member of `WorldObject`, `Unit` and `Map`; the core reaches it through `McmReservedAccess` only. A module keeps per-object and per-map data in the keyed store (`McmStore.h`) with a destroy callback; the core releases it in `~WorldObject` and `~Map`. Rule, documented not enforced: store access happens on the owning map's thread.

## Hooks
New hooks are ids of `OnMcmHook(uint32 id, void* args)`; `args` starts with its size. A module that does not know an id answers false and the core does its default. The hook enums are generated from `src/game/Mcm/*.inc`.

Guarded hooks (`MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY` = 16 and every later id in `src/game/Mcm/McmHooks.h`): the core builds and sends the args only when a module called the exported `McmWantHook(id)` while registering (refused once the world has started); the core side is `src/game/Mcm/McmHookCall.h` (`McmHookWanted`, `McmHookInit`, `McmFireHook`). Every out field starts at 0 = the core does what it did before the hook existed.

Experience (minor 48): in/out hooks carry the core's own value in, so a module that leaves them alone changes nothing. `MCM_HOOK_CREATURE_KILL_XP` (38) replaces the XP of a creature kill after `MaNGOS::XP::Gain` computed it (mode 0 own kill, 1 base of a group kill); `MCM_HOOK_PLAYER_QUEST_XP` (39) sets the base XP, the rate and a factor of the given (not the shown) XP of a quest reward; `MCM_HOOK_PLAYER_EXPLORE_XP` (40) the XP of a newly explored area before it is given and sent; `MCM_HOOK_PLAYER_REST` (41) the growth of the rested pool (stage 0), a new pool value and its cap (stage 1) and the rested bonus of a kill (stage 2); `MCM_HOOK_CREATURE_KILL_TAP` (42) whether the tapper of a creature gets loot, XP and reputation although others did most of the damage. `McmHookPlayerXpRate` gets an appended `share` (mode 2): the member's share of a group kill, which a module may change itself (each factor cut to a whole number) before `multiplier` is applied. `Creature::GetPlayerDamageTaken` / `GetNonPlayerDamageTaken` read the damage-origin counters.

Instance reset (minor 49): `MCM_HOOK_INSTANCE_RESET_PLAYERS` (43) fires in `DungeonMap::Reset` when an instance with players inside is reset by any method but "reset all" (which only warns them). `invalidate` comes in as the core's choice (1 for a global reset); a module that sets it to 1 makes every player inside lose instance validity: no kill XP and the 1-minute homebind countdown, until a rebind or leaving the dungeon makes them valid again.

Homebind countdown (minor 50): `MCM_HOOK_PLAYER_HOMEBIND_EXPIRE` (44) is a notification from `Player::UpdateHomebindTime` when the 1-minute countdown of an invalid instance ends, right before the core teleports the player to its homebind. `death_state` carries the player's `DeathState`; a module may change the player (revive it, for one) before the teleport. Without a module nothing changes.

Character state of a module (minor 51): `MCM_HOOK_PLAYER_KILLED` (45) is a notification at the end of `Player::KillPlayer`, with `just_died` = 1 for a new death (0 when a relog sets the corpse state again). `MCM_HOOK_PLAYER_SAVE` (46) fires inside the transaction of `Player::SaveToDB`, right after the `characters` row was written: a statement the module sends then is part of the same save (the row is a REPLACE, so a column the core does not write is back at its default unless the module writes it here). `MCM_HOOK_CHAR_ENUM_FLAGS` (47) lets a module change the `CHARACTER_FLAG_*` bits of one entry of the character list. Without a module nothing changes.

Mail, guilds and auctions for modules (minor 52): the classes `MailDraft`, `MailSender`, `MailReceiver`, `Guild`, `GuildMgr` (with `sGuildMgr`), `AuctionHouseMgr` (with `sAuctionMgr`) and `Bag` are exported, so a module can send a mail with an item, pass a guild's leadership, take a character's auctions off the houses and walk the contents of a bag.

Chat for modules (minor 53): `PlayerSocial` is exported (a module can honour a player's ignore list), `Player::HasExtraFlag`/`SetExtraFlag` give a module its own saved `extra_flags` bits, and chat type 0x5E (`CHAT_MSG_RESERVED_5E`) is no longer handled by the core: it reaches `MCM_HOOK_PLAYER_CHAT_UNKNOWN_TYPE`.

## Extension registries
Script commands and conditions use ids from 1000 up (`McmRegisterScriptCommand`, `McmRegisterCondition`, `McmRegisterScriptLoader`). A duplicate id is refused, the first registration stands. The registries are sealed after the first world start hook; later registrations are refused with a log line.

A module that carries its own version of core script commands (the rows layer) registers it with `McmOverrideScriptCommand(id, fn[, check])`: an id below `SCRIPT_COMMAND_MAX` replaces the core handler, an id between `SCRIPT_COMMAND_MAX` and 1000 is claimed like a 1000+ id. Same seal and first-wins rules; no registration, no change of behaviour. Capability `hook.script-command-override`.

## Battleground types
Type ids 4..7 and queue ids 4..7 are free for module battlegrounds (`MAX_BUILTIN_BATTLEGROUND_TYPE_ID` / `MAX_BUILTIN_BATTLEGROUND_QUEUE_TYPES` = 4). A module calls `BattleGroundMgr::RegisterBattleGroundType(type, map, queue, weekend holiday)` before the templates load (from a `BattlegroundScript` constructor) and answers `BattlegroundScript::CreateBattleground(type)`: a new object for the template, a copy of `GetBattleGroundTemplate(type)` for an instance. Map/type lookups, queue/template ids, the weekend holiday and the mark mail fall back to the registration. A `battleground_template` row above 3 with no registration is skipped, and its `battlemaster_entry` rows are dropped. Arena behaviour of the core keys on the virtual `BattleGround::IsArena()` (`Player::InArena()`); `CanBeginBattle()`, `GetEndDelay()`, `OnPlayerInvited()` and `SendStartMessage()` are the other virtuals a module type overrides. `AllBattlegroundScript::OnBattlegroundStart/End` are called. No registration = the core behaves as before. Since minor 46 `WorldSession::SendBattleGroundList` may be called for any registered type without a battlemaster and at any level: a player below the minimum level gets bracket 0 and an empty instance list. Since minor 47 there are 8 brackets (`MAX_BATTLEGROUND_BRACKETS`): 10 levels each from the template's min level, and for a min level of 0 the brackets 1, 2-9, 10-19, ..., 50-59, 60. This resizes the bracket arrays of `BattleGroundQueue` and `BattleGroundMgr` (not strict classes): a module that touches their members (`m_battleGroundQueues`) must be rebuilt against 47.

## Exports
The host exe exports an explicit list (`src/mangosd/mcm_exports.def`, generated by `tools/mcm/gen_exports.py` from the built libraries). The Windows limit is 65,535 exports; the list is about 6.1k. It comes from two reviewed files: the classes whose public members a module may call (`modules/mcm_export_classes.txt`) and the free functions and variables beside them (`modules/mcm_export_symbols.txt`; a line `=<mangled> [DATA]` exports a symbol the exe itself defines). Members whose parameters are templates (std::map, std::vector) are included. A module importing a symbol the exe does not export is refused before it runs.

## Rule for module authors
Static initialisers run before the identity check: no global object with a constructor may touch the core. A module that keeps mutable global state must not assume one map thread unless the core says so.
