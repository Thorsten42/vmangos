DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101163200');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101163200');
-- Add your query below.

-- turtle-dump: on top
-- Warrior's Wrath makes Whirlwind and Master Strike cheaper too.
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 0x4800000000 WHERE `entry` = 21887;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
