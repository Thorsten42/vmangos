DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261222012000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261222012000');
-- Add your query below.


-- Stormwind City Guard 79859 patrols from the gate's deck down the stone
-- abutment to the lake shore (waypoints 4 to 5). The deck stays level for
-- 3.3 yards behind waypoint 4 before the slope begins, and the path the core
-- builds from a waypoint starts with one 8 yard step, so the guard cut
-- through that edge: up to 0.9 yards inside the stone for 6 yards on every
-- descent. A waypoint on the edge makes the path bend there.
UPDATE `creature_movement` SET `point` = `point` + 1 WHERE `id` = 79859 AND `point` >= 5 ORDER BY `point` DESC;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`, `straight_path`) VALUES
(79859, 5, -9028.85, 448.83, 93.2955, 5.28532, 0, 0, 0, 0, 0);


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
