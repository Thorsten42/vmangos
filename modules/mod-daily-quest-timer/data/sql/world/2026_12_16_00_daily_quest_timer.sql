CREATE TABLE IF NOT EXISTS `daily_quest_timer` (
  `nextResetTime` bigint(20) unsigned NOT NULL DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

INSERT INTO `daily_quest_timer` (`nextResetTime`) SELECT UNIX_TIMESTAMP(CURDATE() + INTERVAL 1 DAY) FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `daily_quest_timer`);
