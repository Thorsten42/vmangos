DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261219200300');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261219200300');
-- Add your query below.


-- turtle-dump: on top
-- (A fix of Turtle's data that TortoiseWoW's world does not have: the dump
-- keeps Tortoise's rows, and a realm applies this migration after it.)
--
-- No Mercy For The Wicked (41906): a High Elf Refugee (80209) stands in the
-- Shadowforge Cage (3000203) at the Dark Iron camp east of the Farstrider
-- Lodge. go_shadowforge_cage lets the refugee out and counts the cage for the
-- quest. The spawn is back 25 seconds after it left, when the cage closes.
-- TortoiseWoW issue #556 (Dryfree; Michael Serajnik's video of the original);
-- the spawn point is herzeleid1337's (1992010), the height the terrain's.
INSERT IGNORE INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598104, 80209, 0, -5887.58, -4132.51, 388.694, 0.246151, 25, 25, 0, 0); -- High Elf Refugee

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
