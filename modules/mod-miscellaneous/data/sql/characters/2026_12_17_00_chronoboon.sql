-- mod-miscellaneous: the world buffs a Chronoboon Displacer took off a character (same columns as `character_aura`).
-- The module also creates it at registration if missing. The core migration 20261217130000 made the same table.
CREATE TABLE IF NOT EXISTS `character_aura_suspended` (
  `guid` int(11) unsigned NOT NULL DEFAULT 0 COMMENT 'Global Unique Identifier',
  `caster_guid` bigint(20) unsigned NOT NULL DEFAULT 0 COMMENT 'Full Global Unique Identifier',
  `item_guid` int(11) unsigned NOT NULL DEFAULT 0,
  `spell` int(11) unsigned NOT NULL DEFAULT 0,
  `stacks` int(11) unsigned NOT NULL DEFAULT 1,
  `charges` int(11) unsigned NOT NULL DEFAULT 0,
  `base_points0` float NOT NULL DEFAULT 0,
  `base_points1` float NOT NULL DEFAULT 0,
  `base_points2` float NOT NULL DEFAULT 0,
  `periodic_time0` int(11) unsigned NOT NULL DEFAULT 0,
  `periodic_time1` int(11) unsigned NOT NULL DEFAULT 0,
  `periodic_time2` int(11) unsigned NOT NULL DEFAULT 0,
  `max_duration` int(11) NOT NULL DEFAULT 0,
  `duration` int(11) NOT NULL DEFAULT 0,
  `effect_index_mask` tinyint(3) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`guid`,`caster_guid`,`item_guid`,`spell`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 ROW_FORMAT=DYNAMIC COMMENT='Player System';
