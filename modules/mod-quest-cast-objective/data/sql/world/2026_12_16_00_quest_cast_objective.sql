CREATE TABLE IF NOT EXISTS `quest_cast_objective` (
  `entry` mediumint(8) unsigned NOT NULL,
  `idx` tinyint(3) unsigned NOT NULL,
  `spell_id` int(10) unsigned NOT NULL,
  `player_guid` int(11) NOT NULL,
  `player_class` tinyint(4) NOT NULL DEFAULT 0,
  `objective_text` varchar(64) DEFAULT NULL,
  PRIMARY KEY (`entry`, `idx`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
