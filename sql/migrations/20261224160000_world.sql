DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224160000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224160000');
-- Add your query below.


-- turtle-dump: on top
-- Corrections of loot, goods and items that the 1.18.1 patch notes name and the world did not have.

-- Talen is a quest giver, not a sack of crafting materials.
DELETE FROM `creature_loot_template` WHERE `entry`=3846 AND `item` IN (2453, 2770, 2835, 5503);
UPDATE `creature_template` SET `loot_id`=0 WHERE `entry`=3846;

-- Black Lotus in high level herbs: 6% everywhere (three of the seven herb lists still had 4%).
UPDATE `gameobject_loot_template` SET `ChanceOrQuestChance`=6 WHERE `item`=13468 AND `entry` IN (176641, 180166, 180168) AND `ChanceOrQuestChance`=4;

-- Fishing in the Undercity, on Gillijim's and Lapidis Isle and in Tel'Abim: the common fish had a tiny
-- fixed chance instead of the rest of the group, so half of the catches were empty.
UPDATE `fishing_loot_template` SET `ChanceOrQuestChance`=0 WHERE `entry`=1497 AND `item`=6289;
UPDATE `fishing_loot_template` SET `ChanceOrQuestChance`=0 WHERE `entry` IN (408, 409, 5121) AND `item`=13889;

-- Two different cloaks had the same name.
UPDATE `item_template` SET `name`='Ash-Covered Cape' WHERE `entry`=64;

-- Broodcommander Axelus: the druid idol was missing in the second list; librams only drop for the
-- Alliance and totems only for the Horde. Every piece has the same chance.
INSERT INTO `creature_loot_template` (`entry`,`item`,`ChanceOrQuestChance`,`groupid`,`mincountOrRef`,`maxcount`,`condition_id`,`patch_min`,`patch_max`) VALUES
(49018, 33098, 0, 2, 1, 1, 0, 0, 10);
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=0 WHERE `entry`=49018 AND `groupid` IN (1, 2);
UPDATE `creature_loot_template` SET `condition_id`=3 WHERE `entry`=49018 AND `item`=33087;
UPDATE `creature_loot_template` SET `condition_id`=2 WHERE `entry`=49018 AND `item`=33089;

-- The Relic of Elunaris has its own object, the Nendis Memento only gives the memento.
DELETE FROM `gameobject_loot_template` WHERE `entry`=2020346 AND `item`=42395;

-- Cannon Master Willey drops Schematic: Enchanted Thorium Shells (estimate: the chance of his other blue recipe).
INSERT INTO `creature_loot_template` (`entry`,`item`,`ChanceOrQuestChance`,`groupid`,`mincountOrRef`,`maxcount`,`condition_id`,`patch_min`,`patch_max`) VALUES
(10997, 53018, 6, 0, 1, 1, 0, 0, 10);

-- Darlen Darkgrin always drops one of his three items.
UPDATE `creature_loot_template` SET `groupid`=1, `ChanceOrQuestChance`=0 WHERE `entry`=60828 AND `item` IN (60552, 60553, 60554);

-- Lophanel, Dusk of Calamity is not shown while sheathed.
UPDATE `item_template` SET `sheath`=0 WHERE `entry`=33331;

-- Frostmane Cretins used the Defias Messenger's loot, quest message included; their own list exists.
UPDATE `creature_template` SET `loot_id`=2000099 WHERE `entry`=67 AND `loot_id`=2000201;

-- Meilosh sells the Furbolg Medicine Pouch and the Furbolg Medicine Totem, too.
INSERT INTO `npc_vendor` (`entry`,`item`) VALUES (11557, 16768), (11557, 16769);

-- Reputation with the Timbermaw for the Blackroot furbolgs of the Moonwhisper Coast, as for the Deadwood.
INSERT INTO `creature_onkill_reputation` (`creature_id`,`patch`,`RewOnKillRepFaction1`,`RewOnKillRepFaction2`,`MaxStanding1`,`IsTeamAward1`,`RewOnKillRepValue1`,`MaxStanding2`,`IsTeamAward2`,`RewOnKillRepValue2`,`TeamDependent`) VALUES
(62786, 0, 576, 0, 5, 0, 5, 0, 0, 0, 0),
(62787, 0, 576, 0, 5, 0, 5, 0, 0, 0, 0),
(62788, 0, 576, 0, 5, 0, 5, 0, 0, 0, 0),
(62789, 0, 576, 0, 5, 0, 5, 0, 0, 0, 0),
(62790, 0, 576, 0, 5, 0, 5, 0, 0, 0, 0),
(62791, 0, 576, 0, 5, 0, 5, 0, 0, 0, 0),
(62792, 0, 576, 0, 5, 0, 5, 0, 0, 0, 0),
(62793, 0, 576, 0, 5, 0, 5, 0, 0, 0, 0),
(63092, 0, 576, 0, 5, 0, 5, 0, 0, 0, 0),
(62794, 0, 576, 0, 7, 0, 25, 0, 0, 0, 0);

-- Concoction of the Dreamwater does not stack with Juju Might and Winterfall Firewater.
INSERT INTO `spell_group` (`group_id`,`group_spell_id`,`spell_id`,`build_min`,`build_max`) VALUES (1072, 2, 36934, 0, 5875);

-- Two procs without the cooldown their description promises: Elune's Wrath (The Scythe of Elune) every
-- 15 seconds, Gunfire Blast (Bloodcaller's Decapitator) every 3 seconds.
INSERT INTO `spell_proc_event` (`entry`,`Cooldown`,`build_min`,`build_max`) VALUES
(57663, 15000, 0, 5875),
(52843, 3000, 0, 5875);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
