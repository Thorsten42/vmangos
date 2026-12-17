-- Ids the core asks for that TortoiseWoW's WorldSafeLocs.dbc uses for another place: the core expects the location on
-- `map_id`, so the pair (id, map_id) gets the record of the TortoiseWoW id (`target_id`); the same id on other maps keeps its
-- own record. The pairs are the ids TortoiseWoW's own core uses in the same places:
-- 169 on map 30: Alterac Valley Snowfall graveyard (BattleGroundAV.h; 169 is TortoiseWoW's location on map 821).
-- 10 on map 1: the Horde fallback graveyard of the unstuck aura and .unstuck (SpellAuras.cpp, Commands.cpp; TortoiseWoW's 10
-- is a point on map 0, its Crossroads is 9). The Alliance fallback 4 is the same point on both dbcs, no row.
CREATE TABLE IF NOT EXISTS `world_safe_locs_map_alias` (
  `id` int(10) unsigned NOT NULL COMMENT 'WorldSafeLocs id the core asks for (1.12 numbering)',
  `map_id` int(10) unsigned NOT NULL COMMENT 'map the core expects the location on',
  `target_id` int(10) unsigned NOT NULL COMMENT 'WorldSafeLocs.dbc id of the data set (must be on map_id)',
  `comment` varchar(100) NOT NULL DEFAULT '',
  PRIMARY KEY (`id`, `map_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='WorldSafeLocs ids of the core mapped per expected map to the ids of the dbc';

REPLACE INTO `world_safe_locs_map_alias` (`id`, `map_id`, `target_id`, `comment`) VALUES
(169, 30, 47, 'Alterac Valley: Snowfall Graveyard'),
(10, 1, 9, 'Horde fallback graveyard: Crossroads');
