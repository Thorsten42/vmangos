DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261230210715');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261230210715');
-- Add your query below.

-- turtle-dump: on top

-- Enraging Waistwraps (Vangros, Wailing Caverns): 5 armor is a slip, green leather belts of item level 22 have 45.
UPDATE `item_template` SET `armor` = 45 WHERE `entry` = 55374 AND `armor` = 5;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
