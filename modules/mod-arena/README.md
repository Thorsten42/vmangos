# mod-arena

TortoiseWoW's Blood Ring arena for the MCM vmangos core (needs core API minor 45).

The core gives the battleground type registry (`BattleGroundMgr::RegisterBattleGroundType`,
`BattlegroundScript::CreateBattleground`) and the arena rules that key on `BattleGround::IsArena()`
/ `Player::InArena()`: no premature finish, no late joiners, no start announce, no scores before
the start, no duel, no corpse, self resurrection repops, a disconnect leaves the match and counts
as a death. This module is the arena itself.

## What it does

- Registers battleground type 4 on map 26, queue type 4, weekend holiday 286
  ("Call to Arms: Blood Ring", game event 50).
- The match (`BattleGroundBR`):
  - start warnings 30 s / 15 s / begun (`mangos_string` 702-704), no one-minute warning;
  - start delay 1 min; the doors (event 254, gameobjects of map 26) open at the start, health,
    mana, energy and focus of the players and their pets are reset;
  - a match that would begin without all six players ends: "Not all players accepted queue.
    Match ended.";
  - on entering: positive auras off, cooldowns of up to 10 min reset (except 12312, 12803, 20230,
    1719, 633, 2800, 10310, 20608);
  - a team with three deaths loses; the winner gets 60 reputation with faction 1008 and 20 honor,
    the loser a quarter of the reputation and 5 honor (90/40 and 10 on the arena weekend), and the
    marks of the template (29129 winner, 29128 loser);
  - each player of a finished match gets a row in `arena_stats_single` (characters DB);
  - no skinning of the dead, no graveyard, players below z -1 are put back on the floor;
  - the arena closes 15 s after the end;
  - players who are not hardcore accept their invitation automatically after one second.
- Registers `arena_master` (creatures 81026 Vurtne, 50099 Gorug): option 1 queues the player,
  option 2 (only shown in a group) queues a group of exactly three of one faction. The join runs
  on the world thread: level 60 only, alive, not a deserter, not in a battleground, not queued
  already, a free queue slot.
- The Blood Ring battlemasters (20121, 20122) queue through the normal battlemaster window.

## SQL

- `data/sql/world/2026_12_17_00_arena.sql`: `battleground_template` row 4.
- `data/sql/character/2026_12_17_00_arena_stats_single.sql`: the match log table (also created by
  the module at startup if missing).

Creature 81026 (Vurtne) has no spawn in the Tortoise data; 50099 (Gorug, spawn 2562350) has.
