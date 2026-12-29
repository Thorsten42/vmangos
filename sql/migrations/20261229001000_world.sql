DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261229001000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261229001000');
-- Add your query below.


-- turtle-dump: on top
-- The four Stones of Dreams and the Almanac of the Nether. A reconstruction: the 1.18.1 client's quest
-- addon lists the places, and each quest names a script for its end that TortoiseWoW's world does not
-- have. The quest texts say who answers: Lethon in Ashenvale, Ysondre in Feralas, Taerar in Duskwood,
-- Emeriss in the Hinterlands, Concavius in Desolace. They appear where the dragons and Concavius stand
-- otherwise and leave after 30 minutes without a fight.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 5039316 AND 5039320;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`, `spawn_flags`, `visibility_mod`, `patch_min`, `patch_max`) VALUES
(5039316, 2020302, 1, 3198.07, -3694.72, 121.42, 5.9310, 0, 0, 0.175201, -0.984533, 300, 300, 100, 1, 0, 0, 0, 10),
(5039317, 2020303, 1, -2913.87, 1888.83, 35.13, 6.1725, 0, 0, 0.055314, -0.998469, 300, 300, 100, 1, 0, 0, 0, 10),
(5039318, 2020304, 0, -10417.05, -411.1, 45.12, 2.1265, 0, 0, 0.873949, 0.486017, 300, 300, 100, 1, 0, 0, 0, 10),
(5039319, 2020305, 0, 763.92, -4032.07, 93.49, 0.5392, 0, 0, 0.266336, 0.963880, 300, 300, 100, 1, 0, 0, 0, 10),
(5039320, 2020306, 1, -1974.12, 527.22, 166.51, 0.2246, 0, 0, 0.112064, 0.993701, 300, 300, 100, 1, 0, 0, 0, 10);

DELETE FROM `quest_end_scripts` WHERE `id` IN (41923, 41924, 41925, 41926, 41929);
INSERT INTO `quest_end_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(41923, 3, 0, 10, 14888, 1800000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 3301.05, -3732.57, 173.54, 2.9147, 0, 'Stone of Dreams, Ashenvale: summon Lethon'),
(41924, 3, 0, 10, 14887, 1800000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, -2872.66, 1884.25, 52.73, 2.6529, 0, 'Stone of Dreams, Feralas: summon Ysondre'),
(41925, 3, 0, 10, 14890, 1800000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, -10428.8, -392.18, 43.74, 0.9324, 0, 'Stone of Dreams, Duskwood: summon Taerar'),
(41926, 3, 0, 10, 14889, 1800000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 852.87, -3978.85, 145.92, 3.4034, 0, 'Stone of Dreams, Hinterlands: summon Emeriss'),
(41929, 3, 0, 10, 63114, 1800000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, -1962.77, 545.57, 166.4, 0.2246, 0, 'Bursting Mana Shard: summon Concavius');

-- The second Concavius has the abilities of the first.
UPDATE `creature_template` SET `script_name` = 'boss_concavius' WHERE `entry` = 63114;


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
