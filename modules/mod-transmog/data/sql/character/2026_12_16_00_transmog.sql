CREATE TABLE IF NOT EXISTS `character_transmogs` (
  `guid` int(10) unsigned NOT NULL,
  `itemId` int(10) unsigned NOT NULL,
  PRIMARY KEY (`guid`,`itemId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='transmog collection: item appearances a character has learned';

CREATE TABLE IF NOT EXISTS `mod_transmog_item` (
  `item_guid` int(10) unsigned NOT NULL,
  `owner_guid` int(10) unsigned NOT NULL,
  `source_item` int(10) unsigned NOT NULL,
  PRIMARY KEY (`item_guid`),
  KEY `idx_owner` (`owner_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='the appearance (source item entry) an item instance shows';
