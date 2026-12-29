DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261229050000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261229050000');
-- Add your query below.


-- turtle-dump: on top
-- Timbermaw Hold: the full health for 20 players of six creatures, as the original realm shows it.
UPDATE `creature_template` SET `health_multiplier` = 295.013 WHERE `entry` = 62938; -- Archdruid Kronn: 982688 (982689 there, six digits are read)
UPDATE `creature_template` SET `health_multiplier` = 466.057040 WHERE `entry` = 62941; -- Chieftain Partath: 1552436
UPDATE `creature_template` SET `health_multiplier` = 21.483639 WHERE `entry` = 51608; -- Tremor of Ormanos: 71562
UPDATE `creature_template` SET `health_multiplier` = 1.983142 WHERE `entry` = 57648; -- Xavian Image: 6235
UPDATE `creature_template` SET `health_multiplier` = 1.037025 WHERE `entry` = 2141; -- Corrupted Globule: 3165
UPDATE `creature_template` SET `health_multiplier` = 1.068480 WHERE `entry` = 29483; -- Totem of Corruption: 3261

-- Tower of Karazhan: a Manascale Suppressor who lives long enough begins his crystal after 19 to 21 seconds in three recordings.
UPDATE `creature_spells` SET `delayInitialMin_3` = 19, `delayInitialMax_3` = 24 WHERE `entry` = 619430 AND `spellId_3` = 52385;

-- Tower of Karazhan: abilities the fourth recording shows on enemies that live longer than usual. Cast once there, so the repeat
-- is estimated: Shield Bash, Howl of Terror, Fear, Berserker Charge, Vampiric Leech, Claw of Shadow, Manabolt, Manascale Eruption,
-- and Rage of Outland.
DELETE FROM `creature_spells` WHERE `entry` IN (490120, 490130, 490140, 619320, 620200, 620220, 626060, 933360);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `castTarget_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `castTarget_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`) VALUES (490120, 'Upper Karazhan Halls - Broken Rook', 11972, 1, 7, 9, 10, 14, 17928, 0, 12, 14, 25, 35);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `castTarget_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES (490130, 'Upper Karazhan Halls - Decaying Bishop', 26580, 0, 5, 8, 20, 30);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `castTarget_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `castTarget_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`) VALUES (490140, 'Upper Karazhan Halls - Malfunctioning Knight', 19983, 1, 4, 7, 8, 10, 22886, 4, 12, 15, 20, 25);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `castTarget_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES (619320, 'Upper Karazhan Halls - Vampiric Gloomwing', 57636, 1, 13, 15, 20, 25);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `castTarget_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES (620200, 'Upper Karazhan Halls - Outcast Souleater', 58023, 4, 19, 20, 28, 29);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `castTarget_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `castTarget_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`) VALUES (620220, 'Upper Karazhan Halls - Draenei Worshipper', 58020, 4, 10, 11, 20, 25, 58016, 0, 15, 18, 17, 24);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `castTarget_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `castTarget_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`) VALUES (626060, 'Upper Karazhan Halls - Ima''ghaol, Herald of Desolation', 26143, 4, 4, 5, 12, 13, 28413, 0, 11, 12, 11, 14);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `castTarget_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES (933360, 'Upper Karazhan Halls - Hellfire Doomguard', 51904, 0, 9, 11, 15, 20);
UPDATE `creature_template` SET `spell_list_id` = `entry` * 10 WHERE `entry` IN (49012, 49013, 49014, 61932, 62020, 62022, 62606, 93336);
UPDATE `creature_spells` SET `spellId_3` = 52392, `probability_3` = 100, `castTarget_3` = 1, `delayInitialMin_3` = 1, `delayInitialMax_3` = 5, `delayRepeatMin_3` = 10, `delayRepeatMax_3` = 15, `spellId_4` = 52382, `probability_4` = 100, `castTarget_4` = 0, `delayInitialMin_4` = 16, `delayInitialMax_4` = 18, `delayRepeatMin_4` = 20, `delayRepeatMax_4` = 30 WHERE `entry` = 599890;
UPDATE `creature_spells` SET `spellId_2` = 57640, `probability_2` = 100, `castTarget_2` = 4, `delayInitialMin_2` = 11, `delayInitialMax_2` = 17, `delayRepeatMin_2` = 20, `delayRepeatMax_2` = 25 WHERE `entry` = 619370;
UPDATE `creature_spells` SET `spellId_2` = 52381, `probability_2` = 100, `castTarget_2` = 0, `delayInitialMin_2` = 14, `delayInitialMax_2` = 23, `delayRepeatMin_2` = 26, `delayRepeatMax_2` = 27, `spellId_3` = 52388, `probability_3` = 100, `castTarget_3` = 4, `delayInitialMin_3` = 40, `delayInitialMax_3` = 46, `delayRepeatMin_3` = 20, `delayRepeatMax_3` = 21 WHERE `entry` = 619400;
UPDATE `creature_spells` SET `spellId_5` = 52379, `probability_5` = 100, `castTarget_5` = 0, `delayInitialMin_5` = 23, `delayInitialMax_5` = 33, `delayRepeatMin_5` = 29, `delayRepeatMax_5` = 40 WHERE `entry` = 619420;
UPDATE `creature_spells` SET `spellId_3` = 28412, `probability_3` = 100, `castTarget_3` = 1, `delayInitialMin_3` = 3, `delayInitialMax_3` = 10, `delayRepeatMin_3` = 6, `delayRepeatMax_3` = 12 WHERE `entry` = 626040;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
