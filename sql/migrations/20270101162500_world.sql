DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101162500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101162500');
-- Add your query below.

-- turtle-dump: on top
-- Vile Poisons: not for Mark for Death.
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` & ~0x800000000 WHERE `entry` IN (16513, 16514, 16515, 16719, 16720);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
