DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224160100');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224160100');
-- Add your query below.


-- turtle-dump: on top
-- Corrections of quests that the 1.18.1 patch notes name and the world did not have.

-- The Icy Menace asked for snowballs at four players of the original realm. The targets are the ones the
-- quest text names: Gazlowe, Baron Revilgaz, Old Murk-Eye and a Son of Arugal.
DELETE FROM `quest_cast_objective` WHERE `entry`=50321;
UPDATE `quest_template` SET `ReqCreatureOrGOId1`=3391, `ReqCreatureOrGOId2`=2496, `ReqCreatureOrGOId3`=391, `ReqCreatureOrGOId4`=2529,
    `ReqCreatureOrGOCount1`=1, `ReqCreatureOrGOCount2`=1, `ReqCreatureOrGOCount3`=1, `ReqCreatureOrGOCount4`=1,
    `ReqSpellCast1`=21343, `ReqSpellCast2`=21343, `ReqSpellCast3`=21343, `ReqSpellCast4`=21343 WHERE `entry`=50321;

-- Bonescythe Ring belongs under Naxxramas in the quest log.
UPDATE `quest_template` SET `ZoneOrSort`=3456 WHERE `entry`=41633 AND `ZoneOrSort`=1075;
-- The Undermarket: tailoring 230 is enough.
UPDATE `quest_template` SET `RequiredSkillValue`=230 WHERE `entry`=3385 AND `RequiredSkillValue`=250;
-- Cleaning Job: neutral standing with the Syndicate is enough.
UPDATE `quest_template` SET `RequiredMinRepValue`=0 WHERE `entry`=39993 AND `RequiredMinRepValue`=3000;
-- The Wrath of Malgan is a Horde quest and gives reputation with Thunder Bluff, not with Ironforge.
UPDATE `quest_template` SET `RewRepFaction1`=81 WHERE `entry`=41978 AND `RewRepFaction1`=47;
-- Rumors of the Deathtotem: the second and the third part follow the part before them.
UPDATE `quest_template` SET `PrevQuestId`=41979 WHERE `entry`=41980 AND `PrevQuestId`=0;
UPDATE `quest_template` SET `PrevQuestId`=41980 WHERE `entry`=41981 AND `PrevQuestId`=41979;
-- Hallowed Note is the tauren priests' class quest.
UPDATE `quest_template` SET `RequiredClasses`=16 WHERE `entry`=42054 AND `RequiredClasses`=0;
-- Glowing Draenethyst Cluster: 250 reputation.
UPDATE `quest_template` SET `RewRepValue1`=250 WHERE `entry`=41909 AND `RewRepValue1`=500;
-- Core of the Elements gives no experience.
UPDATE `quest_template` SET `RewXP`=0 WHERE `entry`=41987 AND `RewXP`=4300;
-- To Survive in the Jungle from level 35 on.
UPDATE `quest_template` SET `MinLevel`=35 WHERE `entry`=42041 AND `MinLevel`=45;
-- Quest chains of Northwind: a part never needs another level than the part before it (the notes only say
-- that inconsistent levels were fixed, so which of the two levels is right is an estimate).
UPDATE `quest_template` SET `MinLevel`=25 WHERE `entry`=41637 AND `MinLevel`=24;
UPDATE `quest_template` SET `MinLevel`=28 WHERE `entry` IN (41680, 41681) AND `MinLevel`=29;
UPDATE `quest_template` SET `MinLevel`=22 WHERE `entry`=41691 AND `MinLevel`=21;

-- Thorn Gorge is open from level 31 on.
UPDATE `battleground_template` SET `min_level`=31 WHERE `id`=5 AND `min_level`=51;

-- Apprentice fishing can be learned at any level.
UPDATE `npc_trainer` SET `reqlevel`=1 WHERE `entry`=61731 AND `spell`=7733;

-- Torble Sparksprocket was taken out of the game together with his quests, which are marked as deprecated.
DELETE FROM `creature` WHERE `guid`=2568963 AND `id`=60441;

-- A lost quest item can be replaced: the orphan's whistle at the orphan matrons during Children's Week and
-- the Amulet of Draconic Subversion at Myranda the Hag. (The three lines are ours, not the original's.)
INSERT INTO `conditions` (`condition_entry`,`type`,`value1`,`value2`,`value3`,`value4`,`flags`) VALUES
(1700012, 8, 1468, 0, 0, 0, 0),
(1700013, 9, 1468, 0, 0, 0, 0),
(1700014, -2, 1700012, 1700013, 0, 0, 0),
(1700015, 8, 171, 0, 0, 0, 1),
(1700016, 23, 18598, 1, 0, 0, 1),
(1700017, -1, 1700014, 1700015, 1700016, 0, 0),
(1700018, 8, 172, 0, 0, 0, 0),
(1700019, 9, 172, 0, 0, 0, 0),
(1700020, -2, 1700018, 1700019, 0, 0, 0),
(1700021, 8, 5502, 0, 0, 0, 1),
(1700022, 23, 18597, 1, 0, 0, 1),
(1700023, -1, 1700020, 1700021, 1700022, 0, 0),
(1700024, 8, 6570, 0, 0, 0, 0),
(1700025, 9, 6570, 0, 0, 0, 0),
(1700026, -2, 1700024, 1700025, 0, 0, 0),
(1700027, 8, 6601, 0, 0, 0, 1),
(1700028, 23, 16787, 1, 0, 0, 1),
(1700029, -1, 1700026, 1700027, 1700028, 0, 0);
INSERT INTO `broadcast_text` (`entry`,`male_text`,`female_text`) VALUES
(9100012, 'I lost the whistle for my orphan. Could I have another one?', ''),
(9100013, 'I lost the amulet you gave me, Myranda. Could you make me another one?', '');
INSERT INTO `gossip_scripts` (`id`,`command`,`datalong`,`datalong2`,`comments`) VALUES
(8114450, 17, 18598, 1, 'Orphan Matron Nightingale: another Human Orphan Whistle'),
(8114451, 17, 18597, 1, 'Orphan Matron Battlewail: another Orcish Orphan Whistle'),
(8111872, 17, 16787, 1, 'Myranda the Hag: another Amulet of Draconic Subversion');
INSERT INTO `gossip_menu_option` (`menu_id`,`id`,`option_icon`,`option_text`,`option_broadcast_text`,`option_id`,`npc_option_npcflag`,`action_menu_id`,`action_poi_id`,`action_script_id`,`box_coded`,`box_money`,`box_text`,`box_broadcast_text`,`condition_id`) VALUES
(5849, 3, 0, 'I lost the whistle for my orphan. Could I have another one?', 9100012, 1, 1, -1, 0, 8114450, 0, 0, NULL, 0, 1700017),
(9584, 3, 0, 'I lost the whistle for my orphan. Could I have another one?', 9100012, 1, 1, -1, 0, 8114451, 0, 0, NULL, 0, 1700023),
(3801, 1, 0, 'I lost the amulet you gave me, Myranda. Could you make me another one?', 9100013, 1, 1, -1, 0, 8111872, 0, 0, NULL, 0, 1700029);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
