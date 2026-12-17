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
  `.honor add <n>` gives honor of the type "other" through the same rules.
- Aura 195 (`SPELL_AURA_MOD_HONOR_GAIN`) is in the core: it multiplies the honor of an honorable kill before this module sees it.

Conf: `mod-honor-rules.Enable`, `.Rate` (1), `.WeeklyHonorCap` (20000), `.RacialLeaderHonor` (49). Core API minor 51.
Uses the header of mod-custom-merchant (no link to its library); the merchant sells for the same honor.

## Character import

The rank table must be in place (this module enabled) before characters with honor are imported, and the import must keep the
honor columns as they are (they are already in the new scale; the weekly pool must not run over them):

- `characters`: `honor_rank_points`, `honor_highest_rank`, `honor_standing`, `honor_last_week_hk`, `honor_last_week_cp`,
  `honor_stored_hk`, `honor_stored_dk`, and the city protector flag (`extra_flags` 0x0400 here; `city_protector` in the source)
- `character_honor_cp` (the honor records of the current week)
- the spendable currency: the source's `character_pvp_currency` into `character_merchant_currency`
  (`honor`, `conquest`, `weekly_honor`, `week_begin_day`)

Not yet here: the kill honor formula and the battleground rewards (the kill honor is still the core's 1.12 value, so rank
points grow about ten times faster until they follow), daily PvP quests, the city protector.
