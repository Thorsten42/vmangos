DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224160300');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224160300');
-- Add your query below.


-- turtle-dump: on top
-- The Spitelash naga of Azshara fought without any of their abilities. VMaNGOS's behaviour replaces the old
-- script (the polymorph quest Fragmented Magic included).
INSERT INTO `conditions` (`condition_entry`,`type`,`value1`,`value2`,`value3`,`value4`,`flags`) VALUES
(9364,9,9364,1,0,0,0),
(9365,-1,85,9364,0,0,0);
INSERT INTO `creature_spells` (`entry`,`name`,`spellId_1`,`probability_1`,`castTarget_1`,`targetParam1_1`,`targetParam2_1`,`castFlags_1`,`delayInitialMin_1`,`delayInitialMax_1`,`delayRepeatMin_1`,`delayRepeatMax_1`,`scriptId_1`,`spellId_2`,`probability_2`,`castTarget_2`,`targetParam1_2`,`targetParam2_2`,`castFlags_2`,`delayInitialMin_2`,`delayInitialMax_2`,`delayRepeatMin_2`,`delayRepeatMax_2`,`scriptId_2`,`spellId_3`,`probability_3`,`castTarget_3`,`targetParam1_3`,`targetParam2_3`,`castFlags_3`,`delayInitialMin_3`,`delayInitialMax_3`,`delayRepeatMin_3`,`delayRepeatMax_3`,`scriptId_3`,`spellId_4`,`probability_4`,`castTarget_4`,`targetParam1_4`,`targetParam2_4`,`castFlags_4`,`delayInitialMin_4`,`delayInitialMax_4`,`delayRepeatMin_4`,`delayRepeatMax_4`,`scriptId_4`,`spellId_5`,`probability_5`,`castTarget_5`,`targetParam1_5`,`targetParam2_5`,`castFlags_5`,`delayInitialMin_5`,`delayInitialMax_5`,`delayRepeatMin_5`,`delayRepeatMax_5`,`scriptId_5`,`spellId_6`,`probability_6`,`castTarget_6`,`targetParam1_6`,`targetParam2_6`,`castFlags_6`,`delayInitialMin_6`,`delayInitialMax_6`,`delayRepeatMin_6`,`delayRepeatMax_6`,`scriptId_6`,`spellId_7`,`probability_7`,`castTarget_7`,`targetParam1_7`,`targetParam2_7`,`castFlags_7`,`delayInitialMin_7`,`delayInitialMax_7`,`delayRepeatMin_7`,`delayRepeatMax_7`,`scriptId_7`,`spellId_8`,`probability_8`,`castTarget_8`,`targetParam1_8`,`targetParam2_8`,`castFlags_8`,`delayInitialMin_8`,`delayInitialMax_8`,`delayRepeatMin_8`,`delayRepeatMax_8`,`scriptId_8`) VALUES
(61900,'Azshara - Spitelash Warrior',6713,100,1,0,0,0,6,9,11,15,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(61930,'Azshara - Spitelash Screamer',3589,100,1,0,0,0,7,9,12,15,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(61940,'Azshara - Spitelash Serpent Guard',25710,100,1,0,0,0,6,8,9,13,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(61950,'Azshara - Spitelash Siren',11640,100,17,0,0,0,6,10,12,17,0,11831,100,1,0,0,64,4,8,13,15,0,12551,100,1,0,0,0,3,5,12,16,0,6660,100,1,0,0,8,0,0,2,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(61960,'Azshara - Spitelash Myrmidon',11976,100,1,0,0,0,5,7,6,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(78850,'Azshara - Spitelash Battlemaster',22120,100,1,0,0,0,0,0,20,30,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0),
(78860,'Azshara - Spitelash Enchantress',15790,100,1,0,0,136,0,0,5,5,0,3443,100,0,0,0,0,5,9,18,24,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
INSERT INTO `generic_scripts` (`id`,`delay`,`priority`,`command`,`datalong`,`datalong2`,`datalong3`,`datalong4`,`target_param1`,`target_param2`,`target_type`,`data_flags`,`dataint`,`dataint2`,`dataint3`,`dataint4`,`x`,`y`,`z`,`o`,`condition_id`,`comments`) VALUES
(619001,0,0,15,29124,2,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Spitelash Warrior - Cast Spell Polymorph'),
(619001,5,0,15,28406,2,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Spitelash Warrior - Cast Spell Polymorph Backfire'),
(619001,5,0,15,6924,2,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,'Spitelash Warrior - Cast Spell Remove Polymorph'),
(619001,6,0,44,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Warrior - Set Phase to 0'),
(619001,6,0,18,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Warrior - Despawn');
INSERT INTO `creature_ai_scripts` (`id`,`delay`,`priority`,`command`,`datalong`,`datalong2`,`datalong3`,`datalong4`,`target_param1`,`target_param2`,`target_type`,`data_flags`,`dataint`,`dataint2`,`dataint3`,`dataint4`,`x`,`y`,`z`,`o`,`condition_id`,`comments`) VALUES
(619001,0,0,39,619001,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Spitelash Warrior - Start Script'),
(619001,0,0,44,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Warrior - Set Phase to 1'),
(619301,0,0,39,619001,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Spitelash Screamer - Start Script'),
(619301,0,0,44,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Screamer - Set Phase to 1'),
(619305,0,0,47,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Screamer - Flee'),
(619401,0,0,39,619001,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Spitelash Serpent Guard - Start Script'),
(619401,0,0,44,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Serpent Guard - Set Phase to 1'),
(619501,0,0,39,619001,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Spitelash Siren - Start Script'),
(619501,0,0,44,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Siren - Set Phase to 1'),
(619505,0,0,20,19,0,20,0,0,0,0,0,0,0,0,0,12,0,0,0,2428,'Spitelash Siren - Move Away from Target'),
(619506,0,0,47,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Siren - Flee'),
(619601,0,0,39,619001,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Spitelash Myrmidon - Start Script'),
(619601,0,0,44,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Myrmidon - Set Phase to 1'),
(788501,0,0,39,619001,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Spitelash Battlemaster - Start Script'),
(788501,0,0,44,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Battlemaster - Set Phase to 1'),
(788601,0,0,39,619001,0,0,0,0,0,0,0,100,0,0,0,0,0,0,0,0,'Spitelash Enchantress - Start Script'),
(788601,0,0,44,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Enchantress - Set Phase to 1'),
(788605,0,0,47,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'Spitelash Enchantress - Flee');
INSERT INTO `creature_ai_events` (`id`,`creature_id`,`condition_id`,`event_type`,`event_inverse_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action1_script`,`action2_script`,`action3_script`,`comment`) VALUES
(619001,6190,9365,8,2,100,1,118,-1,30000,30000,619001,0,0,'Spitelash Warrior - Start Script on Polymorph'),
(619002,6190,9365,8,2,100,1,12824,-1,30000,30000,619001,0,0,'Spitelash Warrior - Start Script on Polymorph'),
(619003,6190,9365,8,2,100,1,12825,-1,30000,30000,619001,0,0,'Spitelash Warrior - Start Script on Polymorph'),
(619004,6190,9365,8,2,100,1,12826,-1,30000,30000,619001,0,0,'Spitelash Warrior - Start Script on Polymorph'),
(619301,6193,9365,8,2,100,1,118,-1,30000,30000,619301,0,0,'Spitelash Screamer - Start Script on Polymorph'),
(619302,6193,9365,8,2,100,1,12824,-1,30000,30000,619301,0,0,'Spitelash Screamer - Start Script on Polymorph'),
(619303,6193,9365,8,2,100,1,12825,-1,30000,30000,619301,0,0,'Spitelash Screamer - Start Script on Polymorph'),
(619304,6193,9365,8,2,100,1,12826,-1,30000,30000,619301,0,0,'Spitelash Screamer - Start Script on Polymorph'),
(619305,6193,9365,2,2,100,4,15,1,0,0,619305,0,0,'Spitelash Screamer - Flee at 15% HP'),
(619401,6194,9365,8,2,100,1,118,-1,30000,30000,619401,0,0,'Spitelash Serpent Guard - Start Script on Polymorph'),
(619402,6194,9365,8,2,100,1,12824,-1,30000,30000,619401,0,0,'Spitelash Serpent Guard - Start Script on Polymorph'),
(619403,6194,9365,8,2,100,1,12825,-1,30000,30000,619401,0,0,'Spitelash Serpent Guard - Start Script on Polymorph'),
(619404,6194,9365,8,2,100,1,12826,-1,30000,30000,619401,0,0,'Spitelash Serpent Guard - Start Script on Polymorph'),
(619501,6195,9365,8,2,100,1,118,-1,30000,30000,619501,0,0,'Spitelash Siren - Start Script on Polymorph'),
(619502,6195,9365,8,2,100,1,12824,-1,30000,30000,619501,0,0,'Spitelash Siren - Start Script on Polymorph'),
(619503,6195,9365,8,2,100,1,12825,-1,30000,30000,619501,0,0,'Spitelash Siren - Start Script on Polymorph'),
(619504,6195,9365,8,2,100,1,12826,-1,30000,30000,619501,0,0,'Spitelash Siren - Start Script on Polymorph'),
(619505,6195,9365,33,2,100,1,10000,10000,0,0,619505,0,0,'Spitelash Siren - Run Away on Rooted Target'),
(619506,6195,9365,2,2,100,4,15,1,0,0,619506,0,0,'Spitelash Siren - Flee at 15% HP'),
(619601,6196,9365,8,2,100,1,118,-1,30000,30000,619601,0,0,'Spitelash Myrmidon - Start Script on Polymorph'),
(619602,6196,9365,8,2,100,1,12824,-1,30000,30000,619601,0,0,'Spitelash Myrmidon - Start Script on Polymorph'),
(619603,6196,9365,8,2,100,1,12825,-1,30000,30000,619601,0,0,'Spitelash Myrmidon - Start Script on Polymorph'),
(619604,6196,9365,8,2,100,1,12826,-1,30000,30000,619601,0,0,'Spitelash Myrmidon - Start Script on Polymorph'),
(788501,7885,9365,8,2,100,1,118,-1,30000,30000,788501,0,0,'Spitelash Battlemaster - Start Script on Polymorph'),
(788502,7885,9365,8,2,100,1,12824,-1,30000,30000,788501,0,0,'Spitelash Battlemaster - Start Script on Polymorph'),
(788503,7885,9365,8,2,100,1,12825,-1,30000,30000,788501,0,0,'Spitelash Battlemaster - Start Script on Polymorph'),
(788504,7885,9365,8,2,100,1,12826,-1,30000,30000,788501,0,0,'Spitelash Battlemaster - Start Script on Polymorph'),
(788601,7886,9365,8,2,100,1,118,-1,30000,30000,788601,0,0,'Spitelash Enchantress - Start Script on Polymorph'),
(788602,7886,9365,8,2,100,1,12824,-1,30000,30000,788601,0,0,'Spitelash Enchantress - Start Script on Polymorph'),
(788603,7886,9365,8,2,100,1,12825,-1,30000,30000,788601,0,0,'Spitelash Enchantress - Start Script on Polymorph'),
(788604,7886,9365,8,2,100,1,12826,-1,30000,30000,788601,0,0,'Spitelash Enchantress - Start Script on Polymorph'),
(788605,7886,9365,2,2,100,4,15,1,0,0,788605,0,0,'Spitelash Enchantress - Flee at 15% HP');
UPDATE `creature_template` SET `ai_name`='EventAI', `script_name`='', `spell_list_id`=61900 WHERE `entry`=6190; -- Spitelash Warrior (ours: '' 'mobs_spitelashes' 0)
UPDATE `creature_template` SET `ai_name`='EventAI', `script_name`='', `spell_list_id`=61930 WHERE `entry`=6193; -- Spitelash Screamer (ours: '' 'mobs_spitelashes' 0)
UPDATE `creature_template` SET `ai_name`='EventAI', `script_name`='', `spell_list_id`=61940 WHERE `entry`=6194; -- Spitelash Serpent Guard (ours: '' 'mobs_spitelashes' 0)
UPDATE `creature_template` SET `ai_name`='EventAI', `script_name`='', `spell_list_id`=61950 WHERE `entry`=6195; -- Spitelash Siren (ours: '' 'mobs_spitelashes' 0)
UPDATE `creature_template` SET `ai_name`='EventAI', `script_name`='', `spell_list_id`=61960 WHERE `entry`=6196; -- Spitelash Myrmidon (ours: '' 'mobs_spitelashes' 0)
UPDATE `creature_template` SET `ai_name`='EventAI', `script_name`='', `spell_list_id`=78850 WHERE `entry`=7885; -- Spitelash Battlemaster (ours: '' 'mobs_spitelashes' 0)
UPDATE `creature_template` SET `ai_name`='EventAI', `script_name`='', `spell_list_id`=78860 WHERE `entry`=7886; -- Spitelash Enchantress (ours: '' 'mobs_spitelashes' 0)

-- Lines that were missing: Devlin Agamand and Caretaker Caice while idle, Lillith Nefara when attacking.
INSERT INTO `creature_ai_scripts` (`id`,`delay`,`priority`,`command`,`datalong`,`datalong2`,`datalong3`,`datalong4`,`target_param1`,`target_param2`,`target_type`,`data_flags`,`dataint`,`dataint2`,`dataint3`,`dataint4`,`x`,`y`,`z`,`o`,`condition_id`,`comments`) VALUES
(165703,0,0,0,0,0,0,0,0,0,0,0,567,568,569,570,0,0,0,0,0,'Devlin Agamand - Random Say OOC'),
(165704,0,0,0,0,0,0,0,0,0,0,0,571,572,573,0,0,0,0,0,0,'Devlin Agamand - Random Say OOC'),
(194601,0,0,0,0,0,0,0,0,0,0,0,427,0,0,0,0,0,0,0,0,'Lillith Nefara - Say on Aggro'),
(230701,0,0,0,0,0,0,0,0,0,0,0,583,584,585,586,0,0,0,0,0,'Caretaker Caice - Random Say OOC');
INSERT INTO `creature_ai_events` (`id`,`creature_id`,`condition_id`,`event_type`,`event_inverse_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action1_script`,`action2_script`,`action3_script`,`comment`) VALUES
(165703,1657,0,1,0,100,3,180000,300000,180000,300000,165703,165704,0,'Devlin Agamand - Random Say OOC'),
(194601,1946,0,4,0,100,0,0,0,0,0,194601,0,0,'Lillith Nefara - Say on Aggro'),
(230701,2307,0,1,0,100,1,180000,300000,180000,300000,230701,0,0,'Caretaker Caice - Random Say OOC');
UPDATE `creature_template` SET `ai_name`='EventAI' WHERE `entry`=1946; -- Lillith Nefara (ours: '' '' 0)
UPDATE `creature_template` SET `ai_name`='EventAI' WHERE `entry`=2307; -- Caretaker Caice (ours: '' '' 0)

-- VMaNGOS ties fleeing and stepping back to the polymorph quest, too; they belong to every fight.
UPDATE `creature_ai_events` SET `condition_id`=0 WHERE `id` IN (619305, 619505, 619506, 788605);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
