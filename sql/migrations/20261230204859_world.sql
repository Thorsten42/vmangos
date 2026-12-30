DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261230204859');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261230204859');
-- Add your query below.

-- turtle-dump: on top

-- Wailing Caverns, Winding Chasm: the 1.18.1 client's cave has new ground here, above the old floor.
-- A Large Battered Chest and a Serpentbloom (with its trap) still stood on the old floor.
UPDATE `gameobject` SET `position_z` = -64.8786 WHERE `guid` = 287 AND `id` = 75293;
UPDATE `gameobject` SET `position_z` = `position_z` + 0.22 WHERE `guid` IN (93902, 93927) AND `id` IN (19535, 13891);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
