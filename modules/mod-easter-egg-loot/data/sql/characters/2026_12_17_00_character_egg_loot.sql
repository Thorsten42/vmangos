-- mod-easter-egg-loot: the per-character ledger of looted eggs (the module also creates it at registration if missing).
CREATE TABLE IF NOT EXISTS `character_egg_loot` (
  `id` int(10) unsigned NOT NULL,
  `player_guid` int(10) unsigned NOT NULL,
  `item_entry` int(10) unsigned NOT NULL,
  `item_guid` int(10) unsigned NOT NULL,
  `refunded` tinyint(3) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`),
  KEY `idx_player` (`player_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
