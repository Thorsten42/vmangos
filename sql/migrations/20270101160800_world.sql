DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101160800');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101160800');
-- Add your query below.

-- turtle-dump: on top
-- Rapid Fire shortens Steady Shot's cast too, not only Aimed Shot's.
UPDATE `spell_template` SET `effectItemType2` = `effectItemType2` | 0x1000000000 WHERE `entry` = 3045;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
