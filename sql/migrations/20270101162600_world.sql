DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101162600');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101162600');
-- Add your query below.

-- turtle-dump: on top
-- Lethality counts for Mark for Death too.
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 0x800000000 WHERE `entry` IN (14128, 14132, 14135, 14136, 14137);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
