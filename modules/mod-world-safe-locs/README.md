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

The 21 rows (`data/sql/world`) are the pairs TortoiseWoW's own core uses in the same places. Not covered: the AV Snowfall
graveyard (1.12 id 169, TortoiseWoW 47): 169 is TortoiseWoW's own location on map 821, so the core's Snowfall lookup still
returns that record, which is never the closest one in Alterac Valley; the Snowfall graveyard is not offered.

Config: `mod-world-safe-locs.Enable` (default 1).
