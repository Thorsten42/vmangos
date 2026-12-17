-- mod-arena: one row per player and finished arena match (arena_id is shared by the six players of a match).
-- The module also creates it at registration if missing.
CREATE TABLE IF NOT EXISTS `arena_stats_single` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `arena_id` int(10) unsigned NOT NULL DEFAULT 0,
  `team_id` int(10) unsigned NOT NULL DEFAULT 0 COMMENT '0 Alliance, 1 Horde',
  `level` int(10) unsigned NOT NULL DEFAULT 0,
  `item_level` int(10) unsigned NOT NULL DEFAULT 0,
  `class` int(10) unsigned NOT NULL DEFAULT 0,
  `race` int(10) unsigned NOT NULL DEFAULT 0,
  `won` tinyint(3) unsigned NOT NULL DEFAULT 0,
  `duration` int(10) unsigned NOT NULL DEFAULT 0 COMMENT 'seconds',
  `date` datetime NOT NULL DEFAULT current_timestamp(),
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
