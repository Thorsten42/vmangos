DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224135000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224135000');
-- Add your query below.


-- turtle-dump: on top
-- Six creatures of TortoiseWoW without a loot list dropped nothing but, at best, money.
-- pfQuest-turtle (0bc7bf4, August 2025), made from the original's own database,
-- lists what each of them dropped: the list of a neighbour of the same level,
-- less a few items.

-- Dragonmaw Hunter, Dragonmaw Pathfinder: like the Dragonmaw Enchanter, without her nine rare drops
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max`) SELECT 62042, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max` FROM `creature_loot_template` WHERE `entry`=62453 AND `item` NOT IN (901362);
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max`) SELECT 62050, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max` FROM `creature_loot_template` WHERE `entry`=62453 AND `item` NOT IN (901362);
-- Mosshide Bruiser
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max`) SELECT 62055, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max` FROM `creature_loot_template` WHERE `entry`=62453 AND `item` NOT IN (2794, 41576, 41577, 901362);
-- Ka'fai
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max`) SELECT 62063, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max` FROM `creature_loot_template` WHERE `entry`=62453 AND `item` NOT IN (41576, 41577);
-- Slickwick Worker: like Grexez Shrillfluke, without his quest item
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max`) SELECT 62619, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max` FROM `creature_loot_template` WHERE `entry`=62618 AND `item` NOT IN (41861);
UPDATE `creature_template` SET `loot_id`=`entry` WHERE `entry` IN (62042, 62050, 62055, 62063, 62619);
-- Ka'fai and the Slickwick Worker carried no money either: an estimate after TortoiseWoW's other humanoids of their level
UPDATE `creature_template` SET `gold_min`=70, `gold_max`=96 WHERE `entry` IN (62063, 62619) AND `gold_max`=0;
-- Magmalash Scorpid: the same list as the Firetail Scorpid
UPDATE `creature_template` SET `loot_id`=9698 WHERE `entry`=62750;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
