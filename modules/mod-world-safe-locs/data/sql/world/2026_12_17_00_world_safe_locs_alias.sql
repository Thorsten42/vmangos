-- TortoiseWoW's WorldSafeLocs.dbc numbers its 174 locations 1..174; the core's battlegrounds use the 1.12 ids. Each row gives
-- a 1.12 id (`id`) the record of the TortoiseWoW id (`target_id`). The pairs are the ids TortoiseWoW's own core uses in the
-- same places (battleground_template start points, BattleGroundWS.h, BattleGroundAB.h/.cpp, BattleGroundAV.h/.cpp); the
-- WS and AB locations are the same points (0 yd), the AV graveyards are TortoiseWoW's moved ones.
-- Not here: AV Snowfall graveyard 169 -> 47. 169 is TortoiseWoW's own location on map 821 (game_graveyard_zone 5722), so it
-- cannot be given another record; it is a map alias (2026_12_17_01_world_safe_locs_map_alias.sql).
CREATE TABLE IF NOT EXISTS `world_safe_locs_alias` (
  `id` int(10) unsigned NOT NULL COMMENT 'WorldSafeLocs id the core asks for (1.12 numbering)',
  `target_id` int(10) unsigned NOT NULL COMMENT 'WorldSafeLocs.dbc id of the data set',
  `comment` varchar(100) NOT NULL DEFAULT '',
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='WorldSafeLocs ids of the core mapped to the ids of the dbc';

REPLACE INTO `world_safe_locs_alias` (`id`, `target_id`, `comment`) VALUES
(611, 77, 'Alterac Valley: Alliance start, main graveyard'),
(610, 76, 'Alterac Valley: Horde start, main graveyard'),
(751, 96, 'Alterac Valley: Stormpike Aid Station'),
(689, 90, 'Alterac Valley: Stormpike Graveyard'),
(729, 93, 'Alterac Valley: Stonehearth Graveyard'),
(749, 94, 'Alterac Valley: Iceblood Graveyard'),
(690, 91, 'Alterac Valley: Frostwolf Graveyard'),
(750, 95, 'Alterac Valley: Frostwolf Relief Hut'),
(769, 97, 'Warsong Gulch: Alliance start, flag room graveyard'),
(770, 98, 'Warsong Gulch: Horde start, flag room graveyard'),
(771, 99, 'Warsong Gulch: Alliance main graveyard'),
(772, 100, 'Warsong Gulch: Horde main graveyard'),
(890, 114, 'Arathi Basin: Alliance start'),
(889, 113, 'Arathi Basin: Horde start'),
(895, 119, 'Arathi Basin: Stables graveyard'),
(894, 118, 'Arathi Basin: Blacksmith graveyard'),
(893, 117, 'Arathi Basin: Farm graveyard'),
(897, 121, 'Arathi Basin: Lumber Mill graveyard'),
(896, 120, 'Arathi Basin: Gold Mine graveyard'),
(898, 122, 'Arathi Basin: Alliance base graveyard'),
(899, 123, 'Arathi Basin: Horde base graveyard');
