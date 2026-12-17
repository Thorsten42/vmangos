-- The weekly honor count of the spendable currency (the weekly cap): which honor week it belongs to and how much was credited in it.
-- Guarded: runs on a table that already has the columns (the module adds them at start as well).
CREATE TABLE IF NOT EXISTS `character_merchant_currency` (
  `guid` int(10) unsigned NOT NULL,
  `honor` int(10) unsigned NOT NULL DEFAULT 0,
  `conquest` int(10) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

SET @has := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_merchant_currency' AND COLUMN_NAME = 'weekly_honor');
SET @sql := IF(@has = 0, 'ALTER TABLE `character_merchant_currency` ADD COLUMN `weekly_honor` int(10) unsigned NOT NULL DEFAULT 0', 'DO 0');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @has := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_merchant_currency' AND COLUMN_NAME = 'week_begin_day');
SET @sql := IF(@has = 0, 'ALTER TABLE `character_merchant_currency` ADD COLUMN `week_begin_day` int(10) unsigned NOT NULL DEFAULT 0', 'DO 0');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
