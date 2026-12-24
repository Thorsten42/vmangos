DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224161100');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224161100');
-- Add your query below.


-- turtle-dump: on top
-- Bosses and other fights of the original game that ran in C++ in 2019 and that
-- VMaNGOS has since rebuilt in the database: Darkmaster Gandling, Pyroguard
-- Emberseer, Princess Theradras, Bloodmage Thalnos, the Tomb of Seven, Omen and
-- his minions, Hurley Blackbreath, the Obsidian Destroyers, King Magni, Cairne
-- Bloodhoof and others. TortoiseWoW never changed them, so they become
-- VMaNGOS's: events, scripts, spell lists, conditions, talk menus, waypoints,
-- spawns and the template columns that go with them.
-- One value is ours: the guardians' event for full mana starts at 99 percent, as
-- the core reports an equal range as an error.

INSERT INTO `conditions` (`condition_entry`,`type`,`value1`,`value2`,`value3`,`value4`,`flags`) VALUES
(285,9,925,0,0,0,0),
(286,23,18643,1,0,0,1),
(287,-1,285,286,0,0,0),
(312,8,7785,0,0,0,1),
(313,-1,311,312,0,0,0),
(336,7,185,175,0,0,0),
(337,17,13028,1,0,0,0),
(338,7,171,180,0,0,0),
(339,17,3451,1,0,0,0),
(491,8,4083,0,0,0,0),
(492,17,14891,1,0,0,0),
(493,-1,490,492,0,0,0),
(494,-1,491,493,0,0,0),
(495,-3,491,0,0,0,0),
(496,-1,493,495,0,0,0),
(1271,-1,336,337,0,0,0),
(1272,-1,338,339,0,0,0),
(1274,29,185,175,0,0,0),
(1275,29,171,180,0,0,0),
(1947,34,3,0,0,0,0),
(5608,47,5618,121,0,0,0),
(5609,47,5619,121,0,0,0),
(5610,47,5620,121,0,0,0),
(5611,47,5621,121,0,0,0),
(5612,47,5622,121,0,0,0),
(5613,47,5623,121,0,0,0),
(5670,20,14435,200,1,1,1),
(5671,20,14435,200,0,1,1),
(5672,22,7787,0,0,0,0),
(5673,23,19018,1,0,0,1),
(5674,-1,5670,5671,5672,5673,0),
(5675,-1,26,5674,0,0,0),
(5676,-3,311,0,0,0,0),
(5677,-1,312,5676,0,0,0),
(14693,12,17,0,0,0,0),
(17950,41,3,1,0,0,2);
UPDATE `broadcast_text` SET `chat_type` = 1 WHERE `entry` = 4934;
UPDATE `broadcast_text` SET `chat_type` = 1 WHERE `entry` = 6201;
UPDATE `broadcast_text` SET `chat_type` = 1 WHERE `entry` = 6202;
UPDATE `broadcast_text` SET `chat_type` = 1 WHERE `entry` = 6203;
UPDATE `broadcast_text` SET `chat_type` = 1 WHERE `entry` = 7145;
UPDATE `broadcast_text` SET `chat_type` = 1 WHERE `entry` = 12429;

DELETE FROM `gossip_menu` WHERE `entry` IN (20025);
INSERT INTO `gossip_menu` (`entry`,`text_id`,`script_id`,`condition_id`) VALUES
(1442,2115,0,0),
(1442,2174,0,1275),
(1443,2113,0,0),
(1501,2114,0,0),
(1501,2173,0,1274),
(1945,2598,0,0),
(1945,2605,0,494),
(1947,2601,0,0),
(5675,6812,0,0),
(5675,6954,0,313),
(5687,6844,0,0),
(5688,6843,0,0),
(5689,6842,0,0),
(5701,6868,0,0),
(5702,6867,0,0),
(5703,6870,0,0),
(5704,6869,0,0),
(5781,6955,0,0),
(5783,6958,0,0),
(5784,6956,0,0),
(5852,7014,0,0),
(20023,2604,0,0),
(20025,2013,0,0),
(20025,2606,0,0),
(50001,6984,0,0);

INSERT INTO `gossip_menu_option` (`menu_id`,`id`,`option_icon`,`option_text`,`option_broadcast_text`,`option_id`,`npc_option_npcflag`,`action_menu_id`,`action_poi_id`,`action_script_id`,`box_coded`,`box_money`,`box_text`,`box_broadcast_text`,`condition_id`) VALUES
(1443,0,0,'You can cook?  So can I!  Is there a recipe you can teach me?',4535,1,1,1501,0,144300,0,0,'',0,1271),
(1443,1,0,'You can cook?  So can I!  Is there a recipe you can teach me?',4535,1,1,1501,0,0,0,0,'',0,1274),
(1443,2,0,'You''re an alchemist?  So am I.  Perhaps you can teach me what you know...',4537,1,1,1442,0,144301,0,0,'',0,1272),
(1443,3,0,'You''re an alchemist?  So am I.  Perhaps you can teach me what you know...',4537,1,1,1442,0,0,0,0,'',0,1275),
(1945,0,0,'Gloom''rel, tell me your secrets!',4897,1,1,20023,0,194502,0,0,NULL,0,496),
(1945,1,0,'I have payed your price, Gloom''rel.  Now, teach me your secrets!',4900,1,1,20025,0,194501,0,0,NULL,0,494),
(1947,0,0,'Your bondage is at an end, Doom''rel.  I challenge you!',4892,1,1,-1,0,1947,0,0,NULL,0,1947),
(5675,0,0,'What do you know of it?',9296,1,1,5689,0,0,0,0,'',0,5677),
(5675,1,0,'Summon forth your cowardly master, fool! Let him face me!',9574,1,1,50001,0,5675,0,0,NULL,0,5675),
(5675,2,0,'What must be done?',9547,1,1,5781,0,0,0,0,NULL,0,313),
(5687,0,0,'A battle?',9330,1,1,5702,0,0,0,0,'',0,0),
(5688,0,0,'Continue, please.',9300,1,1,5687,0,0,0,0,'',0,0),
(5689,0,0,'I am listening, Demitrian.',9298,1,1,5688,0,0,0,0,'',0,0),
(5701,0,0,'Caught unaware? How?',9334,1,1,5704,0,0,0,0,'',0,0),
(5702,0,0,'<Nod>.',9332,1,1,5701,0,0,0,0,'',0,0),
(5704,0,0,'So what did Ragnaros do next?',9336,1,1,5703,0,0,0,0,'',0,0),
(5781,0,0,'The Firelord and all who dare stand in my way shall reel from my wrath.',9549,1,1,5784,0,0,0,0,NULL,0,0),
(5783,0,0,'Give me the vessel, Highlord.',9554,1,1,-1,0,5783,0,0,NULL,0,0),
(5784,0,0,'I shall scour the earth for this Earthshaper. What of the essence?',9552,1,1,5783,0,0,0,0,NULL,0,0),
(5851,0,0,'Chief Bloodhoof, this may sound like an odd request... but I have a young ward who is quite shy.  You are a hero to him, and he asked me to get your hoofprint.',9670,1,1,5852,0,5851,0,0,'',0,287);

DELETE FROM `creature_spells` WHERE `entry` IN (34570, 79990, 152620, 153380, 155270);
INSERT INTO `creature_spells` (`entry`,`name`,`spellId_1`,`probability_1`,`castTarget_1`,`targetParam1_1`,`targetParam2_1`,`castFlags_1`,`delayInitialMin_1`,`delayInitialMax_1`,`delayRepeatMin_1`,`delayRepeatMax_1`,`scriptId_1`,`spellId_2`,`probability_2`,`castTarget_2`,`targetParam1_2`,`targetParam2_2`,`castFlags_2`,`delayInitialMin_2`,`delayInitialMax_2`,`delayRepeatMin_2`,`delayRepeatMax_2`,`scriptId_2`,`spellId_3`,`probability_3`,`castTarget_3`,`targetParam1_3`,`targetParam2_3`,`castFlags_3`,`delayInitialMin_3`,`delayInitialMax_3`,`delayRepeatMin_3`,`delayRepeatMax_3`,`scriptId_3`,`spellId_4`,`probability_4`,`castTarget_4`,`targetParam1_4`,`targetParam2_4`,`castFlags_4`,`delayInitialMin_4`,`delayInitialMax_4`,`delayRepeatMin_4`,`delayRepeatMax_4`,`scriptId_4`,`spellId_5`,`probability_5`,`castTarget_5`,`targetParam1_5`,`targetParam2_5`,`castFlags_5`,`delayInitialMin_5`,`delayInitialMax_5`,`delayRepeatMin_5`,`delayRepeatMax_5`,`scriptId_5`,`spellId_6`,`probability_6`,`castTarget_6`,`targetParam1_6`,`targetParam2_6`,`castFlags_6`,`delayInitialMin_6`,`delayInitialMax_6`,`delayRepeatMin_6`,`delayRepeatMax_6`,`scriptId_6`,`spellId_7`,`probability_7`,`castTarget_7`,`targetParam1_7`,`targetParam2_7`,`castFlags_7`,`delayInitialMin_7`,`delayInitialMax_7`,`delayRepeatMin_7`,`delayRepeatMax_7`,`scriptId_7`,`spellId_8`,`probability_8`,`castTarget_8`,`targetParam1_8`,`targetParam2_8`,`castFlags_8`,`delayInitialMin_8`,`delayInitialMax_8`,`delayRepeatMin_8`,`delayRepeatMax_8`,`scriptId_8`) VALUES
(18530,'Scholomance - Darkmaster Gandling',15790,100,1,0,0,0,4,5,6,20,0,12040,100,0,0,0,0,12,20,14,28,0,18702,100,1,0,0,0,15,27,15,27,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(27840,'Ironforge - King Magni Bronzebeard',19135,100,0,0,0,0,5,7,25,30,0,20686,100,1,0,0,0,8,10,20,30,0,20685,100,4,0,0,0,12,15,15,20,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(30570,'Thunder Bluff - Cairne Bloodhoof',16727,100,1,0,0,64,0,30,120,120,0,22911,100,4,0,0,128,20,20,15,25,0,22916,100,1,0,0,0,5,5,20,20,0,16856,100,1,0,0,0,15,15,15,15,0,15284,100,1,0,0,0,10,10,10,10,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(34570,'Barrens - Razormane Stalker',1758,100,1,0,0,0,0,0,30,40,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(45430,'Scarlet Monastery - Bloodmage Thalnos',8053,100,1,0,0,0,0,16,16,60,0,8814,100,4,0,0,0,0,8,8,16,0,9613,100,1,0,0,12,0,3,3,5,0,12470,100,4,0,0,64,0,9,9,12,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(73490,'Razorfen Downs - Tomb Fiend',745,100,1,0,0,0,5,8,7,16,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(79370,'Ironforge - High Tinker Mekkatorque',9143,100,5,0,0,0,3,5,15,18,0,22739,100,0,0,0,0,9,11,16,19,0,22742,100,1,0,0,0,6,8,20,25,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(79990,'Darnassus - Tyrande Whisperwind',26540,100,0,0,0,0,6,8,16,21,0,20690,100,4,0,0,0,9,12,17,22,0,20688,100,4,0,0,0,11,14,9,12,0,20691,100,1,0,0,0,5,7,6,8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(95370,'Blackrock Depths - Hurley Blackbreath',9573,100,1,0,0,0,5,20,10,20,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(97360,'Blackrock Spire - Quartermaster Zigris',15609,100,1,0,0,96,0,8,15,20,0,16497,100,4,0,0,0,15,20,25,30,0,16496,100,1,0,0,8,0,0,2,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(98160,'Blackrock Spire - Pyroguard Emberseer',16079,100,0,0,0,0,15,16,11,11,0,16536,100,1,0,0,0,3,11,4,10,0,0,100,1,0,0,0,0,0,0,0,0,0,100,1,0,0,0,0,0,0,0,0,0,100,1,0,0,0,0,0,0,0,0,0,100,1,0,0,0,0,0,0,0,0,0,100,1,0,0,0,0,0,0,0,0,0,100,1,0,0,0,0,0,0,0,0),
(98180,'Blackrock Spire - Blackhand Summoner',15532,100,1,0,0,64,10,20,120,120,0,12466,100,1,0,0,136,0,0,3,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(103160,'Blackrock Spire - Blackhand Incarcerator',15580,100,1,0,0,0,6,12,7,18,0,16045,100,4,1,0,2,6,25,16,30,0,0,100,1,0,0,0,0,0,0,0,0,0,100,1,0,0,0,0,0,0,0,0,0,100,1,0,0,0,0,0,0,0,0,0,100,1,0,0,0,0,0,0,0,0,0,100,1,0,0,0,0,0,0,0,0,0,100,1,0,0,0,0,0,0,0,0),
(122010,'Maraudon - Princess Theradras',21832,100,4,2,0,0,8,12,10,30,0,3391,100,0,0,0,0,8,12,8,30,0,21869,100,1,0,0,0,5,10,35,45,0,21909,100,4,320,0,0,5,20,10,30,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(144350,'Silithus - Prince Thunderaan',23009,100,1,0,0,0,12,12,12,20,0,23011,100,1,0,0,0,17,17,8,11,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(146860,'Razorfen Downs - Lady Falther''ess',16838,100,1,0,0,0,0,20,20,20,0,17105,100,1,0,0,0,0,30,12,30,0,22743,100,4,0,0,0,0,25,5,25,0,7645,100,4,0,0,0,10,30,30,60,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(146930,'Scarlet Monastery - Scorn',22643,100,1,0,0,64,0,3,3,10,0,17165,100,4,0,0,0,0,5,14,40,0,15531,100,1,0,0,0,0,5,12,20,0,28873,100,1,0,0,0,0,5,17,30,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(146950,'Scholomance - Lord Blackwood',16496,100,4,0,0,0,3,25,3,25,0,7964,100,1,0,0,0,2,20,20,20,0,20733,100,1,0,0,0,2,20,20,20,0,21390,100,4,0,0,0,2,10,10,10,0,11972,100,1,0,0,66,2,10,5,10,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(152620,'Ahn''Qiraj Temple - Obsidian Eradicator',26457,100,0,0,0,0,3,4,3,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(153380,'Ahn''Qiraj Temple - Obsidian Destroyer',25676,100,0,0,0,0,6,7,6,7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(154670,'Moonglade - Omen',20677,100,1,0,0,0,8,12,8,12,0,26540,100,4,0,0,0,8,12,8,12,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(155270,'Ruins of Ahn''Qiraj - Mana Fiend',15122,100,1,0,0,256,11,11,11,11,0,25679,100,0,0,0,0,6,6,6,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);

DELETE FROM `creature_ai_scripts` WHERE `id` IN (1526200, 1526201, 1526203, 1526205, 1526206, 1533801, 1533802);
INSERT INTO `creature_ai_scripts` (`id`,`delay`,`priority`,`command`,`datalong`,`datalong2`,`datalong3`,`datalong4`,`target_param1`,`target_param2`,`target_type`,`data_flags`,`dataint`,`dataint2`,`dataint3`,`dataint4`,`x`,`y`,`z`,`o`,`condition_id`,`comments`) VALUES
(185301,0,0,15,26200,2,0,0,0,0,0,4,0,0,0,0,0,0,0,0,110,'Darkmaster Gandling - Cast Spell Christmas Darkmaster Gandling'),
(185301,0,0,0,0,0,0,0,0,0,0,0,7145,0,0,0,0,0,0,0,0,'Darkmaster Gandling - Say Text'),
(185302,0,0,37,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Darkmaster Gandling - Set Data Gandling to Fail'),
(185303,0,0,37,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Darkmaster Gandling - Set Data Gandling to Done'),
(185304,0,0,15,17950,2,0,0,259,0,5,8,0,0,0,0,0,0,0,0,0,'Darkmaster Gandling - Cast Shadow Portal'),
(278401,0,0,16,5896,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'King Magni Bronzebeard - Play Sound 5896 on Aggro'),
(305700,0,0,16,5884,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Cairne Bloodhoof - Play Sound 5884 on Aggro'),
(345701,0,0,47,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Razormane Stalker - Flee'),
(454301,0,0,10,14693,0,0,0,0,0,0,0,0,0,-1,7,1798.01,1223.17,18.274,4.71161,14693,'Bloodmage Thalnos - Summon Scorn'),
(454302,0,0,0,0,0,0,0,0,0,0,0,6202,0,0,0,0,0,0,0,0,'Bloodmage Thalnos - Yell Text'),
(454302,0,0,16,5846,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Bloodmage Thalnos - Play Sound'),
(454303,0,0,0,0,0,0,0,0,0,0,0,6203,0,0,0,0,0,0,0,0,'Bloodmage Thalnos - Yell Text'),
(454303,0,0,16,5845,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Bloodmage Thalnos - Play Sound'),
(454304,0,0,0,0,0,0,0,0,0,0,0,6201,0,0,0,0,0,0,0,0,'Bloodmage Thalnos - Yell Text'),
(454304,0,0,16,5844,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Bloodmage Thalnos - Play Sound'),
(723301,0,0,4,46,256,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Add Immune to Player flag'),
(723301,0,0,39,723301,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Set Phase to 1'),
(723302,0,0,22,35,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Set Faction to Friendly'),
(723302,0,0,44,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Set Phase to 2'),
(723303,0,0,4,147,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Add Quest Giver Flag'),
(723303,0,0,44,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Set Phase to 3'),
(723303,0,0,1,66,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Emote Salute'),
(723304,0,0,39,723304,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Set Phase to 2'),
(723305,0,0,4,147,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Add Quest Giver Flag'),
(723305,0,0,4,46,256,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Add Immune to Player Flag'),
(723305,0,0,22,35,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Set Faction to Friendly'),
(723305,0,0,44,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Set Phase to 3'),
(723305,0,0,1,66,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Emote Salute'),
(723306,0,0,4,147,2,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Remove Quest Giver Flag'),
(723306,0,0,4,46,256,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Remove Immune to Player Flag'),
(723306,0,0,22,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Reset Faction'),
(723306,0,0,44,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Set Phase to 0'),
(734901,0,0,37,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Tomb Fiend - Set Data'),
(735101,0,0,37,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Tomb Reaver - Set Data'),
(793701,0,0,16,5897,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'High Tinker Mekkatorque - Play Sound 5897 on Aggro'),
(793702,0,0,16,7255,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'High Tinker Mekkatorque - Play Sound 7255 on Player Kill'),
(937602,0,0,14,13913,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Blazerunner - Remove Aura Blazerunner''s Aura'),
(953701,0,0,0,0,0,0,0,0,0,0,0,4936,0,0,0,0,0,0,0,0,'Hurley Blackbreath - Say Text'),
(953702,0,0,15,14872,2,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Hurley Blackbreath - Cast Spell Drunken Rage'),
(973601,0,0,15,15504,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Quartermaster Zigris - Cast Spell Drink Healing Potion'),
(973602,0,0,20,19,0,0,0,0,0,0,0,0,0,0,0,12,0,0,0,2428,'Quartermaster Zigris - Move Away from Target'),
(981601,0,0,4,46,33554752,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Set Immune Flags'),
(981601,0,0,44,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Start Phase 1'),
(981602,0,0,14,15282,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Remove Encaged Emberseer'),
(981602,0,0,15,16048,2,0,0,0,0,8,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Cast Emberseer Growing'),
(981602,0,0,15,16245,2,0,0,0,0,8,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Cast Freeze Anim'),
(981602,0,0,0,2,0,0,0,0,0,0,0,5565,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Growth Text 1'),
(981603,0,0,0,2,0,0,0,0,0,0,0,5566,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Growth Text 2'),
(981604,0,0,0,2,0,0,0,0,0,0,0,5567,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Growth Text 3'),
(981604,0,0,14,16245,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Remove Freeze Anim'),
(981604,0,0,15,16047,2,0,0,0,0,8,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Cast Emberseer Full Strength'),
(981604,0,0,39,175266,0,0,0,397215,0,14,0,100,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Activate DarkIronDwarfRune (West)'),
(981604,0,0,39,175267,0,0,0,397218,0,14,0,100,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Activate DarkIronDwarfRune (South-West)'),
(981604,0,0,39,175267,0,0,0,397210,0,14,0,100,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Activate DarkIronDwarfRune (North-West)'),
(981604,0,0,39,175267,0,0,0,397219,0,14,0,100,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Activate DarkIronDwarfRune (South)'),
(981604,0,0,39,175267,0,0,0,397208,0,14,0,100,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Activate DarkIronDwarfRune (North)'),
(981604,0,0,39,175267,0,0,0,397220,0,14,0,100,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Activate DarkIronDwarfRune (South-East)'),
(981604,0,0,39,175267,0,0,0,397203,0,14,0,100,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Activate DarkIronDwarfRune (North-East)'),
(981604,0,0,39,175267,0,0,0,397204,0,14,0,100,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Activate DarkIronDwarfRune (Hidden)'),
(981604,0,0,44,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Start Phase 3'),
(981605,0,0,0,1,0,0,0,0,0,0,0,5268,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Yell'),
(981606,0,0,4,46,33554688,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Remove Immune Flags'),
(981606,0,0,22,754,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Change Faction'),
(981606,0,1,49,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - Combat Pulse'),
(981607,0,0,62,4884,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Pyroguard Emberseer - End Map Event (Success)'),
(981801,0,0,47,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Blackhand Summoner - Flee'),
(981802,0,0,38,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Blackhand Summoner - Set Data 64 TYPE_ROOM_EVENT to GUID'),
(981803,0,0,15,16134,2,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Blackhand Summoner - Cast Spell Blackhand Summoner Presummon Emote'),
(981803,0,1,0,0,0,0,0,0,0,0,0,5613,0,0,0,0,0,0,0,0,'Blackhand Summoner - Say Text'),
(981803,0,2,15,15792,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Blackhand Summoner - Cast Spell Summon Blackhand Veteran'),
(981804,0,0,15,16135,2,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Blackhand Summoner - Cast Spell Blackhand Summoner Presummon Emote'),
(981804,0,1,0,0,0,0,0,0,0,0,0,5611,0,0,0,0,0,0,0,0,'Blackhand Summoner - Say Text'),
(981804,0,2,15,15794,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Blackhand Summoner - Cast Spell Summon Blackhand Veteran'),
(1031601,0,0,39,103161,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Blackhand Incarcerator - Set Immune Flags'),
(1031602,0,0,15,15281,0,0,0,9816,30,10,0,0,0,0,0,0,0,0,0,0,'Blackhand Incarcerator - Cast Encage Emberseer'),
(1031603,0,0,47,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Blackhand Incarcerator - Flee'),
(1220101,0,0,15,21896,2,0,0,55352,0,11,6,0,0,0,0,0,0,0,0,0,'Princess Theradras - Cast Spell Zaetar''s Release'),
(1443501,0,0,29,0,0,0,0,0,0,0,0,0,0,0,0,-100,0,0,0,0,'Prince Thunderan - Reset Threat'),
(1468601,0,0,15,28126,2,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Lady Falther''ess - Cast Spell Spirit Particles (purple)'),
(1468601,0,0,14,28533,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Lady Falther''ess - Remove Aura Transform'),
(1468601,0,0,22,21,4,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Lady Falther''ess - Set Faction'),
(1468601,0,0,0,0,0,0,0,0,0,0,0,12429,0,0,0,0,0,0,0,0,'Lady Falther''ess - Yell Text'),
(1468602,0,0,14,28126,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Lady Falther''ess - Remove Aura Spirit Particles (purple)'),
(1526200,0,0,15,23777,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Obsidian Eradicator - Cast Zero Mana/Full Health DND (Spawn)'),
(1526201,0,0,15,23777,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Obsidian Eradicator - Cast Zero Mana/Full Health DND (Reached Home)'),
(1526202,0,0,15,27628,2,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Obsidian Eradicator - Cast Drop Obsidian (Death)'),
(1526203,0,0,15,23777,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Obsidian Eradicator - Cast Zero Mana/Full Health DND (On Aggro)'),
(1526204,0,0,15,26458,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Obsidian Eradicator - Cast Shock Blast at Full Mana'),
(1533800,0,0,15,23777,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Obsidian Destroyer - Cast Zero Mana/Full Health DND (Spawn)'),
(1533801,0,0,15,23777,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Obsidian Destroyer - Cast Zero Mana/Full Health DND (Reached Home)'),
(1533802,0,0,15,27627,2,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Obsidian Destroyer - Cast Drop Obsidian (Death)'),
(1533803,0,0,15,23777,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Obsidian Destroyer - Cast Zero Mana/Full Health DND (On Aggro)'),
(1533804,0,0,15,25756,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Obsidian Destroyer - Cast Purge at Full Mana'),
(1546601,0,0,15,25495,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Minion of Omen - Cast Spell Firework Effect '),
(1546601,0,0,0,0,0,0,0,0,0,0,0,11008,0,0,0,0,0,0,0,0,'Minion of Omen - Say Emoted Text');

INSERT INTO `generic_scripts` (`id`,`delay`,`priority`,`command`,`datalong`,`datalong2`,`datalong3`,`datalong4`,`target_param1`,`target_param2`,`target_type`,`data_flags`,`dataint`,`dataint2`,`dataint3`,`dataint4`,`x`,`y`,`z`,`o`,`condition_id`,`comments`) VALUES
(5608,0,0,80,0,0,0,0,43196,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Polkelt: Door - Open'),
(5609,0,0,80,0,0,0,0,43203,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Krastinov: Door - Open'),
(5610,0,0,80,0,0,0,0,43184,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Malicia: Door - Open'),
(5611,0,0,80,0,0,0,0,35798,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Illucia: Door - Open'),
(5612,0,0,80,0,0,0,0,43188,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Alexei: Door - Open'),
(5613,0,0,80,0,0,0,0,43187,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Ravenian: Door - Open'),
(5618,0,0,63,5618,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Shadow Portal Polkelt: Risen Guardian - Add to Map Event'),
(5619,0,0,63,5619,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Shadow Portal Krastinov: Risen Guardian - Add to Map Event'),
(5620,0,0,63,5620,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Shadow Portal Malicia: Risen Guardian - Add to Map Event'),
(5621,0,0,63,5621,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Shadow Portal Illucia: Risen Guardian - Add to Map Event'),
(5622,0,0,63,5622,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Shadow Portal Alexei: Risen Guardian - Add to Map Event'),
(5623,0,0,63,5623,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Shadow Portal Ravenian: Risen Guardian - Add to Map Event'),
(9541,0,0,4,46,256,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Blackbreath Crony - Remove Immune To Player Flag'),
(9541,0,0,34,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Blackbreath Crony - Set Home Position'),
(9541,0,0,59,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Blackbreath Crony - Set React State to Aggressive'),
(48841,0,0,39,175270,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Emberseer Event - Ready Runes'),
(48841,0,0,39,175705,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Emberseer Event - Open Doors'),
(48841,0,0,11,261637,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Emberseer Event - Open Emberseer Out'),
(48841,0,0,37,1,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Emberseer Event - Set Instance Data (Encounter Done)'),
(48842,0,0,71,1,0,0,0,9816,30,10,2,0,0,0,0,0,0,0,0,0,'Emberseer Event - Respawn Pyroguard Emberseer'),
(48842,0,0,68,103163,2,10316,100,0,0,0,0,0,0,0,0,0,0,0,0,0,'Emberseer Event - Respawn Dead Blackhand Incarcerators'),
(48842,0,0,39,175270,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Emberseer Event - Ready Runes'),
(48842,0,0,39,175705,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Emberseer Event - Open Doors'),
(103161,0,0,4,46,768,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Blackhand Incarcerator - Set Immune Flags'),
(103162,0,0,4,46,768,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Blackhand Incarcerator - Remove Immune Flags'),
(103162,0,1,49,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Blackhand Incarcerator - Combat Pulse'),
(103163,0,0,39,103161,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Blackhand Incarcerator - Set Immune Flags'),
(103163,0,0,71,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Blackhand Incarcerator - Respawn'),
(175266,0,0,13,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'DarkIronDwarfRune (West) - Activate'),
(175266,1,0,4,9,1,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'DarkIronDwarfRune (West) - Remove In Use Flag'),
(175267,0,0,80,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'DarkIronDwarfRune (Rest) - Set State Active'),
(175268,0,0,80,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'DarkIronDwarfRune - Set State Ready'),
(175270,0,0,87,175268,0,0,0,397215,0,14,0,100,0,0,0,0,0,0,0,0,'Ready DarkIronDwarfRune (West)'),
(175270,0,0,39,175268,0,0,0,397218,0,14,0,100,0,0,0,0,0,0,0,0,'Ready DarkIronDwarfRune (South-West)'),
(175270,0,0,39,175268,0,0,0,397210,0,14,0,100,0,0,0,0,0,0,0,0,'Ready DarkIronDwarfRune (North-West)'),
(175270,0,0,39,175268,0,0,0,397219,0,14,0,100,0,0,0,0,0,0,0,0,'Ready DarkIronDwarfRune (South)'),
(175270,0,0,39,175268,0,0,0,397208,0,14,0,100,0,0,0,0,0,0,0,0,'Ready DarkIronDwarfRune (North)'),
(175270,0,0,39,175268,0,0,0,397220,0,14,0,100,0,0,0,0,0,0,0,0,'Ready DarkIronDwarfRune (South-East)'),
(175270,0,0,39,175268,0,0,0,397203,0,14,0,100,0,0,0,0,0,0,0,0,'Ready DarkIronDwarfRune (North-East)'),
(175270,0,0,39,175268,0,0,0,397204,0,14,0,100,0,0,0,0,0,0,0,0,'Ready DarkIronDwarfRune (Hidden)'),
(175705,0,0,80,0,0,0,0,260283,0,14,0,0,0,0,0,0,0,0,0,0,'Emberseer In - Open'),
(175705,0,0,80,0,0,0,0,260284,0,14,0,0,0,0,0,0,0,0,0,0,'Doors - Open'),
(723301,0,0,44,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Set Phase to 1'),
(723304,0,0,44,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Taskmaster Fizzule - Set Phase to 2');

INSERT INTO `gossip_scripts` (`id`,`delay`,`priority`,`command`,`datalong`,`datalong2`,`datalong3`,`datalong4`,`target_param1`,`target_param2`,`target_type`,`data_flags`,`dataint`,`dataint2`,`dataint3`,`dataint4`,`x`,`y`,`z`,`o`,`condition_id`,`comments`) VALUES
(1947,0,0,0,0,0,0,0,0,0,0,0,4894,0,0,0,0,0,0,0,0,'Doom''rel - Say Text'),
(1947,0,0,37,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Doom''rel - Set Data Tomb of the Seven to In Progress'),
(5675,0,0,10,14435,1800000,1,200,0,0,0,0,8,0,-1,1,-6255,1706.59,6.137,1.323,0,'Highlord Demitrian - Summon Prince Thunderaan'),
(5783,0,0,15,22958,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Highlord Demitrian - Cast Spell Summon Vessel of Rebirth DND'),
(5851,0,0,15,23123,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Cairne Bloodhoof - Cast Spell Cairne''s Hoofprint'),
(144300,0,0,0,0,0,0,0,0,0,0,0,4575,0,0,0,0,0,0,0,0,'Henry Stern - Say Text'),
(144300,1,0,15,13029,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Henry Stern - Cast Spell Goldthorn Tea'),
(144301,0,0,0,0,0,0,0,0,0,0,0,4575,0,0,0,0,0,0,0,0,'Henry Stern - Say Text'),
(144301,1,0,15,13030,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Henry Stern - Cast Spell Mighty Troll''s Blood Potion'),
(194501,0,0,15,14894,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Gloom''rel - Cast Spell'),
(194502,0,0,9,252540,25,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Gloom''rel - Respawn GameObject');

DELETE FROM `event_scripts` WHERE `id` IN (4884);
INSERT INTO `event_scripts` (`id`,`delay`,`priority`,`command`,`datalong`,`datalong2`,`datalong3`,`datalong4`,`target_param1`,`target_param2`,`target_type`,`data_flags`,`dataint`,`dataint2`,`dataint3`,`dataint4`,`x`,`y`,`z`,`o`,`condition_id`,`comments`) VALUES
(4884,0,2,68,103162,2,10316,50,0,0,0,0,0,0,0,0,0,0,0,0,0,'Emberseer Start - Start Script on Incarcerators'),
(4884,0,1,44,2,0,0,0,9816,100,10,2,0,0,0,0,0,0,0,0,0,'Emberseer Start - Start Phase 2 on Pyroguard Emberseer'),
(4884,0,0,61,4884,1200,0,0,9816,100,10,8,0,48841,239,48842,0,0,0,0,0,'Emberseer Start - Start Map Event'),
(4884,0,3,80,1,0,0,0,260283,0,14,0,0,0,0,0,0,0,0,0,0,'Emberseer Start - Close Door'),
(4884,0,4,80,1,0,0,0,260284,0,14,0,0,0,0,0,0,0,0,0,0,'Emberseer Start - Close Door'),
(5618,0,0,61,5618,300,0,0,0,0,0,8,0,0,0,0,0,0,0,0,0,'Shadow Portal Polkelt: Start Scripted Map Event'),
(5618,1,0,80,1,0,0,0,43196,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Polkelt: Door - Close'),
(5618,2,0,10,11598,300000,0,0,0,0,0,0,0,5618,-1,1,256.289,0.652,84.924,4.765,0,'Shadow Portal Polkelt: Summon Risen Guardian'),
(5618,2,0,10,11598,300000,0,0,0,0,0,0,0,5618,-1,1,241.345,4.231,84.924,5.062,0,'Shadow Portal Polkelt: Summon Risen Guardian'),
(5618,2,0,10,11598,300000,0,0,0,0,0,0,0,5618,-1,1,249.715,-5.978,85.106,3.177,0,'Shadow Portal Polkelt: Summon Risen Guardian'),
(5618,2,0,10,11598,300000,0,0,0,0,0,0,0,5618,-1,1,230.05,-9.946,85.317,5.847,0,'Shadow Portal Polkelt: Summon Risen Guardian'),
(5618,3,0,69,5618,0,0,0,0,0,0,0,0,0,5608,5608,0,0,0,0,0,'Shadow Portal Polkelt: Edit Map Event'),
(5619,0,0,61,5619,300,0,0,0,0,0,8,0,0,0,0,0,0,0,0,0,'Shadow Portal Krastinov: Start Scripted Map Event'),
(5619,1,0,80,1,0,0,0,43203,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Krastinov: Door - Close'),
(5619,2,0,10,11598,300000,0,0,0,0,0,0,0,5619,-1,1,180.707,-75.818,84.925,1.396,0,'Shadow Portal Krastinov: Summon Risen Guardian'),
(5619,2,0,10,11598,300000,0,0,0,0,0,0,0,5619,-1,1,185.689,-64.627,84.925,5.55,0,'Shadow Portal Krastinov: Summon Risen Guardian'),
(5619,2,0,10,11598,300000,0,0,0,0,0,0,0,5619,-1,1,175.7,-55.238,85.229,4.772,0,'Shadow Portal Krastinov: Summon Risen Guardian'),
(5619,3,0,69,5619,0,0,0,0,0,0,0,0,0,5609,5609,0,0,0,0,0,'Shadow Portal Krastinov: Edit Map Event'),
(5620,0,0,61,5620,300,0,0,0,0,0,8,0,0,0,0,0,0,0,0,0,'Shadow Portal Malicia: Start Scripted Map Event'),
(5620,1,0,80,1,0,0,0,43184,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Malicia: Door - Close'),
(5620,2,0,10,11598,300000,0,0,0,0,0,0,0,5620,-1,1,123.306,3.933,85.312,6.056,0,'Shadow Portal Malicia: Summon Risen Guardian'),
(5620,2,0,10,11598,300000,0,0,0,0,0,0,0,5620,-1,1,110.892,-6.463,85.312,0.436,0,'Shadow Portal Malicia: Summon Risen Guardian'),
(5620,2,0,10,11598,300000,0,0,0,0,0,0,0,5620,-1,1,102.454,4.374,85.312,2.182,0,'Shadow Portal Malicia: Summon Risen Guardian'),
(5620,3,0,69,5620,0,0,0,0,0,0,0,0,0,5610,5610,0,0,0,0,0,'Shadow Portal Malicia: Edit Map Event'),
(5621,0,0,61,5621,300,0,0,0,0,0,8,0,0,0,0,0,0,0,0,0,'Shadow Portal Illucia: Start Scripted Map Event'),
(5621,1,0,80,1,0,0,0,35798,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Illucia: Door - Close'),
(5621,2,0,10,11598,300000,0,0,0,0,0,0,0,5621,-1,1,239.556,-4.945,72.674,1.4525,0,'Shadow Portal Illucia: Summon Risen Guardian'),
(5621,2,0,10,11598,300000,0,0,0,0,0,0,0,5621,-1,1,226.854,0.262,72.673,3.161,0,'Shadow Portal Illucia: Summon Risen Guardian'),
(5621,2,0,10,11598,300000,0,0,0,0,0,0,0,5621,-1,1,248.115,2.809,72.669,4.668,0,'Shadow Portal Illucia: Summon Risen Guardian'),
(5621,3,0,69,5621,0,0,0,0,0,0,0,0,0,5611,5611,0,0,0,0,0,'Shadow Portal Illucia: Edit Map Event'),
(5622,0,0,61,5622,300,0,0,0,0,0,8,0,0,0,0,0,0,0,0,0,'Shadow Portal Alexei: Start Scripted Map Event'),
(5622,1,0,80,1,0,0,0,43188,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Alexei: Door - Close'),
(5622,2,0,10,11598,300000,0,0,0,0,0,0,0,5622,-1,1,185.616,-42.912,75.4812,4.45059,0,'Shadow Portal Alexei: Summon Risen Guardian'),
(5622,2,0,10,11598,300000,0,0,0,0,0,0,0,5622,-1,1,177.746,-42.7475,75.4812,4.88692,0,'Shadow Portal Alexei: Summon Risen Guardian'),
(5622,2,0,10,11598,300000,0,0,0,0,0,0,0,5622,-1,1,181.825,-42.5812,75.4812,4.66003,0,'Shadow Portal Alexei: Summon Risen Guardian'),
(5622,3,0,69,5622,0,0,0,0,0,0,0,0,0,5612,5612,0,0,0,0,0,'Shadow Portal Alexei: Edit Map Event'),
(5623,0,0,61,5623,300,0,0,0,0,0,8,0,0,0,0,0,0,0,0,0,'Shadow Portal Ravenian: Start Scripted Map Event'),
(5623,1,0,80,1,0,0,0,43187,0,14,2,0,0,0,0,0,0,0,0,0,'Shadow Portal Ravenian: Door - Close'),
(5623,2,0,10,11598,300000,0,0,0,0,0,0,0,5623,-1,1,128.806,-7.874,75.482,5.62,0,'Shadow Portal Ravenian: Summon Risen Guardian'),
(5623,2,0,10,11598,300000,0,0,0,0,0,0,0,5623,-1,1,130.415,-1.113,75.482,2.688,0,'Shadow Portal Ravenian: Summon Risen Guardian'),
(5623,2,0,10,11598,300000,0,0,0,0,0,0,0,5623,-1,1,124.162,5.816,75.482,5.061,0,'Shadow Portal Ravenian: Summon Risen Guardian'),
(5623,3,0,69,5623,0,0,0,0,0,0,0,0,0,5613,5613,0,0,0,0,0,'Shadow Portal Ravenian: Edit Map Event');

INSERT INTO `creature_movement_scripts` (`id`,`delay`,`priority`,`command`,`datalong`,`datalong2`,`datalong3`,`datalong4`,`target_param1`,`target_param2`,`target_type`,`data_flags`,`dataint`,`dataint2`,`dataint3`,`dataint4`,`x`,`y`,`z`,`o`,`condition_id`,`comments`) VALUES
(953701,0,0,0,0,0,0,0,0,0,0,0,4934,0,0,0,0,0,0,0,0,'Hurley Blackbreath - Yell Text'),
(953704,1,0,4,46,256,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Hurley Blackbreath - Remove Immune To Player Flag'),
(953704,1,0,34,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Hurley Blackbreath - Set Home Position'),
(953704,0,0,20,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,'Hurley Blackbreath - Move Idle'),
(953704,1,0,59,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Hurley Blackbreath - Set React State to Aggressive'),
(953704,1,0,68,9541,2,9541,30,0,0,0,0,0,0,0,0,0,0,0,0,0,'Hurley Blackbreath - Start Script on Cronies');

DELETE FROM `creature_ai_events` WHERE `id` IN (1526200, 1526201, 1526203, 1526205, 1526206, 1533801, 1533802);
INSERT INTO `creature_ai_events` (`id`,`creature_id`,`condition_id`,`event_type`,`event_inverse_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action1_script`,`action2_script`,`action3_script`,`comment`) VALUES
(185304,1853,17950,0,0,100,13,16000,16000,20000,35000,185304,0,0,'Darkmaster Gandling - Cast Shadow Portal in Combat'),
(185303,1853,0,6,0,100,0,0,0,0,0,185303,0,0,'Darkmaster Gandling - Set Data on Death'),
(185302,1853,0,21,0,100,0,0,0,0,0,185302,0,0,'Darkmaster Gandling - Set Data on Reached Home'),
(185301,1853,0,11,0,100,0,0,0,0,0,185301,0,0,'Darkmaster Gandling - Yell on Spawn'),
(278401,2784,0,4,0,100,0,0,0,0,0,278401,0,0,'King Magni Bronzebeard - Play Sound 5896 on Aggro'),
(305700,3057,0,4,0,100,0,0,0,0,0,305700,0,0,'Cairne Bloodhoof - Play Sound 5884 on Aggro'),
(345701,3457,0,2,0,100,4,15,0,0,0,345701,0,0,'Razormane Stalker - Flee at 15% HP'),
(454303,4543,0,5,0,100,1,10000,10000,0,0,454303,0,0,'Bloodmage Thalnos - Yell Text on Killed Unit'),
(454304,4543,0,4,0,100,0,0,0,0,0,454304,0,0,'Bloodmage Thalnos - Yell Text on Aggro'),
(454302,4543,0,2,0,100,0,50,1,0,0,454302,0,0,'Bloodmage Thalnos - Yell Text at 50% HP'),
(454301,4543,0,6,0,100,0,0,0,0,0,454301,0,0,'Bloodmage Thalnos - Summon Scorn on Death'),
(723301,7233,0,8,14,100,1,10113,-1,1000,1000,723301,0,0,'Taskmaster Fizzule - First Flare (Phase 0)'),
(723302,7233,0,8,13,100,1,10113,-1,1000,1000,723302,0,0,'Taskmaster Fizzule - Second Flare (Phase 1)'),
(723303,7233,0,22,11,100,1,78,0,0,0,723303,0,0,'Taskmaster Fizzule - Add Quest Giver Flag on Emote Salute (Phase 2)'),
(723304,7233,0,8,12,100,1,10137,-1,1000,1000,723304,0,0,'Taskmaster Fizzule - First Fizzule''s Folly'),
(723305,7233,0,8,11,100,1,10137,-1,1000,1000,723305,0,0,'Taskmaster Fizzule - Second Fizzule''s Folly'),
(723306,7233,0,1,1,100,1,120000,120000,120000,120000,723306,0,0,'Taskmaster Fizzule - Reset every 2 minutes'),
(723307,7233,0,11,0,100,1,0,0,0,0,723306,0,0,'Taskmaster Fizzule - Reset flags on Respawn'),
(734901,7349,0,6,0,100,0,0,0,0,0,734901,0,0,'Tomb Fiend - Set Data on Death'),
(735101,7351,0,6,0,100,0,0,0,0,0,735101,0,0,'Tomb Reaver - Set Data on Death'),
(793701,7937,0,4,0,100,0,0,0,0,0,793701,0,0,'High Tinker Mekkatorque - Play Sound 5897 on Aggro'),
(793702,7937,0,5,0,100,0,0,0,1,0,793702,0,0,'High Tinker Mekkatorque - Play Sound 7255 on Player Kill'),
(937602,9376,0,8,0,100,1,14247,-1,1000,1000,937602,0,0,'Blazerunner - Remove Aura on Hit By Spell Blazerunner Dispel'),
(953702,9537,0,2,0,100,0,30,1,0,0,953702,0,0,'Hurley Blackbreath - Cast Drunken Rage at 30% HP'),
(953701,9537,0,4,0,100,0,0,0,0,0,953701,0,0,'Hurley Blackbreath - Say on Aggro'),
(973601,9736,0,2,0,100,0,50,1,0,0,973601,0,0,'Quartermaster Zigris - Drink Healing Potion at 50% HP'),
(973602,9736,0,33,0,100,1,10000,10000,0,0,973602,0,0,'Quartermaster Zigris - Run Away from Rooted Target'),
(981603,9816,0,1,2,100,0,35000,35000,0,0,981603,0,0,'Pyroguard Emberseer - Out of Combat (Phase 2 Growth 2)'),
(981602,9816,0,1,2,100,0,5000,5000,0,0,981602,0,0,'Pyroguard Emberseer - Out of Combat (Phase 2 Growth 1)'),
(981601,9816,0,1,0,100,0,0,0,0,0,981601,0,0,'Pyroguard Emberseer - Out of Combat'),
(981607,9816,0,6,0,100,0,0,0,0,0,981607,0,0,'Pyroguard Emberseer - Death'),
(981606,9816,0,1,6,100,0,3000,3000,0,0,981606,0,0,'Pyroguard Emberseer - Out of Combat (Phase 3 Attack Start)'),
(981605,9816,0,1,6,100,0,1000,1000,0,0,981605,0,0,'Pyroguard Emberseer - Out of Combat (Phase 3 Yell)'),
(981604,9816,0,1,2,100,0,65000,65000,0,0,981604,0,0,'Pyroguard Emberseer - Out of Combat (Phase 2 Growth 3)'),
(981801,9818,0,2,0,100,4,15,0,0,0,981801,0,0,'Blackhand Summoner - Flee at 15% HP'),
(981803,9818,0,0,0,100,7,6000,22000,16000,24000,981803,981804,0,'Blackhand Summoner - Summon Blackhand Veteran or Dreadweaver in Combat'),
(981802,9818,0,6,0,100,0,0,0,0,0,981802,0,0,'Blackhand Summoner - Set Data on Death'),
(1031603,10316,0,2,0,100,4,15,0,0,0,1031603,0,0,'Blackhand Incarcerator - Flee at 15% HP'),
(1031602,10316,0,1,0,100,0,0,0,0,0,1031602,0,0,'Blackhand Incarcerator - Cast Encage Emberseer OOC'),
(1031601,10316,0,11,0,100,0,0,0,0,0,1031601,0,0,'Blackhand Incarcerator - Set Immune Flags OOC'),
(1220101,12201,0,6,0,100,0,0,0,0,0,1220101,0,0,'Princess Theradras - Summon Zaetar''s Spirit on Death'),
(1443501,14435,0,36,0,100,1,23009,-1,0,0,1443501,0,0,'Prince Thunderan - Reset Threat on Tendrils of Air Hitting Target'),
(1468601,14686,85,10,0,100,1,2,10,1,1,1468601,0,0,'Lady Falther''ess - Transform on Unit in LoS'),
(1468602,14686,0,21,0,100,0,0,0,0,0,1468602,0,0,'Lady Falther''ess - Remove Spirit Particles Aura on Reached Home'),
(1526203,15262,0,4,0,100,0,0,0,0,0,1526203,0,0,'Obsidian Eradicator - Cast Zero Mana/Full Health DND (On Aggro)'),
(1526202,15262,0,6,0,100,0,0,0,0,0,1526202,0,0,'Obsidian Eradicator - Cast Drop Obsidian (Death)'),
(1526204,15262,0,3,0,100,0,100,99,1000,1000,1526204,0,0,'Obsidian Eradicator - Cast Shock Blast at Full Mana'),
(1526201,15262,0,21,0,100,0,0,0,0,0,1526201,0,0,'Obsidian Eradicator - Cast Zero Mana/Full Health DND (Reached Home)'),
(1526200,15262,0,11,0,100,0,0,0,0,0,1526200,0,0,'Obsidian Eradicator - Cast Zero Mana/Full Health DND (Spawn)'),
(1533802,15338,0,6,0,100,0,0,0,0,0,1533802,0,0,'Obsidian Destroyer - Cast Drop Obsidian (Death)'),
(1533800,15338,0,11,0,100,0,0,0,0,0,1533800,0,0,'Obsidian Destroyer - Cast Zero Mana/Full Health DND (Spawn)'),
(1533804,15338,0,3,0,100,0,100,99,1000,1000,1533804,0,0,'Obsidian Destroyer - Cast Purge at Full Mana'),
(1533803,15338,0,4,0,100,0,0,0,0,0,1533803,0,0,'Obsidian Destroyer - Cast Zero Mana/Full Health DND (On Aggro)'),
(1533801,15338,0,21,0,100,0,0,0,0,0,1533801,0,0,'Obsidian Destroyer - Cast Zero Mana/Full Health DND (Reached Home)'),
(1546601,15466,0,8,0,100,1,26374,-1,1,1,1546601,0,0,'Minion of Omen - Cast Firework Effect on Hit by Spell');

INSERT INTO `creature_movement_template` (`entry`,`point`,`position_x`,`position_y`,`position_z`,`orientation`,`waittime`,`wander_distance`,`script_id`,`path_id`) VALUES
(9537,1,855.816,-149.763,-49.671,0.575959,0,0,953701,0),
(9537,2,884.958,-147.708,-49.7599,100,0,0,0,0),
(9537,3,890.479,-147.318,-49.7617,100,0,0,0,0),
(9537,4,896.846,-147.319,-49.7627,100,5000,0,953704,0),
(9537,5,896.846,-147.319,-49.7627,100,0,0,0,0),
(14693,1,1796.82,1219.18,18.2921,100,0,0,0,0),
(14693,2,1797.05,1255.55,18.4921,100,0,0,0,0),
(14693,3,1796.59,1293.25,18.6921,100,0,0,0,0),
(14693,4,1795.52,1313.36,18.816,100,0,0,0,0),
(14693,5,1788.83,1324.41,19.0199,100,0,0,0,0),
(14693,6,1789.98,1351.44,18.9087,100,0,0,0,0),
(14693,7,1798.52,1381.8,18.8921,100,0,0,0,0),
(14693,8,1803.86,1350.71,18.9157,100,0,0,0,0),
(14693,9,1805.17,1324.8,19.1097,100,0,0,0,0),
(14693,10,1798.9,1313.85,18.8076,100,0,0,0,0),
(14693,11,1798.07,1293.78,18.6921,100,0,0,0,0),
(14693,12,1797.58,1255.6,18.4921,100,0,0,0,0),
(14693,13,1798.01,1219.71,18.2921,100,0,0,0,0),
(14693,14,1797.58,1255.6,18.4921,100,0,0,0,0),
(14693,15,1798.07,1293.78,18.6921,100,0,0,0,0),
(14693,16,1798.9,1313.85,18.8076,100,0,0,0,0),
(14693,17,1805.14,1324.75,19.0921,100,0,0,0,0),
(14693,18,1803.86,1350.71,18.9157,100,0,0,0,0),
(14693,19,1798.52,1381.8,18.8921,100,0,0,0,0),
(14693,20,1789.98,1351.44,18.9087,100,0,0,0,0),
(14693,21,1788.83,1324.41,19.0199,100,0,0,0,0),
(14693,22,1795.52,1313.36,18.816,100,0,0,0,0),
(14693,23,1796.59,1293.25,18.6921,100,0,0,0,0),
(14693,24,1797.05,1255.55,18.4921,100,0,0,0,0);

INSERT INTO `spell_target_position` (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`,`build_min`,`build_max`) VALUES
(17863,289,274.877,1.33366,85.3117,3.22886,0,5875),
(17939,289,182.246,-95.4371,85.3117,1.5694,0,5875),
(17943,289,86.6634,-1.96039,85.3117,0.017453,0,5875),
(17944,289,265.956,0.903429,75.3334,3.07178,0,5875),
(17946,289,178.724,-91.0232,70.8568,1.64061,0,5875),
(17948,289,103.305,-1.67752,75.2183,6.17846,0,5875);

INSERT INTO `creature_movement` (`id`,`point`,`position_x`,`position_y`,`position_z`,`orientation`,`waittime`,`wander_distance`,`script_id`,`path_id`) VALUES
(2353,1,248.659,153.031,109.788,100,0,0,0,0),
(2353,2,200.116,150.961,109.909,100,0,0,0,0),
(2353,3,199.948,127.819,109.922,100,0,0,0,0),
(2353,4,200.223,151.043,109.91,100,0,0,0,0),
(2353,5,174.822,152.469,109.696,100,0,0,0,0),
(2353,6,199.917,151.078,109.908,100,0,0,0,0),
(2353,7,224.709,133.206,109.722,100,0,0,0,0),
(2353,8,200.7,151.368,109.915,100,0,0,0,0),
(2353,9,222.267,166.311,109.784,100,0,0,0,0),
(2353,10,222.267,166.311,109.784,100,0,0,0,0),
(2353,11,200.7,151.368,109.915,100,0,0,0,0),
(2353,12,224.709,133.206,109.722,100,0,0,0,0),
(2353,13,199.917,151.078,109.908,100,0,0,0,0),
(2353,14,174.822,152.469,109.696,100,0,0,0,0),
(2353,15,200.223,151.043,109.91,100,0,0,0,0),
(2353,16,199.948,127.819,109.922,100,0,0,0,0),
(2353,17,200.116,150.961,109.909,100,0,0,0,0);

INSERT INTO `game_event` (`entry`,`start_time`,`end_time`,`occurence`,`length`,`holiday`,`description`,`hardcoded`,`disabled`,`patch_min`,`patch_max`) VALUES
(43,'0000-00-00 00:00:00','0000-00-00 00:00:00',1,999999999,0,'Lunar Festival: Minions of Omen',1,0,7,10);

DELETE FROM `gameobject` WHERE `guid` IN (232790, 260283, 261637, 397203, 397208, 397210, 397215, 397218, 397219, 397220);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecsmin`,`spawntimesecsmax`,`animprogress`,`state`,`spawn_flags`,`visibility_mod`,`patch_min`,`patch_max`) VALUES
(232790,175706,229,144.445,-280.941,91.5476,1.58825,0,0,0.71325,0.70091,25,25,100,1,0,0,0,10),
(260283,175244,229,216.443,-286.135,76.9406,3.14159,0,0,0,-1,25,25,100,1,0,0,0,10),
(260284,175705,229,175.127,-258.945,91.5603,0,0,0,0,1,25,25,100,0,0,0,0,10),
(261637,175153,229,113.751,-258.945,91.5603,0,0,0,0,1,25,25,100,1,0,0,0,10),
(397203,175272,229,162.401,-276.824,91.4701,0,0,0,0,1,25,25,100,1,0,0,0,10),
(397204,175187,229,144.37,-299.198,91.4701,0,0,0,0,1,25,25,100,1,0,0,0,10),
(397208,175270,229,162.443,-258.904,91.4701,0,0,0,0,1,25,25,100,1,0,0,0,10),
(397210,175268,229,162.466,-240.765,91.4688,0,0,0,0,1,25,25,100,1,0,0,0,10),
(397215,175266,229,144.375,-240.826,91.4713,0,0,0,0,1,25,25,100,1,0,0,0,10),
(397218,175267,229,126.354,-240.77,91.4701,0,0,0,0,1,25,25,100,1,0,0,0,10),
(397219,175269,229,126.295,-258.732,91.4701,0,0,0,0,1,25,25,100,1,0,0,0,10),
(397220,175271,229,126.402,-276.79,91.4701,0,0,0,0,1,25,25,100,1,0,0,0,10);

DELETE FROM `creature` WHERE `guid` IN (2349, 2350, 2351, 2353, 40278, 40279, 40280, 40281, 40282, 40451, 40452, 40453);
INSERT INTO `creature` (`guid`,`id`,`id2`,`id3`,`id4`,`id5`,`map`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecsmin`,`spawntimesecsmax`,`wander_distance`,`health_percent`,`mana_percent`,`movement_type`,`spawn_flags`,`visibility_mod`,`patch_min`,`patch_max`) VALUES
(2349,14682,0,0,0,0,33,-225.131,2302.95,94.7599,6.02139,604800,604800,0,100,0,0,0,0,0,10),
(2351,14686,0,0,0,0,129,2583.18,695.861,56.8033,1.8675,604800,604800,0,100,100,0,0,0,0,10),
(2353,14695,0,0,0,0,289,200.201,150.839,109.879,5.06145,604800,604800,0,100,0,2,0,0,0,10),
(40278,10316,0,0,0,0,229,162.46,-258.961,91.6177,3.08923,10800,10800,0,100,0,0,0,0,0,10),
(40279,10316,0,0,0,0,229,162.216,-240.971,91.6895,3.89208,10800,10800,0,100,0,0,0,0,0,10),
(40280,10316,0,0,0,0,229,144.283,-240.994,91.6227,4.72984,10800,10800,0,100,0,0,0,0,0,10),
(40281,10316,0,0,0,0,229,126.508,-240.895,91.6215,5.53269,10800,10800,0,100,0,0,0,0,0,10),
(40282,10316,0,0,0,0,229,126.307,-258.625,91.6371,0.0349066,10800,10800,0,100,0,0,0,0,0,10),
(40451,10316,0,0,0,0,229,126.447,-276.597,91.6376,0.820305,10800,10800,0,100,0,0,0,0,0,10),
(40452,10316,0,0,0,0,229,162.327,-276.759,91.6961,2.32129,10800,10800,0,100,0,0,0,0,0,10),
(40453,9816,0,0,0,0,229,144.438,-258.034,96.4066,4.67748,1000000,1000000,0,100,0,0,0,0,0,10),
(55352,12238,0,0,0,0,349,28.1887,62.3964,-123.161,4.31096,120,120,0,100,100,0,64,0,0,10);

UPDATE `creature_template` SET `script_name` = '' WHERE `entry` IN (1200, 9376, 15338);
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 18530 WHERE `entry` = 1853;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 27840, `mechanic_immune_mask` = 617299803 WHERE `entry` = 2784;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 30570, `gossip_menu_id` = 5851, `mechanic_immune_mask` = 617299803 WHERE `entry` = 3057;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `auras` = '7939 22766' WHERE `entry` = 3457;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 45430 WHERE `entry` = 4543;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '' WHERE `entry` IN (7233, 7351);
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 73490 WHERE `entry` = 7349;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `spell_list_id` = 79370, `mechanic_immune_mask` = 617299803 WHERE `entry` = 7937;
UPDATE `creature_template` SET `script_name` = '', `gossip_menu_id` = 1443 WHERE `entry` = 8696;
UPDATE `creature_template` SET `faction` = 54 WHERE `entry` IN (9034, 9035, 9036, 9038, 9040);
UPDATE `creature_template` SET `script_name` = '', `gossip_menu_id` = 1945, `faction` = 54 WHERE `entry` = 9037;
UPDATE `creature_template` SET `gossip_menu_id` = 1947, `faction` = 54 WHERE `entry` = 9039;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 95370, `movement_type` = 0 WHERE `entry` = 9537;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 97360 WHERE `entry` = 9736;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 98160, `auras` = '13377 15282', `mechanic_immune_mask` = 613122011 WHERE `entry` = 9816;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 98180 WHERE `entry` = 9818;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 103160 WHERE `entry` = 10316;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 122010, `school_immune_mask` = 8 WHERE `entry` = 12201;
UPDATE `creature_template` SET `script_name` = '', `gossip_menu_id` = 5675 WHERE `entry` = 14347;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 144350, `mechanic_immune_mask` = 617316187, `immunity_flags` = 8 WHERE `entry` = 14435;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `spell_list_id` = 146860, `auras` = '28533' WHERE `entry` = 14686;
UPDATE `creature_template` SET `script_name` = '', `spell_list_id` = 146930, `auras` = '28126', `movement_type` = 2 WHERE `entry` = 14693;
UPDATE `creature_template` SET `script_name` = '', `spell_list_id` = 146950, `auras` = '28126' WHERE `entry` = 14695;
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = '', `auras` = '17327' WHERE `entry` = 15466;
UPDATE `creature_template` SET `spell_list_id` = 154670, `mechanic_immune_mask` = 650854399, `immunity_flags` = 8 WHERE `entry` = 15467;

DELETE FROM `game_event_creature` WHERE `guid` = 2350;
UPDATE `game_event_creature` SET `event` = 43 WHERE `event` = 7 AND `guid` BETWEEN 2330374 AND 2330396;

DELETE FROM `scripted_event_id` WHERE `id` = 4884;

-- King Magni's line at the end of TortoiseWoW's quest Assaulting Hateforge,
-- until now part of his C++ script.
INSERT INTO `quest_end_scripts` (`id`, `delay`, `command`, `dataint`, `comments`) VALUES (40489, 0, 0, 66155, 'Assaulting Hateforge: King Magni Bronzebeard - Talk');
UPDATE `broadcast_text` SET `emote_id1` = 1 WHERE `entry` = 66155;
UPDATE `quest_template` SET `CompleteScript` = 40489 WHERE `entry` = 40489;
UPDATE `creature_template` SET `leash_range` = 50 WHERE `entry` = 3057;
UPDATE `creature_template` SET `speed_run` = 1 WHERE `entry` = 14435;
UPDATE `creature_template` SET `speed_walk` = 1 WHERE `entry` IN (7349, 8696, 14686, 15466);
UPDATE `creature_template` SET `damage_school` = 5 WHERE `entry` = 14686;
UPDATE `creature_template` SET `static_flags1` = `static_flags1` | 0x400 WHERE `entry` IN (15338, 15467);
UPDATE `creature_template` SET `npc_flags` = 1, `trainer_type` = 0 WHERE `entry` = 8696;

DELETE FROM `npc_trainer` WHERE `entry` = 8696;

-- Blackwing Lair's Suppression Devices: the script casts the spell of a trap,
-- while the object was still a goober without one, so they never slowed anyone.
UPDATE `gameobject_template` SET `type` = 6, `data0` = 55, `data3` = 22247, `data4` = 0, `data6` = 235929600 WHERE `entry` = 179784;

-- Two Rage Talon Flamescales had a movement type that needs a path and no path.
UPDATE `creature` SET `position_x` = 75.7734, `position_y` = -315.799, `position_z` = 91.4449, `orientation` = 0.541888, `movement_type` = 1 WHERE `guid` = 40483;
UPDATE `creature` SET `position_x` = 81.0064, `position_y` = -284.353, `position_z` = 91.5332, `orientation` = 0.601318, `movement_type` = 1 WHERE `guid` = 40486;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
