DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261228200000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261228200000');
-- Add your query below.


-- turtle-dump: on top
-- Ursol sleeps in the middle of the clearing, a guard on each side of him.
UPDATE `creature` SET `position_x` = -7556.6, `position_y` = -3696.9, `position_z` = 375.6 WHERE `guid` = 4000201;


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
