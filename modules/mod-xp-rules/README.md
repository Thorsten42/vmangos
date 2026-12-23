# mod-xp-rules

The experience rules of TortoiseWoW where they differ from the vmangos core. Without the module the core rules stay.

- Kill XP (`MCM_HOOK_CREATURE_KILL_XP`): whole-number base XP; no XP for a player whose instance is no longer valid (left the
  group inside a dungeon); the player-damage share only outside dungeons, without creature-flag exceptions; summoned creatures
  with `health_min <= 50` (from `tw_x_creature_template`, else the core's health rule) give none; a hardcore character in a
  battleground gets none for its own kill (and its pet none either).
- Kill tap (`MCM_HOOK_CREATURE_KILL_TAP`): in a dungeon the tapper gets loot, XP and reputation whoever did the damage.
- Quest XP (`MCM_HOOK_PLAYER_QUEST_XP`): full XP up to 25 levels above the quest, then 0.8 / 0.8 / 0.6 / 0.4 / 0.2 / 0.1; a
  repeatable quest gives XP once.
- Exploration XP (`MCM_HOOK_PLAYER_EXPLORE_XP`): none below level 16 in areas above level 20 (with a notification), none for a
  hardcore character in a battleground.
- Rest (`MCM_HOOK_PLAYER_REST`): the pool grows by a level's XP per 1,152,000 s (x the rest rates), fast online in an inn
  (0.000575 x the level's XP per second, up to half a level), is capped at 0.75 of a level and empty at the last level; a kill
  takes at most half its XP from it.
- Instance reset (`MCM_HOOK_INSTANCE_RESET_PLAYERS`): every reset of a raid with players inside (group disband or join too,
  not only the global reset) makes them invalid: no kill XP and the 1-minute homebind countdown. Dungeons keep the core rule.
- Homebind countdown (`MCM_HOOK_PLAYER_HOMEBIND_EXPIRE`): when the countdown of an invalid instance ends, a released ghost
  is resurrected with 50 % health and mana (no sickness; a hardcore character is not) and its corpse turns to bones, then the
  core teleports it home. A living or not yet released player is only teleported. Every end of the countdown is logged:
  `[mod-xp-rules] homebind expire: <name> death_state=<n> revived=<0|1>` (death_state 3 = a released ghost).
- Disconnect (`MCM_HOOK_PLAYER_DISCONNECT_TIMER`): a character whose client lost the connection stays in the world for
  20 seconds instead of the core's two minutes. The rule only shortens the delay, so mod-hardcore's 10 seconds hold.
- Test commands (administrators, also registered when `mod-xp-rules.Enable = 0`), on the named player, else the selected
  player, else yourself; the target must not be in GM mode (`.gm off`; a game master gets no countdown):
  - `.xprules ghost [name]`: kills the target if alive and releases its spirit where it stands (the core's release without
    the graveyard teleport), so the ghost stays inside the instance.
  - `.xprules homebind [seconds] [name]`: inside a dungeon or raid, makes the target's instance invalid and starts the
    core's homebind countdown cut to `seconds` (default 10, 1..60). The countdown then ends in the core
    (`Player::UpdateHomebindTime`): hook, revive, teleport home.
- `OnGiveXP`: a single gain above 100000 XP is refused and logged; `.xp [on|off]` (players) switches the character's XP gain,
  kept as the mod-player-state variable 1001. At startup, when `characters` has an `xp_gain` column (imported characters,
  0 = XP off), every `xp_gain = 0` character without a 1001 row gets one with '1' (INSERT IGNORE: a later `.xp` stays); the
  count goes to the log. Without the column nothing happens.

Challenge rules (Slow & Steady, War, Heroic, Exhaustion, ...) are in mod-challenge-modes. Needs mod-player-state. Conf:
`mod-xp-rules.Enable`. Core API minor 50 (49 runs without the homebind revive, 48 also without the raid reset rule).
