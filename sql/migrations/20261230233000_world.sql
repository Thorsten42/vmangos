DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261230233000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261230233000');
-- Add your query below.

-- turtle-dump: on top

-- Ezzel Darkbrewer in the Alchemical Laboratory of Blackwing Lair. Health, resistances and the
-- place of the boss come from the original realm, the immunities and the number of alchemists
-- from its code. The places of the pillars and of the alchemists are not known: estimated.

UPDATE `creature_template` SET `script_name`='boss_ezzel_darkbrewer', `health_multiplier`=518.692, `mechanic_immune_mask`=650854235 WHERE `entry`=65148;

DELETE FROM `creature_equip_template` WHERE `entry`=51233;
INSERT INTO `creature_equip_template` (`entry`, `probability`, `item1`, `item2`, `item3`, `patch_min`, `patch_max`) VALUES (51233, 1, 0, 3757, 0, 0, 10);

UPDATE `creature_template` SET `equipment_id`=51233, `mechanic_immune_mask`=646660051 WHERE `entry`=51233;

DELETE FROM `creature` WHERE `guid` BETWEEN 2599010 AND 2599028;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2599010, 65148, 469, -7537.0, -776.0, 438.77, 0.8, 604800, 604800, 0, 0),
(2599011, 51233, 469, -7508.0, -820.0, 438.75, 2.15, 604800, 604800, 0, 0),
(2599012, 51233, 469, -7509.3, -822.7, 438.75, 2.15, 604800, 604800, 0, 0),
(2599013, 51233, 469, -7505.0, -819.8, 438.75, 2.15, 604800, 604800, 0, 0),
(2599014, 51233, 469, -7505.0, -770.0, 438.75, 3.33, 604800, 604800, 0, 0),
(2599015, 51233, 469, -7503.0, -772.3, 438.75, 3.33, 604800, 604800, 0, 0),
(2599016, 51233, 469, -7504.0, -767.2, 438.75, 3.33, 604800, 604800, 0, 0),
(2599017, 51233, 469, -7575.0, -765.0, 438.75, 6.00, 604800, 604800, 0, 0),
(2599018, 51233, 469, -7575.7, -762.1, 438.75, 6.00, 604800, 604800, 0, 0),
(2599019, 51233, 469, -7577.1, -767.1, 438.75, 6.00, 604800, 604800, 0, 0),
(2599020, 51233, 469, -7538.0, -740.0, 438.75, 4.74, 604800, 604800, 0, 0),
(2599021, 51233, 469, -7535.5, -738.4, 438.75, 4.74, 604800, 604800, 0, 0),
(2599022, 51233, 469, -7540.7, -738.6, 438.75, 4.74, 604800, 604800, 0, 0),
(2599023, 51233, 469, -7545.0, -815.0, 438.75, 1.37, 604800, 604800, 0, 0),
(2599024, 51233, 469, -7547.8, -816.0, 438.75, 1.37, 604800, 604800, 0, 0),
(2599025, 51233, 469, -7542.7, -817.0, 438.75, 1.37, 604800, 604800, 0, 0),
(2599026, 51233, 469, -7481.0, -861.0, 440.84, 2.15, 604800, 604800, 0, 0),
(2599027, 51233, 469, -7482.3, -863.7, 440.84, 2.15, 604800, 604800, 0, 0),
(2599028, 51233, 469, -7478.0, -860.8, 440.84, 2.15, 604800, 604800, 0, 0);

DELETE FROM `creature_groups` WHERE `member_guid` BETWEEN 2599011 AND 2599028;
INSERT INTO `creature_groups` (`leader_guid`, `member_guid`, `dist`, `angle`, `flags`) VALUES
(2599011, 2599011, 0, 0.00, 6),
(2599011, 2599012, 3, 2.10, 6),
(2599011, 2599013, 3, 4.20, 6),
(2599014, 2599014, 0, 0.00, 6),
(2599014, 2599015, 3, 2.10, 6),
(2599014, 2599016, 3, 4.20, 6),
(2599017, 2599017, 0, 0.00, 6),
(2599017, 2599018, 3, 2.10, 6),
(2599017, 2599019, 3, 4.20, 6),
(2599020, 2599020, 0, 0.00, 6),
(2599020, 2599021, 3, 2.10, 6),
(2599020, 2599022, 3, 4.20, 6),
(2599023, 2599023, 0, 0.00, 6),
(2599023, 2599024, 3, 2.10, 6),
(2599023, 2599025, 3, 4.20, 6),
(2599026, 2599026, 0, 0.00, 6),
(2599026, 2599027, 3, 2.10, 6),
(2599026, 2599028, 3, 4.20, 6);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 5041005 AND 5041010;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(5041005, 379551, 469, -7515.0, -776.0, 438.70, 0, 604800, 604800, 100, 1),
(5041006, 379551, 469, -7526.0, -756.9, 438.70, 0, 604800, 604800, 100, 1),
(5041007, 379551, 469, -7548.0, -756.9, 438.70, 0, 604800, 604800, 100, 1),
(5041008, 379551, 469, -7559.0, -776.0, 438.70, 0, 604800, 604800, 100, 1),
(5041009, 379551, 469, -7548.0, -795.1, 438.70, 0, 604800, 604800, 100, 1),
(5041010, 379551, 469, -7526.0, -795.1, 438.70, 0, 604800, 604800, 100, 1);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
