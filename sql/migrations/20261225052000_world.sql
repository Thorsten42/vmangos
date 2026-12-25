DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261225052000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261225052000');
-- Add your query below.


-- turtle-dump: on top
-- The quest Stones of Binding (651) calls up a column of light at each of its
-- four stones. The scripts still named the old numbers of those columns, which
-- are Incendicite veins in the Wetlands here, and the columns themselves were
-- missing. This adds the four columns and points the scripts to them, as in
-- VMaNGOS.

INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(30236, 2870, 0, -846.386, -3268.44, 78.0382, 2.80998, 0, 0, 0, 0, -62, -62, 0, 0),
(30237, 2870, 0, -1351.07, -2740.23, 59.4078, 4.5204, 0, 0, 0, 0, -62, -62, 0, 0),
(30238, 2870, 0, -855.483, -1783.25, 39.6292, 4.31097, 0, 0, 0, 0, -62, -62, 0, 0),
(30239, 2870, 0, -1510.17, -2171.2, 17.2624, 4.34587, 0, 0, 0, 0, -62, -62, 0, 0);
UPDATE `gameobject_scripts` SET `datalong` = 30236 WHERE `id` = 15216 AND `command` = 9 AND `datalong` = 443;
UPDATE `gameobject_scripts` SET `datalong` = 30237 WHERE `id` = 16598 AND `command` = 9 AND `datalong` = 444;
UPDATE `gameobject_scripts` SET `datalong` = 30238 WHERE `id` = 15398 AND `command` = 9 AND `datalong` = 445;
UPDATE `quest_end_scripts` SET `datalong` = 30239 WHERE `id` = 651 AND `command` = 9 AND `datalong` = 446;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
