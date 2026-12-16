CREATE TABLE IF NOT EXISTS `creature_phase_quest` (
  `entry` mediumint(8) unsigned NOT NULL,
  `quest_id` int(10) unsigned NOT NULL,
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='creature hidden from a player until quest_id is rewarded (was creature_template.phase_quest_id)';

CREATE TABLE IF NOT EXISTS `gameobject_phase_quest` (
  `entry` mediumint(8) unsigned NOT NULL,
  `quest_id` int(10) unsigned NOT NULL,
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='gameobject hidden from a player until quest_id is rewarded (was gameobject_template.phase_quest_id)';

INSERT IGNORE INTO `creature_phase_quest` VALUES (60434, 40060);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60435, 40383);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60436, 40060);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60437, 40060);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60438, 40060);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60439, 40060);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60440, 40060);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60444, 40129);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60445, 40131);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60643, 40357);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60644, 40361);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60863, 40346);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60864, 40346);
INSERT IGNORE INTO `creature_phase_quest` VALUES (60865, 40346);
INSERT IGNORE INTO `creature_phase_quest` VALUES (61458, 40950);
INSERT IGNORE INTO `creature_phase_quest` VALUES (61595, 41030);
INSERT IGNORE INTO `creature_phase_quest` VALUES (61843, 41234);
INSERT IGNORE INTO `creature_phase_quest` VALUES (61987, 41326);
INSERT IGNORE INTO `creature_phase_quest` VALUES (65138, 65007);
INSERT IGNORE INTO `creature_phase_quest` VALUES (65139, 65006);
INSERT IGNORE INTO `creature_phase_quest` VALUES (65140, 65006);
INSERT IGNORE INTO `gameobject_phase_quest` VALUES (105181, 40060);
INSERT IGNORE INTO `gameobject_phase_quest` VALUES (2010873, 40361);
