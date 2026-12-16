CREATE TABLE IF NOT EXISTS `chat_channels` (
  `id` int(11) NOT NULL DEFAULT 0,
  `flags` int(11) NOT NULL DEFAULT 0,
  `faction_group` int(11) NOT NULL DEFAULT 0,
  `name` text DEFAULT NULL,
  `name_loc1` text DEFAULT NULL,
  `name_loc2` text DEFAULT NULL,
  `name_loc3` text DEFAULT NULL,
  `name_loc4` text DEFAULT NULL,
  `name_loc5` text DEFAULT NULL,
  `name_loc6` text DEFAULT NULL,
  `name_loc7` text DEFAULT NULL,
  `name_flags` int(10) unsigned NOT NULL DEFAULT 0,
  `shortcut` text DEFAULT NULL,
  `shortcut_loc1` text DEFAULT NULL,
  `shortcut_loc2` text DEFAULT NULL,
  `shortcut_loc3` text DEFAULT NULL,
  `shortcut_loc4` text DEFAULT NULL,
  `shortcut_loc5` text DEFAULT NULL,
  `shortcut_loc6` text DEFAULT NULL,
  `shortcut_loc7` text DEFAULT NULL,
  `shortcut_flags` int(10) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

INSERT IGNORE INTO `chat_channels` VALUES (1,3,0,'General - %s','','','','','','','',4128894,'General','','','','','','','',4128894),(2,59,0,'Trade - %s','','','','','','','',4128894,'Trade','','','','','','','',4128894),(22,65539,0,'LocalDefense - %s','','','','','','','',4128894,'LocalDefense','','','','','','','',4128894),(23,65540,0,'WorldDefense','','','','','','','',4128894,'WorldDefense','','','','','','','',4128894),(24,0,0,'LookingForGroup','','','','','','','',4128894,'LookingForGroup','','','','','','','',4128894),(25,131122,0,'GuildRecruitment - %s','','','','','','','',4128894,'GuildRecruitment','','','','','','','',4128894),(27,9,0,'World','','','','','','','',4128894,'World','','','','','','','',4128894);
