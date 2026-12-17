# mod-hardcore

TortoiseWoW's hardcore mode entry for the MCM vmangos core (needs core API minor 15).

The core holds hardcore mode itself: the status (`characters`.`mortality_status`),
`Player::SetupHardcoreMode`, the death rules (no corpse, no resurrection, rooted ghost,
logout after 300 s, gravestone), the quest flags and the group/trade/mail/auction guards.
This module is the way in.

## What it does

- Registers `npc_mysterious_stranger`, the script of creature 81030 (Mysterious Stranger).
  - Accepting quest 80388 "Stay Awhile and Listen...": the stranger laughs, says a line and
    the player gets a system message with the rules.
  - Rewarding quest 80388: the stranger talks and the core's `SetupHardcoreMode` runs: money 0,
    equipped items worth more than 1 silver, backpack (except the hearthstone), bags (quivers
    keep their ammunition), bank, bank bags, buyback and received mail (except sender 51550)
    are gone, the group is left, and the status becomes Alive (`.pinfo` shows it).
- `data/sql/world/2026_12_17_00_hardcore.sql` restores the eight start-zone spawns of 81030
  that Tortoise removed on 2026-09-01 (`sql/tools/restore_deprecated_npcs.sql`), with
  `movement_type` 0 instead of 2: no waypoint rows exist for them.

Quest 80388 itself (MinLevel 1, MaxLevel 1, reward spell 50006 "Hardcore") and the quest
relations of 81030 come with the world copy; no row of them is changed.

## Not ported

- Tortoise's level-2 strip of quest 80388 (`RemoveQuest(80388)` on level-up).
- The Still Alive / Immortal titles (this core has no titles).
- Removal of the character's auctions and of mail it sent: the core's
  `AuctionHouseObject` is not exported to modules.
- The create-screen challenge mask (entry B), `.hcmessages`, shop refunds, LFT, guild bank.

## Switch

`conf/mod-hardcore.conf.dist`: `mod-hardcore.Enable = 0` registers nothing; 81030 still
gives and rewards 80388, but nobody becomes hardcore through it.
