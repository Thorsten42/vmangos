DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224161400');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224161400');
-- Add your query below.


-- turtle-dump: on top
-- Abilities for 24 creatures TortoiseWoW added. Its creature_template names a
-- spell for each of them, but no spell list and no event makes them cast it, so
-- they only hit. They get the spell their template names, with the timers of a
-- comparable creature of the original game: the timers are estimates. Where the
-- template names a player's spell that needs a certain weapon or a combo
-- (Backstab, Cleave, Heroic Strike), they use the creatures' version of it.

INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`) VALUES
(190, 'Undermarket Mercenary', 8242, 100, 1, 0, 0, 0, 6, 10, 20, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(510, 'Frostmane Slave', 7159, 100, 1, 0, 0, 0, 3, 4, 2, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(1080, 'Frostmane Warrior', 11976, 100, 1, 0, 0, 0, 5, 10, 5, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(604320, 'Tide Lord Naszharr', 15663, 100, 1, 0, 0, 0, 4, 7, 9, 13, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(604330, 'Laszan', 25710, 100, 1, 0, 0, 0, 6, 8, 9, 13, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(604420, 'Bael Modan Golem', 56, 100, 1, 0, 0, 0, 5, 10, 60, 70, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(604680, 'Twisted Water Elemental', 25304, 100, 1, 0, 0, 0, 1, 5, 8, 13, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(606160, 'Citadel Preacher', 6064, 100, 17, 0, 0, 0, 0, 0, 13, 19, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(802590, 'Mist Fox', 16460, 100, 1, 0, 0, 32, 4, 9, 20, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(917660, 'Captain Barlgruf', 11975, 100, 0, 0, 0, 0, 9, 14, 14, 18, 8814, 100, 1, 0, 0, 0, 5, 9, 12, 15),
(917910, 'Heketh', 744, 100, 1, 0, 0, 0, 9, 20, 25, 26, 745, 100, 1, 0, 0, 0, 5, 8, 7, 16),
(918150, 'Hazzuri Stalker', 7159, 100, 1, 0, 0, 0, 5, 8, 6, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(918160, 'Hazzuri Headhunter', 8242, 100, 1, 0, 0, 0, 6, 10, 20, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(918240, 'Hazzuri Scavenger', 3604, 100, 1, 0, 0, 0, 6, 6, 20, 20, 17230, 100, 4, 0, 0, 32, 3, 5, 12, 18),
(918350, 'Deepsnap Viceclaw', 3604, 100, 1, 0, 0, 0, 6, 6, 20, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(918400, 'Deeptide Myrmidon', 11976, 100, 1, 0, 0, 0, 5, 7, 6, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(918410, 'Deeptide Siren', 11976, 100, 1, 0, 0, 0, 5, 7, 6, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(918420, 'Deeptide Tidehunter', 11976, 100, 1, 0, 0, 0, 5, 7, 6, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(918430, 'Deeptide Serpent Guard', 11976, 100, 1, 0, 0, 0, 5, 7, 6, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(918610, 'Wallowfin Shorerunner', 13443, 100, 1, 0, 0, 0, 8, 8, 20, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(919120, 'Possessed Axe', 28334, 100, 0, 0, 0, 0, 4, 4, 15, 15, 24408, 100, 1, 0, 0, 0, 0, 5, 5, 20),
(921570, 'Seer Jang\'zo', 10413, 100, 1, 0, 0, 0, 7, 7, 7, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(921620, 'Princess Shasza', 10605, 100, 1, 0, 0, 0, 5, 9, 6, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

UPDATE `creature_template` SET `spell_list_id` = `entry` * 10 WHERE `entry` IN (19, 51, 108, 60432, 60433, 60442, 60468, 60616, 80259, 91766, 91791, 91815, 91816, 91824, 91835, 91840, 91841, 91842, 91843, 91861, 91912, 92157, 92162);

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `command`, `datalong`, `datalong2`, `data_flags`, `comments`) VALUES
(9198701, 0, 15, 6268, 0, 4, 'Cragtusk Boar - Cast Rushing Charge');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `event_type`, `event_chance`, `event_flags`, `action1_script`, `comment`) VALUES
(9198701, 91987, 4, 30, 0, 9198701, 'Cragtusk Boar - Cast Rushing Charge on Aggro');
UPDATE `creature_template` SET `ai_name` = 'EventAI' WHERE `entry` = 91987;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
