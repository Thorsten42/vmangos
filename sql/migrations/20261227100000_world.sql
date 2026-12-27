DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261227100000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261227100000');
-- Add your query below.


-- turtle-dump: on top
-- Timbermaw Hold (map 819): its enemies came back every day although the raid lasts a week.
UPDATE `creature` SET `spawntimesecsmin` = 604800, `spawntimesecsmax` = 604800 WHERE `map` = 819;

-- Ursol's hide, which starts "Hide of a Wild God" (42022), dropped from nobody. 2% as in the loot lists players kept.
DELETE FROM `creature_loot_template` WHERE `entry` = 62947 AND `item` = 42306;
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max`) VALUES
(62947, 42306, 2, 6, 1, 1, 0, 0, 10);

-- Peroth'arn leaves both of these and not one of them.
UPDATE `creature_loot_template` SET `ChanceOrQuestChance` = 100 WHERE `entry` = 60686 AND `item` = 42295;
UPDATE `creature_loot_template` SET `ChanceOrQuestChance` = 100, `groupid` = 4 WHERE `entry` = 60686 AND `item` = 42307;

-- Five kinds of ordinary enemies had abilities picked by name. The log of the original fights shows
-- none for them, although they lived long enough: Withermaw Shaman, Withermaw Den Watcher,
-- Foulheart Deceiver, Foulheart Satyr and Son of Ursol only strike.
UPDATE `creature_template` SET `spell_list_id` = 0 WHERE `entry` IN (62871, 62876, 62881, 62882, 62885);
DELETE FROM `creature_spells` WHERE `entry` IN (62871, 62876, 62881, 62882, 62885);


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
