DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101162800');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101162800');
-- Add your query below.

-- turtle-dump: on top
-- Dissolvent Poison ignores armor.
UPDATE `spell_template` SET `customFlags` = `customFlags` | 0x20 WHERE `entry` IN (45876, 45880);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
