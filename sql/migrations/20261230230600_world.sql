DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261230230600');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261230230600');
-- Add your query below.

-- turtle-dump: on top

-- The Silver Blade (42002 to 42005), the Elementium Lock (42029 to 42036), Tricolored Hide-ra (41955) and
-- One Good Turn Deserves Another (41960): places and people as in the original realm data.

-- Sand-buried Silver Blade, Ruins of Ahn Qiraj
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES (5041001, 2020329, 509, -9507.3, 2044.7, 105.23, 0, 0, 0, 0, 1, 25, 25, 100, 1);
-- Altar of Depths, on the sea floor of Azshara
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES (5041002, 2020330, 1, 3444.1, -7785.1, -486.71, 0, 0, 0, 0, 1, 25, 25, 100, 1);
-- Vine of Aln, Emerald Sanctum
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES (5041003, 2020331, 807, 3429.4, 3039.8, 32.7, 0, 0, 0, 0, 1, 25, 25, 100, 1);
-- Ancient Elven Chest, tower of Ravenholdt Manor
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES (5041004, 2020340, 0, 16.2, -1609.8, 212.68, 0, 0, 0, 0, 1, 25, 25, 100, 1);
-- High Speaker Jam wahli, Zul Gurub
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES (2599001, 63100, 309, -11789.1, -1626.7, 21.15, 1.57, 259200, 259200, 0, 0);
-- Scarphanon, off the coast of Dustwallow Marsh
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES (2599002, 63080, 1, -2823.6, -4800.1, -39.4, 3.1, 3600, 3600, 15, 1);
-- Ebenezer Dragheap, Undercity
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES (2599003, 63185, 0, 1309.1, 309.7, -65.0, 1.57, 600, 600, 0, 0);
-- Crimson Friar Freidhelm, Tyr s Hand
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES (2599004, 63186, 0, 1745.0, -5413.1, 82.4, 1.57, 3600, 3600, 0, 0);
-- Crimson Guard Olbreg, Tyr s Hand
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES (2599005, 63187, 0, 1747.8, -5417.8, 82.4, 1.57, 3600, 3600, 0, 0);

-- Skills of an Unknown World, Tricolored Hide-ra: given by Master Craftsman T kalpa to elemental leatherworkers
INSERT INTO `creature_questrelation` (`id`, `quest`) VALUES (62864, 41954), (62864, 41955);
INSERT INTO `creature_involvedrelation` (`id`, `quest`) VALUES (62864, 41954), (62864, 41955);
INSERT INTO `conditions` (`condition_entry`, `type`, `value1`) VALUES (1700910, 17, 10658);
UPDATE `quest_template` SET `RequiredSkill` = 165, `RequiredSkillValue` = 260, `RequiredCondition` = 1700910 WHERE `entry` IN (41954, 41955);
UPDATE `creature_template` SET `skinning_loot_id` = 100050 WHERE `entry` = 63080;

-- The Key to Karazhan IV and V, Alliance: Ansirem Runeweaver sends to Magus Halister, Halister to Vandol
INSERT INTO `creature_questrelation` (`id`, `quest`) VALUES (2543, 40820), (60731, 40821);
INSERT INTO `creature_involvedrelation` (`id`, `quest`) VALUES (60731, 40820), (61137, 40821);
UPDATE `quest_template` SET `RequiredRaces` = 589 WHERE `entry` IN (40820, 40821);
-- either side s fifth step leads on to the sixth
UPDATE `quest_template` SET `NextQuestId` = 40825, `ExclusiveGroup` = 40824 WHERE `entry` = 40821;

-- Secrets of Ten Thousand Years: Jorach hands over the lock and the key
INSERT INTO `quest_start_scripts` (`id`, `delay`, `command`, `datalong`, `datalong2`, `comments`) VALUES (42036, 0, 17, 42317, 1, 'Secrets of Ten Thousand Years: Player - Create Item Elven Elementium Lock'), (42036, 0, 17, 42318, 1, 'Secrets of Ten Thousand Years: Player - Create Item Runed Elementium Key');

-- Peroth arn drops either the key or the tentacles
UPDATE `creature_loot_template` SET `ChanceOrQuestChance` = 50, `groupid` = 3 WHERE `entry` = 60686 AND `item` IN (42295, 42307);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
