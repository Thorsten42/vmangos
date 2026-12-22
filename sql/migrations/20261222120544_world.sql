DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261222120544');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261222120544');
-- Add your query below.


-- Twelve creatures on the Moonwhisper Coast (map 1) spawn 1.3 to 3.6 yards
-- inside the terrain, so nothing walkable is under them and they find no path
-- to an attacker. Each one goes up to the terrain height at its position.
UPDATE `creature` SET `position_z` = 12.00 WHERE `guid` = 2592652; -- Blackroot Warrior, was 10.66
UPDATE `creature` SET `position_z` = 11.84 WHERE `guid` = 2592606; -- Blackroot Warrior, was 10.40
UPDATE `creature` SET `position_z` = 13.51 WHERE `guid` = 2592601; -- Blackroot Forager, was 11.63
UPDATE `creature` SET `position_z` = 10.98 WHERE `guid` = 2592646; -- Blackroot Tracker, was 9.00
UPDATE `creature` SET `position_z` = 8.07 WHERE `guid` = 2592699; -- Blackroot Ursa, was 5.73
UPDATE `creature` SET `position_z` = 16.52 WHERE `guid` = 2592686; -- Blackroot Pathfinder, was 14.04
UPDATE `creature` SET `position_z` = 22.10 WHERE `guid` = 2592683; -- Blackroot Pathfinder, was 19.32
UPDATE `creature` SET `position_z` = 32.34 WHERE `guid` = 2593387; -- Arcane Infused Gardener, was 29.62
UPDATE `creature` SET `position_z` = 10.95 WHERE `guid` = 2593463; -- Moonstrider Fledgling, was 7.33
UPDATE `creature` SET `position_z` = 12.33 WHERE `guid` = 2593460; -- Moonstrider Fledgling, was 9.19
UPDATE `creature` SET `position_z` = 15.98 WHERE `guid` = 2593433; -- Moonstrider Fledgling, was 14.56
UPDATE `creature` SET `position_z` = 18.25 WHERE `guid` = 2593444; -- Nightpelt Cub, was 16.76


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
