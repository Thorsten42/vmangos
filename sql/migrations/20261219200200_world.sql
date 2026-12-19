DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261219200200');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261219200200');
-- Add your query below.


-- turtle-dump: on top
-- (A fix of Turtle's data that TortoiseWoW's world does not have: the dump
-- keeps Tortoise's rows, and a realm applies this migration after it.)
--
-- Three spawns the 1.18.1 world lost. TortoiseWoW's world has their
-- templates and quests, but no spawn:
-- - Zalsu the Wanderer (62726) starts and ends The Farraki Ancient (41811).
--   He wanders by a pool in Tanaris.
-- - The Withered Cross (2020241) ends After All This Time (41859), at the
--   graves west of the Fargodeep Mine in Elwynn Forest.
-- - Moonfeather (61789), a rare of the Thalassian Highlands, has two spawn
--   points in The Farstride; a pool keeps one of them alive at a time.
-- The positions and respawn times are those of the original server as
-- pfQuest-turtle's database has them (Zalsu 38.9, 34.4 in Tanaris; the cross
-- 39.0, 91.2 in Elwynn Forest; Moonfeather 26.5, 58.4 and 35.3, 48.2 in the
-- Thalassian Highlands), converted with the client's WorldMapArea.dbc. The
-- heights are the server's terrain; the facings are herzeleid1337's.
-- TortoiseWoW issues #664 (Thaldran), #673 (Thaldran) and #572 (Cellial);
-- herzeleid1337's fork has the same three (fd7eec0, a42a778).
INSERT IGNORE INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2598101, 62726, 1, -7457.4, -2902.8, 8.7906, 3.45544, 300, 300, 5, 1), -- Zalsu the Wanderer
(2598102, 61789, 0, 3748.4, -1821.7, 8.444, 0.018766, 7300, 7300, 10, 1), -- Moonfeather
(2598103, 61789, 0, 3958.6, -2092.9, 7.1318, 0.018766, 10000, 10000, 10, 1); -- Moonfeather

INSERT IGNORE INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(61789, 1, 'Moonfeather');
INSERT IGNORE INTO `pool_creature` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(2598102, 61789, 0, 'Moonfeather'),
(2598103, 61789, 0, 'Moonfeather');

INSERT IGNORE INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5039001, 2020241, 0, -10050.5, 181.8, 28.0587, 2.24407, 0, 0, 0.900985, 0.43385, 300, 300, 100, 1); -- Withered Cross

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
