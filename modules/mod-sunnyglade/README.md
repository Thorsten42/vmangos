# mod-sunnyglade

TortoiseWoW's Sunnyglade Valley battleground (the fourth battleground) for the MCM vmangos core (needs core
API minor 61).

The core gives the battleground type registry (`BattleGroundMgr::RegisterBattleGroundType`,
`BattlegroundScript::CreateBattleground`), the banner click for a module type (`Spell::EffectOpenLock` calls
`EventPlayerClickedOnFlag` for AB, AV and every registered type) and the winner of a premature finish
(`MCM_HOOK_BG_PREMATURE_WINNER`). This module is the battleground and its creature scripts.

## What it does

- Registers battleground type 5 on map 27, queue type 5, weekend holiday 287 ("Call to Arms: Sunnyglade",
  game event 51). With the type registered the `battleground_template` row 5 loads and the battlemasters
  13761 and 20123 (`battlemaster_entry` type 5) keep their entry.
- The match (`BattleGroundSV`):
  - start warnings 1 min / 30 s / begun (`mangos_string` 10051-10053); the players are rooted until the start;
  - on entering, the mini boss quests 1140820 and 140821 are reset; on leaving, the Flickering Time Sparks
    (81390) are destroyed;
  - three nodes: Gladeshire Tower, Gol'Dregar Tower (each with five tower guards of the owner and the tower
    buff 45925 / 45926 for the owning team) and Fort Valiance (the herald point); a claim takes 1 minute,
    4 honor (7 on the weekend) to the team that takes a node; world states 2534 / 2539 / 2544;
  - every minute a team gets 1 spark for one tower, 2 for both (the herald point gives none) (world states 2530 / 2531);
  - the herald (13760) takes the players' sparks when their team holds Fort Valiance: 1 reputation with
    faction 1007 per spark, the sparks count for the team;
  - when both teams together have `mod-sunnyglade.MaxSparks` sparks (100) the leaders spawn with their guards:
    Marshal Greywall (93000) and Warlord Blackskull (93005), health raised by a third per own spark and lowered by
    a sixth per enemy spark (never below the template); killing a leader ends the match for the other team;
  - 40 skirmishes of footmen against grunts fight over the valley from the start; six chests (179311, 10 min
    respawn) open at the start;
  - a killed player loses his sparks (at least one goes to the killer) and the five event items to the killer,
    with an emote;
  - the winner gets 75 reputation with 1007 and 75 honor, the loser 40 honor (150 / 150 / 80 on the weekend);
  - a premature finish goes to the team with more sparks (a tie: no winner);
  - graveyards: WorldSafeLocs 132 / 133 while the match runs, the bases 130 / 131 before.
- Creature scripts `npc_sv_herald`, `npc_sv_human_leader`, `npc_sv_orc_leader`, `npc_sv_trash_mobs`.

## Configuration

`conf/mod-sunnyglade.conf.dist`: `mod-sunnyglade.Enable` (1), `mod-sunnyglade.MaxSparks` (100).

## SQL

- `data/sql/world/2026_12_17_00_sunnyglade.sql`: `battleground_template` row 5 (6-20 per team, levels 51-60,
  start locations 130 / 131) and `mangos_string` 10051-10063.

The creatures, gameobjects, quests, items, `battlemaster_entry` rows and the creature script names come with
the world data.

## Kept as the original does

- The respawn delays of the battleground's creatures are given in milliseconds and read as seconds
  (5 min guards respawn after 300000 s), as in the original.
- The leaders' cleave event has id 0, which the event map reads as no event: it never casts.
