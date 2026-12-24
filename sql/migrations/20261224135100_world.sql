DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224135100');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224135100');
-- Add your query below.


-- turtle-dump: on top
-- Not Alone (41956) asks for a visit to three furbolg tribes, but nothing in
-- TortoiseWoW's data gives credit for it. These invisible objects do, through
-- the custom exploration trigger (30 yards around each). The places are estimates
-- inside the villages.
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `script_name`) VALUES
(7000036, 5, 381, 'Quest 41956 Custom Trigger 1', 0.01, 'custom_exploration_trigger'),
(7000037, 5, 381, 'Quest 41956 Custom Trigger 2', 0.01, 'custom_exploration_trigger'),
(7000038, 5, 381, 'Quest 41956 Custom Trigger 3', 0.01, 'custom_exploration_trigger');
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
-- Winterfall Village
(5039080, 7000036, 1, 6732, -5135, 733.1, 0, 0, 0, 0, 1, 300, 300, 100, 1),
(5039081, 7000036, 1, 6818, -5083, 693.6, 0, 0, 0, 0, 1, 300, 300, 100, 1),
-- the Timbermaw enclave around Gorn One Eye
(5039082, 7000037, 1, 7031, -2106, 588, 0, 0, 0, 0, 1, 300, 300, 100, 1),
-- Greenpaw Village
(5039083, 7000038, 1, 2252, -1387, 84.6, 0, 0, 0, 0, 1, 300, 300, 100, 1),
(5039084, 7000038, 1, 2305, -1434, 86.9, 0, 0, 0, 0, 1, 300, 300, 100, 1);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
