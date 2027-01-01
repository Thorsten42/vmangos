DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101090100');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101090100');
-- Add your query below.

-- turtle-dump: on top
-- Esoch Steelweaver, the Thorn Gorge battlemaster of Undercity, stood nowhere. The direction is a guess: towards the middle of the hall.
DELETE FROM `creature` WHERE `guid` = 2597762;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `patch_min`, `patch_max`) VALUES
(2597762, 63208, 0, 1320.0, 292.3, -63.69, 2.51, 300, 300, 0, 0, 10);
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
