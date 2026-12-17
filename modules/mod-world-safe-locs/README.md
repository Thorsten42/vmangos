# mod-world-safe-locs

TortoiseWoW's `WorldSafeLocs.dbc` numbers its 174 locations 1..174. The core's battlegrounds ask for the 1.12 ids: the
start points of `battleground_template` (Alterac Valley 611/610, Warsong Gulch 769/770, Arathi Basin 890/889) and the fixed
graveyard ids of `BattleGroundWS.h`, `BattleGroundAB.h/.cpp` and `BattleGroundAV.h/.cpp`. On a TortoiseWoW dbc the core
does not create those battlegrounds ("nonexistent WorldSafeLocs.dbc id ... BG not created") and a dead player in them has no
graveyard.

At startup (`OnLoadCustomDatabaseTable`, after the dbc stores, before the battleground templates load) every row of
`world_safe_locs_alias` (`id` = the id the core asks for, `target_id` = the dbc's own id) is registered with the core
(`McmAddWorldSafeLocAlias`, API minor 53): the core's id then returns the dbc's record. The record keeps its own id, so
`world_safe_locs_facing` is read by the TortoiseWoW id, as on TortoiseWoW. An alias is refused (DB error line) when the
target is not in the dbc or the id already has a record. Log: `[mod-world-safe-locs] Loaded N WorldSafeLocs aliases.`

The 21 rows (`data/sql/world`) are the pairs TortoiseWoW's own core uses in the same places.

Ids TortoiseWoW's dbc uses for another place cannot be aliased; they are map aliases instead: every row of
`world_safe_locs_map_alias` (`id`, `map_id` = the map the core expects the location on, `target_id`) is registered with
`McmAddWorldSafeLocMapAlias` (API minor 54), and the core's fixed lookups with a known map (`McmWorldSafeLocOnMap`) return the
target's record for that pair only; the id on any other map keeps its own record. Two rows:
- 169 on map 30 -> 47: Alterac Valley Snowfall graveyard (169 is TortoiseWoW's location on map 821). An owned Snowfall is
  offered to its team's ghosts like the other node graveyards.
- 10 on map 1 -> 9: the Horde fallback graveyard (Crossroads) of the unstuck aura 20939 and `.unstuck` when no graveyard is
  near (TortoiseWoW's 10 is a point on map 0). The Alliance fallback 4 is the same point on both dbcs.
A map alias is refused (DB error line) when the target is not in the dbc or not on `map_id`. Log:
`[mod-world-safe-locs] Loaded N WorldSafeLocs map aliases.`

Config: `mod-world-safe-locs.Enable` (default 1).
