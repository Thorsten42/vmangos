DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261229000000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261229000000');
-- Add your query below.


-- turtle-dump: on top
-- Five quests of the 1.18.1 world that nobody gave out. Givers, takers and places as the 1.18.1
-- client's quest addon lists them; the heights are the ground's.

-- A Familiar Disturbance: Akh Z'ador. Duality of Flame: Firespeaker Bewali.
-- Core of the Elements and Loktanag the Pure: Muln Earthfury.
DELETE FROM `creature_questrelation` WHERE (`id`, `quest`) IN ((91782, 41921), (62796, 41941), (62802, 41987), (62802, 42009));
INSERT INTO `creature_questrelation` (`id`, `quest`, `patch_min`, `patch_max`) VALUES
(91782, 41921, 0, 10),
(62796, 41941, 0, 10),
(62802, 41987, 0, 10),
(62802, 42009, 0, 10);
DELETE FROM `creature_involvedrelation` WHERE (`id`, `quest`) IN ((62802, 41987), (62802, 42009));
INSERT INTO `creature_involvedrelation` (`id`, `quest`, `patch_min`, `patch_max`) VALUES
(62802, 41987, 0, 10),
(62802, 42009, 0, 10);

-- Volcanic Soil around Fire Plume Ridge and the Twisted Tree Saplings of the Plaguelands.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 5039301 AND 5039315;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`, `spawn_flags`, `visibility_mod`, `patch_min`, `patch_max`) VALUES
(5039301, 2020310, 1, -7100.1, -1120.94, -266.17, 0.0338, 0, 0, 0.016899, 0.999857, 300, 300, 100, 1, 0, 0, 0, 10),
(5039302, 2020310, 1, -7155.11, -1122.05, -270.31, 2.3718, 0, 0, 0.926837, 0.375463, 300, 300, 100, 1, 0, 0, 0, 10),
(5039303, 2020310, 1, -7220.97, -1150.17, -257.97, 2.1066, 0, 0, 0.869060, 0.494706, 300, 300, 100, 1, 0, 0, 0, 10),
(5039304, 2020310, 1, -7124.03, -1170.15, -234.02, 2.1402, 0, 0, 0.877249, 0.480037, 300, 300, 100, 1, 0, 0, 0, 10),
(5039305, 2020310, 1, -7339.12, -1180.14, -271.02, 0.9219, 0, 0, 0.444799, 0.895630, 300, 300, 100, 1, 0, 0, 0, 10),
(5039306, 2020310, 1, -7109.97, -1298.17, -186.19, 2.7434, 0, 0, 0.980246, 0.197784, 300, 300, 100, 1, 0, 0, 0, 10),
(5039307, 2020310, 1, -7341.09, -1307.05, -260.69, 1.1683, 0, 0, 0.551491, 0.834181, 300, 300, 100, 1, 0, 0, 0, 10),
(5039308, 2020310, 1, -7159.05, -1348.86, -184.39, 4.0035, 0, 0, 0.908568, -0.417737, 300, 300, 100, 1, 0, 0, 0, 10),
(5039309, 2020310, 1, -7195.07, -1358.85, -184.39, 0.1911, 0, 0, 0.095405, 0.995439, 300, 300, 100, 1, 0, 0, 0, 10),
(5039310, 2020310, 1, -7252.05, -1422.12, -233.02, 2.4617, 0, 0, 0.942773, 0.333436, 300, 300, 100, 1, 0, 0, 0, 10),
(5039311, 2020310, 1, -7060.88, -1449.13, -262.73, 5.7201, 0, 0, 0.277838, -0.960628, 300, 300, 100, 1, 0, 0, 0, 10),
(5039312, 2020310, 1, -7321.11, -1449.87, -241.16, 5.6801, 0, 0, 0.296994, -0.954879, 300, 300, 100, 1, 0, 0, 0, 10),
(5039313, 2020311, 0, 3428.04, -4859.0, 167.19, 2.9899, 0, 0, 0.997125, 0.075774, 300, 300, 100, 1, 0, 0, 0, 10),
(5039314, 2020311, 0, 3341.05, -4949.97, 159.44, 4.0112, 0, 0, 0.906953, -0.421232, 300, 300, 100, 1, 0, 0, 0, 10),
(5039315, 2020311, 0, 3392.94, -5018.87, 167.35, 1.0412, 0, 0, 0.497401, 0.867521, 300, 300, 100, 1, 0, 0, 0, 10);


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
