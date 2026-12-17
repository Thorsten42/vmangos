# mod-hardcore

TortoiseWoW's hardcore mode for the MCM vmangos core (needs core API minor 53).

The whole mode is here; the core only fires neutral hooks (`Mcm/McmHooks.h`):

- the status (`characters`.`mortality_status`): read at startup, kept by the module, written
  back with the character's save (`MCM_HOOK_PLAYER_SAVE`); a dead hardcore character is locked
  in the character list (`MCM_HOOK_CHAR_ENUM_FLAGS`). Other modules read and set it through
  `src/mod_hardcore_api.h` (`mod_hardcore::IsHardcore`, `GetStatus`, `SetStatus`,
  `SetupHardcoreMode`).
- the way in (`EnterMode`, `mod_hardcore_death.cpp`), the death rules (no corpse, no
  resurrection, rooted ghost, logout after 300 s, gravestone, announcements, `hardcore_deaths`),
  the level announcements and rewards, the Inferno invite;
- the rules (`mod_hardcore_rules.cpp`): quests, group/trade/mail/auction/duel/LFG guards,
  targeting and aggro, falls, the grace immunity;
- the commands and the chat (`mod_hardcore_commands.cpp`): `.hcmessages`, `.hcchat`,
  `.toggleinferno`, the hardcore chat (chat type 0x5E), the GM commands that refuse a hardcore
  target (`.kick` without `force`, `.damage`, `.die`, `.fear`), the `.pinfo` status line and
  the 10 s disconnect timer.

## What it does

- Registers `npc_mysterious_stranger`, the script of creature 81030 (Mysterious Stranger).
  - Accepting quest 80388 "Stay Awhile and Listen...": the stranger laughs, says a line and
    the player gets a system message with the rules.
  - Rewarding quest 80388: the stranger talks and the module's `EnterMode` runs: money 0,
    equipped items worth more than 1 silver, backpack (except the hearthstone), bags (quivers
    keep their ammunition), bank, bank bags, buyback and received mail (except sender 51550)
    are gone, the group is left, and the status becomes Alive (`.pinfo` shows it).
- `data/sql/world/2026_12_17_00_hardcore.sql` restores the eight start-zone spawns of 81030
  that Tortoise removed on 2026-09-01 (`sql/tools/restore_deprecated_npcs.sql`), with
  `movement_type` 0 instead of 2: no waypoint rows exist for them.

Quest 80388 itself (MinLevel 1, MaxLevel 1, reward spell 50006 "Hardcore") and the quest
relations of 81030 come with the world copy; no row of them is changed.

- `.hcmessages <level>` is kept across relogs: the level is written to `character_variables`
  (`PlayerVariables::HardcoreMessageLevel`, the row mod-player-state reads) with the character's
  save and put back into the player on login.
- The level-2 strip: from level 2 on, quest 80388 is taken out of every character's quest log
  on level-up (Tortoise `Player.cpp:3916`).
- Titles Still Alive (18) and Immortal (52): `character_titles` (guid, title, active), the active
  title in `PLAYER_BYTES_3` byte 2, the addon channel `TWT_TITLES` (`TW_TITLES` requests
  `Titles:List` and `ChangeTitle:<id>`). Still Alive is awarded when hardcore mode starts, swapped
  for Immortal at level 60 without Inferno, and awarded on login when earned and missing.
- Shop refunds: a hardcore death (the status becomes Dead) and the
  deletion of a hardcore character (`MCM_HOOK_CHAR_DELETE`) pay every unrefunded purchase of the
  character back into `shop_coins` and set `shop_logs.refunded`; eggs (item 92010) follow the egg
  rules (never opened: full price, opened but not refunded: 40 tokens, refunded: nothing).

## Not ported

- LFT: this core has no LFT; the older LFG queue already keeps hardcore and mortal players apart.
- Guild bank restrictions: this core has no guild bank.
- Tortoise's other titles (Hero of Azeroth, Cartographer, ...) and the GM `.title` command.

## Switch

`conf/mod-hardcore.conf.dist`: `mod-hardcore.Enable = 0` registers no rule, command or script:
every character plays as not hardcore, 81030 still gives and rewards 80388, but nobody becomes
hardcore through it. Only the status store stays, so a save keeps each character's
`mortality_status` as it is (the characters row is written whole).
