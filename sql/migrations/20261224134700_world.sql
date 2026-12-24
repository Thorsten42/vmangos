DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224134700');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224134700');
-- Add your query below.


-- turtle-dump: on top
-- Creatures of TortoiseWoW that have a template but stand nowhere in its world
-- data. Places and respawn times come from pfQuest-turtle (0bc7bf4, August
-- 2025), whose lists were made from the original's own database. Heights were
-- read from this server's maps, facings are estimates.
-- Frosty (Winter Veil, event 2): his gossip is the only way into the Winter Veil Vale (map 813).
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598105, 50661, 0, -8642.2, 758.6, 97.29, 5.6, 120, 120, 0, 0),
(2598106, 50661, 0, -4894.7, -960.4, 501.5, 2.72, 120, 120, 0, 0),
(2598107, 50661, 0, 1638.2, 239.85, -43.1, 4.0, 120, 120, 0, 0),
(2598108, 50661, 0, 4467.8, -2904.0, 12.09, 1.6, 120, 120, 0, 0),
(2598109, 50661, 1, 9927.4, 2526.4, 1319.88, 4.9, 120, 120, 0, 0),
(2598110, 50661, 1, -1255.2, 62.0, 127.6, 4.9, 120, 120, 0, 0),
(2598111, 50661, 1, 1601.3, -4453.4, 7.74, 2.39, 120, 120, 0, 0);
INSERT INTO `game_event_creature` (`guid`, `event`) SELECT `guid`, 2 FROM `creature` WHERE `guid` BETWEEN 2598105 AND 2598111;
-- Forest Boar
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598112, 62260, 0, -354, -992, 57.31, 2.4, 300, 300, 10, 1),
(2598113, 62260, 0, -354, -225, 61.77, 4.8, 300, 300, 10, 1),
(2598114, 62260, 0, -277, -493, 60.94, 0.92, 300, 300, 10, 1),
(2598115, 62260, 0, -242, 8, 64.41, 3.32, 300, 300, 10, 1),
(2598116, 62260, 0, -227, -712, 61.86, 5.72, 300, 300, 10, 1),
(2598117, 62260, 0, -908, -258, 54.24, 1.83, 300, 300, 10, 1),
(2598118, 62260, 0, -771, 292, 46.45, 4.23, 300, 300, 10, 1),
(2598119, 62260, 0, -754, -201, 37.51, 0.35, 300, 300, 10, 1),
(2598120, 62260, 0, -579, -1260, 59.72, 2.75, 300, 300, 10, 1),
(2598121, 62260, 0, -897, 4, 28.68, 5.15, 120, 120, 10, 1),
(2598122, 62260, 0, -575, -322, 46.72, 1.27, 120, 120, 10, 1),
(2598123, 62260, 0, -558, -495, 36.76, 3.67, 120, 120, 10, 1);
-- Elder Forest Boar
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598124, 62261, 0, -1386, -1137, 35.74, 6.07, 300, 300, 10, 1),
(2598125, 62261, 0, -1119, -1218, 51.23, 2.18, 300, 300, 10, 1),
(2598126, 62261, 0, -1036, -927, 44.18, 4.58, 300, 300, 10, 1),
(2598127, 62261, 0, -961, -1263, 55.81, 0.7, 300, 300, 10, 1),
(2598128, 62261, 0, -844, -738, 8.04, 3.1, 300, 300, 10, 1),
(2598129, 62261, 0, -522, 347, 88.25, 5.5, 300, 300, 10, 1),
(2598130, 62261, 0, -1243, -1106, 36.88, 1.62, 120, 120, 10, 1);
-- Blacktooth Grunt, guards of the Black Tooth Grin's camp in the Swamp of Sorrows
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598131, 60664, 0, -10295.2, -3385.9, 23.02, 5.9, 120, 120, 0, 0),
(2598132, 60664, 0, -10391.5, -3372.1, 22.51, 3.27, 120, 120, 0, 0),
(2598133, 60664, 0, -10383.9, -3356.0, 23.19, 2.89, 120, 120, 0, 0),
(2598134, 60664, 0, -10367.1, -3390.4, 23.27, 3.98, 120, 120, 0, 0),
(2598135, 60664, 0, -10342.6, -3337.7, 23.13, 1.49, 120, 120, 0, 0),
(2598136, 60664, 0, -10327.3, -3342.3, 22.76, 0.93, 120, 120, 0, 0),
(2598137, 60664, 0, -10304.4, -3362.9, 20.44, 0.08, 120, 120, 0, 0),
(2598138, 60664, 0, -10295.2, -3390.4, 23.16, 5.83, 120, 120, 0, 0);
-- Raider Vilefeast
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598139, 60665, 0, -10350.2, -3385.9, 22.68, 1.11, 120, 120, 0, 0);
-- Bannermaster Shonte Daud
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598140, 60662, 0, -10362.5, -3365.2, 22.36, 3.8, 120, 120, 0, 0);
-- Rholgast (quest 41393)
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598141, 62065, 0, -7540.3, -1746.2, 218.6, 0, 60, 60, 0, 0);
-- Sithendrus, guard of the Dragon Brazier (quest 41397)
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598142, 62104, 0, 1185.6, -4261.7, 229.11, 2.4, 120, 120, 0, 0);
-- Grommash Hellscream (quest 41544)
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598143, 62111, 1, 1636.4, -3074.8, 87.77, 0, 120, 120, 0, 0);
-- Rethevus (quests 41860, 41861)
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598144, 62741, 1, 7775.8, -2895.5, 467.4, 0, 60, 60, 0, 0);
-- Ralwen Ivon in the hidden repository of the Tower of Karazhan (quests 41713, 41714)
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598145, 62582, 814, -11234.5, -1698.1, 179.24, 0, 604800, 604800, 0, 0);
-- Ol' Gazeno
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598146, 62080, 1, 5037.4, -6649.2, 4.88, 0, 120, 120, 0, 0);
-- Jr. Architect Buford
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598147, 62102, 0, 2030.0, 2825.5, 2.34, 3.9, 120, 120, 0, 0);
-- Konrad Bardak
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598148, 60428, 0, -737.3, -280.8, 19.21, 0, 120, 120, 0, 0);
-- Darlen Darkgrin in the Hateforge Quarry
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598149, 60828, 0, -8290.3, -3031.8, 224.41, 5.41, 64800, 64800, 0, 0);
-- Goblin Corpse
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598150, 62510, 1, 4919.0, -6405.8, 125.01, 2.2, 120, 120, 0, 0);
-- Riding Wyvern
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598151, 51685, 1, 2846.3, -4818.6, 272.25, 0, 120, 120, 0, 0);
-- Obsidian Feral Raptor beside Jama'nali
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598152, 93347, 1, -7838.9, -2086.3, -273.25, 1.5, 300, 300, 0, 0);
-- Amberpaw Alpha
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598153, 62134, 0, -8063.4, 1136.6, 37.94, 0.6, 120, 120, 0, 0);
-- The corpse lies on the ground.
INSERT INTO `creature_addon` (`guid`, `patch`, `stand_state`) VALUES (2598150, 0, 7);
-- Greater Brown Recluse
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598154, 62248, 0, -6233.5, -4539.2, 225.46, 4.02, 120, 120, 10, 1);
-- Kitefin Shark
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598155, 62354, 0, -8803.3, 2373.5, -25, 0.13, 300, 300, 15, 1),
(2598156, 62354, 0, -7701.1, 2974.5, -25, 2.53, 300, 300, 15, 1);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
