DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101163300');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101163300');
-- Add your query below.

-- turtle-dump: on top
-- Concussion Blow ignores armor.
UPDATE `spell_template` SET `customFlags` = `customFlags` | 0x20 WHERE `entry` IN (12809, 51600, 51601, 51602);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
