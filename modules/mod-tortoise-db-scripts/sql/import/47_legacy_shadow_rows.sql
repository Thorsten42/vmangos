-- 47: EventAI rows for upstream C++ classes the module drops (TortoiseDbScripts.DropLegacyScripts), so the TW generic scripts run.
-- Guardian of Icecrown (16441, upstream class mob_guardian_icecrownAI, Blood Tap every 15 s): Blood Tap every 18 s in combat
-- (script 5330381), the Shackle Undead ranks counted on the hit one (script 5330384).
-- `mcm_drop_legacy_script` names the upstream script classes the module frees at start-up (creature template -> no script, EventAI).
CREATE TABLE IF NOT EXISTS `mcm_drop_legacy_script` (`script_name` varchar(64) NOT NULL, `comment` varchar(255) NOT NULL DEFAULT '', PRIMARY KEY (`script_name`)) ENGINE=InnoDB DEFAULT CHARSET=utf8;
REPLACE INTO `mcm_drop_legacy_script` (`script_name`,`comment`) VALUES ('mob_guardian_icecrownAI','upstream Blood Tap every 15 s; TW 18 s, rows 5330381/5330384');
DELETE FROM `creature_ai_events` WHERE `id` IN (5330391, 5330392, 5330393, 5330394, 5330395, 5330396);
INSERT INTO `creature_ai_events` (`id`,`creature_id`,`condition_id`,`event_type`,`event_inverse_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action1_script`,`action2_script`,`action3_script`,`comment`) VALUES
(5330391,16441,0,0,0,100,129,18000,18000,18000,18000,5330381,0,0,'Guardian of Icecrown - Blood Tap every 18 s'),
(5330392,16441,0,8,0,100,1,9484,127,0,0,5339901,0,0,'Guardian of Icecrown - hit by Shackle Undead 9484: the shackled counted'),
(5330393,16441,0,8,0,100,1,9485,127,0,0,5339901,0,0,'Guardian of Icecrown - hit by Shackle Undead 9485: the shackled counted'),
(5330394,16441,0,8,0,100,1,10955,127,0,0,5339901,0,0,'Guardian of Icecrown - hit by Shackle Undead 10955: the shackled counted'),
(5330395,16441,0,21,0,100,0,0,0,0,0,5339902,0,0,'Guardian of Icecrown - home after an evade: gone'),
(5330396,16441,533943,10,0,100,1,1,20,1000,1000,5339903,0,0,'Guardian of Icecrown - a player within 20 yd in sight, at any height: the fight');
-- EventAI actions are read from creature_ai_scripts (the core's CreatureEventAI loader), not generic_scripts.
DELETE FROM `generic_scripts` WHERE `id` IN (5339901, 5339902);
DELETE FROM `creature_ai_scripts` WHERE `id` IN (5330381, 5339901, 5339902, 5339903);
INSERT INTO `creature_ai_scripts` (`id`,`delay`,`priority`,`command`,`datalong`,`datalong2`,`datalong3`,`datalong4`,`data_flags`,`dataint`,`comments`) VALUES
(5330381,0,0,74,28470,0,0,0,20,0,'Guardian of Icecrown - Blood Tap'),
(5339901,0,0,114,0,0,0,0,20,0,'Guardian of Icecrown - none counted yet'),
(5339901,0,1,68,5330382,2,16441,130,20,533736,'Guardian of Icecrown - each shackled one within 130 yd counted on this one'),
(5339901,0,2,39,5330384,0,0,0,20,100,'Guardian of Icecrown - more than three: all dispelled'),
(5339902,0,0,18,0,0,0,0,20,0,'Guardian of Icecrown - gone'),
(5339903,0,0,26,0,0,0,0,16,0,'Guardian of Icecrown - at the player seen');
