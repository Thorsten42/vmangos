# mod-honor-rules

Honor rules with immediate rank points instead of the vmangos weekly pool. Without the module the core's 1.12 pool stays.

- Honor gain (`MCM_HOOK_HONOR_ADD`): every honor but a dishonorable kill is multiplied by `Rate`, gives 10 rank points per
  honor at once (capped by level: 6500 up to level 29, 178600 at 52, 1000000 at 60; the table below)
  and `max(1, ceil(honor))` spendable honor up to the weekly cap. The record of the day keeps the credited honor (0 past the
  cap: the kill counts, "This week" honor does not grow, no "+N honor" line). A dishonorable kill takes its points from the
  rank points at once, which may become negative (dishonorable ranks). A racial leader gives `RacialLeaderHonor` (49). The
  PvP credit line of a creature that is not a racial leader shows rank 5.
- Rank table (`MCM_HOOK_HONOR_RANK`), visual rank: begins at rank points
  1: 0, 2: 2000, 3: 5000, 4: 10000, 5: 20000, 6: 35000, 7: 55000, 8: 80000, 9: 110000, 10: 145000, 11: 185000,
  12: 300000, 13: 475000, 14: 700000 (up to 1000000). Negative rank points: the core's 5000 steps (below 2000 rank -1).
- Level cap of rank points: <= 29: 6500; 30-35: 7150 + 1380 x (L - 30); 36-39: 14050 + 3156.25 x (L - 35);
  40-43: 26675 + 5806.25 x (L - 39); 44-52: 49900 + 14300 x (L - 43); 53-60: 178600 + 102675 x (L - 52); above: 1000000.
- Weekly maintenance (`MCM_HOOK_HONOR_MAINTENANCE`): no pool and no standing; every character's rank points decay:
  `decay = floor(0.2 x RP + 0.5)`, `delta = -decay / 2`, not below -2500, then capped by level, and never below the first
  rank point of the highest rank reached (from visual rank 2 on).
- Honor bar (`MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY`): the progress inside the rank, clamped to 0..255.
- Spendable honor: kept by `mod-custom-merchant/src/mod_custom_merchant_currency.h` in `character_merchant_currency`
  (`honor`, `conquest`, `weekly_honor`, `week_begin_day`; the module adds the two weekly columns at start). The week of the cap is
  the honor week of the core (`HonorMaintenancer::GetWeekBeginDay`). Every change sends the guild addon message
  `TW_HONOR\tS2C_HONOR_RESPONSE;<honor>`; the client asks with `TW_HONOR\tC2S_HONOR_REQUEST`.
- GM: `.modify honor currency <amount>` (`MCM_HOOK_GM_MODIFY_HONOR`) adds (or with a negative amount takes) spendable honor of
  the selected player, never below 0: "Honor currency of <name> is now <n>." `.merchantcurrency <honor> [conquest]` stays.
  `.honor add <n>` gives honor of the type "other" through the same rules. `.modify honor rank <n>` takes 0 to 19 (the core
  alone stops at 18): the rank byte only, no rank points or title change, the core's answer line; 20 or more is refused.
- Aura 195 (`SPELL_AURA_MOD_HONOR_GAIN`) is in the core: it multiplies the honor of an honorable kill before this module sees it.
- Kill formula (`MCM_HOOK_HONOR_KILL_GAIN`): `ceil(levelCoeff x sameVictim x KillExpFactor x e^(0.05331 x victim rank) x
  levelDiff / groupSize)` with `KillExpFactor` 18.83 (the 1.12 formula uses 188.3); levelCoeff 1 at 60, 0.9545 at 50-59,
  0.5707 at 40-49, 0.3434 at 30-39, 0.2070 at 20-29, else 0.1212; sameVictim 10 % less per earlier kill of the victim today,
  0 from the 10th; levelDiff the XP level factor. 60 vs 60: victim rank 0 -> 19, 1 -> 20, 10 -> 33, 14 -> 40. The same
  formula gives the battleground bonus unit (a rank 1 victim at the bracket's top level: 20 at 60), which Alterac's
  objectives are counted in.
- Who gets kill honor (`MCM_HOOK_HONOR_KILL_REWARD`): nobody when the victim dies in a raid map (`NoHonorInRaids`) or has
  Resurrection Sickness 15007 (`NoHonorFromResurrectionSickness`). The core shares the honor as before (damage share per
  group x the group rate / members in reward distance, alive, of the other team, honor targets; truncated, then x aura 195,
  truncated); this module then multiplies by `OpenWorldHonorMultiplier` (1.5) when the victim's map is 0 or 1 (truncated).
  Solo HK at 60 vs 60 in Stranglethorn: int(19 x 1.5) = 28.
- Battleground bonus honor (`MCM_HOOK_BG_BONUS_HONOR`): the core's battlegrounds keep their 1.12 tables; with
  `BattleGroundTables` this module replaces them by bracket (1, 2-9, 10-19, ... 50-59, 60):
  Warsong flag capture {5,2,5,8,14,23,38,40}, win {5,1,2,4,7,11,19,20}, weekend win extra {5,2,5,8,14,23,38,40}, weekend
  completion for both teams {10,3,7,12,20,34,57,59}; Arathi tick and win {10,1,1,4,7,11,19,20}, the tick doubled on the
  Arathi weekend (the win is paid twice on the weekend by the core); Alterac weekend 158 for both teams and 40 for the winner
  (its other objectives come in bonus units). Then every amount is multiplied by the battleground's rate
  (`BattleGround.Rate.AV` 0.75, `.WS` 1.25, `.AB` 1.25, others 1) and truncated, at least 1.
  At 60: flag capture 50, win 25, Arathi tick 25 (weekend 50), Alterac tower 2 x 20 x 0.75 = 30, general 6 x 20 x 0.75 = 90.
  The arena (mod-arena) pays through the core's plain team reward and keeps its own 20 / 5.
- Spell effect "add honor" (honor type quest): `max(1, ceil(base points x SpellHonorFactor))`, factor 0.1 (spell 31420 bp
  198 -> 20).
- A solo kill (no group) inside the Gurubashi Arena ring (area 2177, the killer's area) of a player, or of a creature a player
  charms or owns, that counts for honor (`IsHonorOrXPTarget`: not grey, not a totem, not a pet or guardian, kill XP not 0)
  gives a Bloody Coin 50015 with the line "Arena Spectator throws you a coin." and sound 1204 (`ArenaCoin`,
  `MCM_HOOK_PVP_KILL_REWARD`). A kill by the killer's pet counts for its owner.
- Rank points cap (`MCM_HOOK_HONOR_UPDATE`): at every honor update (login, kill, command) positive rank points above the
  level's maximum are cut to it (`CapRankPointsOnUpdate`).
- City protector (`MCM_HOOK_HONOR_PERIOD_END`, `CityProtector`, needs `PvP.CityProtector = 1` in mangosd.conf): at the weekly
  maintenance, after the week's columns are written, every flag 0x0400 is cleared and each race's character with the most
  honorable kills of the closed week (`honor_last_week_hk` > 0, highest; a tie: whichever the database returns first) gets it;
  the core's standing rule is skipped. The title and the flag at login stay the core's (`Player::SetCityTitle`, title = race).
  A city protector without the City Protector's Medallion 50056 (bags and bank) gets it by mail at login: subject
  "City Protector", sender creature 4968, 30 days.
- PvP bounty quests (`BountyQuests`): 39981 "Slay the Honorable" and 39980 "Slay the Dishonorable". At world start the module
  reads `character_honor_cp`, keeps the latest `date` only and counts the honorable (type 1) / dishonorable (type 2) records
  per character; the most (a tie: the lowest guid) is the target, its name in the end text "End <name>'s life." A solo kill
  of the target (the killer's own PvP kill, not a group reward) completes the quest of the killer. The weekly maintenance
  deletes both quests from `character_queststatus`; the daily reset is mod-daily-quest-timer's.
- Battleground reputation (`MCM_HOOK_BG_REPUTATION`): every battleground reputation reward is multiplied by the
  battleground's rate (`BattleGround.Rate.Reputation.AV` 0.85, `.WS` 1.15, `.AB` 1.15, others 1), truncated, at least 1.
  The Arathi resource tick is `BattleGround.AB.WeekendReputation` (20) on the Arathi weekend: tick 11 (weekend 23).

Conf: `mod-honor-rules.Enable`, `.Rate` (1), `.WeeklyHonorCap` (20000), `.RacialLeaderHonor` (49), `.KillExpFactor` (18.83,
0 = the core's formula), `.OpenWorldHonorMultiplier` (1.5), `.NoHonorInRaids` (1), `.NoHonorFromResurrectionSickness` (1),
`.BattleGroundTables` (1), `.BattleGround.Rate.AV` (0.75), `.BattleGround.Rate.WS` (1.25), `.BattleGround.Rate.AB` (1.25),
`.SpellHonorFactor` (0.1, 0 = the spell's base points), `.ArenaCoin` (1), `.CapRankPointsOnUpdate` (1), `.CityProtector` (1),
`.BountyQuests` (1), `.BattleGround.Rate.Reputation.AV` (0.85), `.WS` (1.15), `.AB` (1.15), `.BattleGround.AB.WeekendReputation`
(20). Core API minor 53.
Uses the header of mod-custom-merchant (no link to its library); the merchant sells for the same honor.

## Character import

The rank table must be in place (this module enabled) before characters with honor are imported, and the import must keep the
honor columns as they are (they are already in the new scale; the weekly pool must not run over them):

- `characters`: `honor_rank_points`, `honor_highest_rank`, `honor_standing`, `honor_last_week_hk`, `honor_last_week_cp`,
  `honor_stored_hk`, `honor_stored_dk`, and the city protector flag (`extra_flags` 0x0400 here; `city_protector` in the source)
- `character_honor_cp` (the honor records of the current week)
- the spendable currency: the source's `character_pvp_currency` into `character_merchant_currency`
  (`honor`, `conquest`, `weekly_honor`, `week_begin_day`)

The bounty quests' givers (creature 60053, game objects 1000075, 1000076, 1000223) come from the world database.
