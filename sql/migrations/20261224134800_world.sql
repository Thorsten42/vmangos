DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224134800');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224134800');
-- Add your query below.


-- turtle-dump: on top
-- Quest objects of TortoiseWoW that have a template and loot but stand nowhere in
-- its world data. Places come from pfQuest-turtle (0bc7bf4, August 2025), whose
-- lists were made from the original's own database. Heights were read from this
-- server's maps, facings are estimates.
-- Camp of the goblin who took over Zappo's broadcast, Azshara (quests 41650, 41651).
-- The dagger sticks in the corpse's chest, the hidden locker stands behind the machine.
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039002, 2000054, 1, 4923.5, -6400.5, 126.15, 1.571, 0.0, 0.0, 0.707179, 0.707035, 300, 300, 100, 1),
(5039003, 2000080, 1, 4923.0, -6402.5, 125.74, 3.142, 0.0, 0.0, 1.0, -0.000204, 300, 300, 100, 1),
(5039004, 2002951, 1, 4923.5, -6398.8, 126.43, 3.142, 0.0, 0.0, 1.0, -0.000204, 300, 300, 100, 1),
(5039005, 2002926, 1, 4925.4, -6402.4, 126.37, 0.4, 0.0, 0.0, 0.198669, 0.980067, 300, 300, 100, 1),
(5039006, 2003228, 1, 4925.8, -6401.2, 126.55, 0.9, 0.0, 0.0, 0.434966, 0.900447, 300, 300, 100, 1),
(5039007, 2003229, 1, 4926.0, -6400.2, 126.7, 2.6, 0.0, 0.0, 0.963558, 0.267499, 300, 300, 100, 1),
(5039008, 2003230, 1, 4926.4, -6398.6, 126.91, 0.3, 0.0, 0.0, 0.149438, 0.988771, 300, 300, 100, 1),
(5039009, 2003004, 1, 4920.2, -6401.6, 125.46, 2.0, 0.0, 0.0, 0.841471, 0.540302, 300, 300, 100, 1),
(5039010, 2008789, 1, 4919.3, -6406.2, 125.76, 0.6, -0.18467, 0.596987, 0.230715, 0.745838, 300, 300, 100, 1),
(5039011, 2000055, 1, 4922.4, -6416.0, 127.62, 0.0, 0.0, 0.0, 0.0, 1.0, 300, 300, 100, 1),
(5039012, 2004968, 1, 4923.2, -6410.6, 125.95, 3.0, 0.0, 0.0, 0.997495, 0.070737, 300, 300, 100, 1),
(5039013, 2002972, 1, 4921.6, -6409.2, 125.52, 0.7, 0.0, 0.0, 0.342898, 0.939373, 300, 300, 100, 1),
(5039014, 2020167, 1, 4923.9, -6412.6, 126.51, 1.9, 0.0, 0.0, 0.813416, 0.581683, 300, 300, 100, 1);
-- Zappo's Recording Box beside Zappo Zapblast, Everlook (quest 41649).
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039015, 2020166, 1, 6782.3, -4662.3, 723.89, 1.571, 0.0, 0.0, 0.707179, 0.707035, 300, 300, 100, 1);
-- Dragon Brazier, guarded by Sithendrus (quest 41397).
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039016, 2020130, 0, 1191.9, -4271.1, 229.15, 0.0, 0.0, 0.0, 0.0, 1.0, 300, 300, 100, 1);
-- Staff of Chen, planted upright in the ground of Theramore's battlefield (quest 41520).
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039017, 2020131, 1, -3349.3, -4261.5, 18.89, 0.8, 0.26258, -0.62106, 0.287573, 0.680175, 300, 300, 100, 1);
-- Willey's Personal Stache, Stratholme (quest 41529).
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039018, 2020132, 329, 3565.2, -2932.6, 125.0, 2.2, 0.0, 0.0, 0.891207, 0.453596, 300, 300, 100, 1);
-- Eskhandar, the tree on his grave near the western Twin Colossal, Feralas (quest 41547).
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039019, 2020133, 1, -3321.1, 2397.6, 42.94, 0.0, 0.0, 0.0, 0.0, 1.0, 300, 300, 100, 1);
-- Plans of the goldsmiths and gemologists: Scholomance, Stratholme, Hateforge Quarry, Lower Blackrock Spire.
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039020, 2020101, 289, 225.5, 176.5, 109.72, 0.9, 0.0, 0.0, 0.434966, 0.900447, 300, 300, 100, 1),
(5039021, 2020102, 329, 3674.2, -3507.5, 138.12, 2.4, 0.0, 0.0, 0.932039, 0.362358, 300, 300, 100, 1),
(5039022, 2020103, 808, -8302.2, -3458.3, 173.4, 1.1, 0.0, 0.0, 0.522687, 0.852525, 300, 300, 100, 1),
(5039023, 2020104, 229, -35.0, -461.2, 16.6, 0.5, 0.0, 0.0, 0.247404, 0.968912, 300, 300, 100, 1);
-- Books in the Tower of Karazhan: "Vorgendor" (quest 41087) in the worgen camp on the Broken Stair,
-- "Solutions To Arcane Resonance" (quest 41713) in the Guardian's Library.
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039024, 2020126, 814, -11054.4, -1994.4, 158.25, 2.6, 0.0, 0.0, 0.963558, 0.267499, 300, 300, 100, 1),
(5039025, 2020187, 814, -11237.3, -1821.6, 223.94, 0.8, 0.0, 0.0, 0.389418, 0.921061, 300, 300, 100, 1);
-- Viridian Mushroom, Jademir Lake in Feralas (quest 41396).
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039026, 2020129, 1, -3131.2, 1806.8, 44.03, 3.4, 0.0, 0.0, 0.991665, -0.128844, 300, 300, 100, 1),
(5039027, 2020129, 1, -3121.9, 1952.8, 37.74, 5.8, 0.0, 0.0, 0.239249, -0.970958, 300, 300, 100, 1),
(5039028, 2020129, 1, -3089.5, 1869.4, 38.45, 1.917, 0.0, 0.0, 0.81833, 0.574748, 300, 300, 100, 1),
(5039029, 2020129, 1, -3084.8, 1723.4, 42.05, 4.317, 0.0, 0.0, 0.832216, -0.554451, 300, 300, 100, 1),
(5039030, 2020129, 1, -3075.6, 1980.6, 32.09, 0.433, 0.0, 0.0, 0.214813, 0.976655, 300, 300, 100, 1),
(5039031, 2020129, 1, -3010.7, 2084.8, 29.35, 2.833, 0.0, 0.0, 0.98812, 0.153685, 300, 300, 100, 1),
(5039032, 2020129, 1, -2964.4, 1688.7, 38.51, 5.233, 0.0, 0.0, 0.501293, -0.865277, 300, 300, 100, 1),
(5039033, 2020129, 1, -2936.6, 2057.0, 28.69, 1.35, 0.0, 0.0, 0.624897, 0.780707, 300, 300, 100, 1),
(5039034, 2020129, 1, -2922.7, 1876.3, 36.29, 3.75, 0.0, 0.0, 0.954086, -0.299534, 300, 300, 100, 1),
(5039035, 2020129, 1, -2904.1, 1966.7, 30.38, 6.15, 0.0, 0.0, 0.066543, -0.997784, 300, 300, 100, 1),
(5039036, 2020129, 1, -2871.7, 2091.8, 43.22, 2.267, 0.0, 0.0, 0.9059, 0.423492, 300, 300, 100, 1),
(5039037, 2020129, 1, -2862.4, 1813.8, 30.65, 4.667, 0.0, 0.0, 0.722971, -0.690879, 300, 300, 100, 1),
(5039038, 2020129, 1, -2857.8, 1667.8, 34.76, 0.784, 0.0, 0.0, 0.382037, 0.924147, 300, 300, 100, 1),
(5039039, 2020129, 1, -2853.2, 1786.0, 30.06, 3.184, 0.0, 0.0, 0.999775, -0.021202, 300, 300, 100, 1),
(5039040, 2020129, 1, -2853.2, 1758.2, 30.18, 5.583, 0.0, 0.0, 0.342985, -0.939341, 300, 300, 100, 1),
(5039041, 2020129, 1, -2834.6, 1681.7, 33.57, 1.7, 0.0, 0.0, 0.75128, 0.659983, 300, 300, 100, 1),
(5039042, 2020129, 1, -2830.0, 2084.8, 40.97, 4.1, 0.0, 0.0, 0.887362, -0.461073, 300, 300, 100, 1),
(5039043, 2020129, 1, -2816.1, 1945.8, 28.46, 0.217, 0.0, 0.0, 0.108287, 0.99412, 300, 300, 100, 1),
(5039044, 2020129, 1, -2755.9, 1751.2, 30.74, 2.617, 0.0, 0.0, 0.965797, 0.259299, 300, 300, 100, 1),
(5039045, 2020129, 1, -2732.7, 1931.9, 34.85, 5.017, 0.0, 0.0, 0.591641, -0.806202, 300, 300, 100, 1),
(5039046, 2020129, 1, -2723.4, 1897.2, 31.28, 1.134, 0.0, 0.0, 0.537104, 0.843516, 300, 300, 100, 1),
(5039047, 2020129, 1, -2723.4, 1688.7, 30.07, 3.534, 0.0, 0.0, 0.980814, -0.194947, 300, 300, 100, 1),
(5039048, 2020129, 1, -2714.2, 1862.4, 31.95, 5.934, 0.0, 0.0, 0.173707, -0.984797, 300, 300, 100, 1),
(5039049, 2020129, 1, -2700.3, 1973.6, 30.61, 2.05, 0.0, 0.0, 0.854714, 0.519099, 300, 300, 100, 1);
-- Ravasaur Egg, Un'Goro Crater (quest 41769).
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039050, 2020218, 1, -7949.9, -1790.3, -273.69, 4.45, 0.0, 0.0, 0.793533, -0.608528, 300, 300, 100, 1),
(5039051, 2020218, 1, -7875.9, -1805.1, -271.62, 0.567, 0.0, 0.0, 0.279718, 0.960082, 300, 300, 100, 1),
(5039052, 2020218, 1, -7769.8, -1956.8, -272.15, 2.967, 0.0, 0.0, 0.996192, 0.087185, 300, 300, 100, 1),
(5039053, 2020218, 1, -7747.6, -1723.7, -272.22, 5.367, 0.0, 0.0, 0.442238, -0.896898, 300, 300, 100, 1),
(5039054, 2020218, 1, -7614.4, -1930.9, -271.74, 1.484, 0.0, 0.0, 0.675763, 0.737119, 300, 300, 100, 1),
(5039055, 2020218, 1, -7594.7, -1771.8, -273.94, 3.884, 0.0, 0.0, 0.931891, -0.362737, 300, 300, 100, 1),
(5039056, 2020218, 1, -7518.2, -1831.0, -273.07, 0.001, 0.0, 0.0, 0.0005, 1.0, 300, 300, 100, 1),
(5039057, 2020218, 1, -7508.3, -1945.7, -270.76, 2.4, 0.0, 0.0, 0.932039, 0.362358, 300, 300, 100, 1),
(5039058, 2020218, 1, -7463.9, -1956.8, -272.05, 4.8, 0.0, 0.0, 0.675463, -0.737394, 300, 300, 100, 1),
(5039059, 2020218, 1, -7449.1, -2112.2, -271.34, 0.917, 0.0, 0.0, 0.442604, 0.896717, 300, 300, 100, 1),
(5039060, 2020218, 1, -7394.9, -1734.8, -279.71, 3.317, 0.0, 0.0, 0.996156, -0.087591, 300, 300, 100, 1),
(5039061, 2020218, 1, -7283.9, -2123.3, -272.48, 5.717, 0.0, 0.0, 0.279327, -0.960196, 300, 300, 100, 1),
(5039062, 2020218, 1, -7207.4, -2027.1, -271.67, 1.834, 0.0, 0.0, 0.793781, 0.608204, 300, 300, 100, 1),
(5039063, 2020218, 1, -7167.9, -1853.2, -273.2, 4.234, 0.0, 0.0, 0.854503, -0.519447, 300, 300, 100, 1);
-- Sap of Aessina at her shrine in Ashenvale (quest 41963, version 1.18.1). The places come from a newer,
-- player-kept version of pfQuest-turtle.
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039064, 2020316, 1, 2623, 430, 74.68, 0.351, 0.0, 0.0, 0.1746, 0.984639, 300, 300, 100, 1),
(5039065, 2020316, 1, 2658, 426, 72.98, 2.751, 0.0, 0.0, 0.98099, 0.194057, 300, 300, 100, 1);
-- Dreamsight Gem Spell Focus (invisible) on the platform before the dream portal of the Twilight Grove:
-- without it nobody can use the gem of quest 41398. "Peer into the Dreamsight Gem atop the stone ramp."
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039066, 2011110, 0, -10365, -421.5, 64.6, 0.0, 0.0, 0.0, 0.0, 1.0, 300, 300, 100, 1);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
