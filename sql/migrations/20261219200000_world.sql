DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261219200000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261219200000');
-- Add your query below.


-- turtle-dump: on top
-- (A fix of Turtle's data that TortoiseWoW's world does not have: the dump
-- keeps Tortoise's rows, and a realm applies this migration after it.)
--
-- Rare items that drop from every kill, second form: TortoiseWoW's loot
-- rebuild (20260511053220_world.sql) also kept some world-drop groups as a
-- reference of their own (901185, 901303: the ten level 50 rares; 901175: the
-- Dire Maul class books and Foror's Compendium) whose items share 100%, and
-- rolls that reference at 100% where the base data rolled it at 0.01% to 2%.
-- A Diseased Wolf drops one of the ten blues with every kill. Each reference
-- gets the chance back that VMaNGOS's world has for the same group on the same
-- creature (30105 and 30322 there). Onyxia keeps her 100%: VMaNGOS has it too.
-- TortoiseWoW issue #484; found again in herzeleid1337's fork (1992010).
UPDATE `creature_loot_template` SET `ChanceOrQuestChance` = 0.01 WHERE `entry` = 1817 AND `item` = 901185 AND `mincountOrRef` = -901185 AND `ChanceOrQuestChance` = 100; -- Diseased Wolf
UPDATE `creature_loot_template` SET `ChanceOrQuestChance` = 0.01 WHERE `entry` = 9879 AND `item` = 901185 AND `mincountOrRef` = -901185 AND `ChanceOrQuestChance` = 100; -- Entropic Horror
UPDATE `creature_loot_template` SET `ChanceOrQuestChance` = 0.025 WHERE `entry` = 7135 AND `item` = 901185 AND `mincountOrRef` = -901185 AND `ChanceOrQuestChance` = 100; -- Infernal Bodyguard
UPDATE `creature_loot_template` SET `ChanceOrQuestChance` = 2 WHERE `entry` = 11490 AND `item` = 901175 AND `mincountOrRef` = -901175 AND `ChanceOrQuestChance` = 100; -- Zevrim Thornhoof
UPDATE `creature_loot_template` SET `ChanceOrQuestChance` = 2 WHERE `entry` = 13280 AND `item` = 901175 AND `mincountOrRef` = -901175 AND `ChanceOrQuestChance` = 100; -- Hydrospawn
UPDATE `creature_loot_template` SET `ChanceOrQuestChance` = 2 WHERE `entry` = 14354 AND `item` = 901175 AND `mincountOrRef` = -901175 AND `ChanceOrQuestChance` = 100; -- Pusillin
UPDATE `creature_loot_template` SET `ChanceOrQuestChance` = 0.05 WHERE `entry` = 11583 AND `item` = 901303 AND `mincountOrRef` = -901303 AND `ChanceOrQuestChance` = 100; -- Nefarian

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
