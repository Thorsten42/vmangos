DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261228010000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261228010000');
-- Add your query below.


-- turtle-dump: on top
-- Tower of Karazhan (map 814): three abilities that only a third combat log of the original raid
-- shows, each cast once in three runs. First times from the log, repeats estimated.

-- Warbringer Overseer: Devastating Stomp.
UPDATE `creature_spells` SET `spellId_3` = 58012, `probability_3` = 100, `castTarget_3` = 0, `delayInitialMin_3` = 14, `delayInitialMax_3` = 15, `delayRepeatMin_3` = 25, `delayRepeatMax_3` = 35 WHERE `entry` = 620190;

-- Desolate Invader: Cleave.
UPDATE `creature_spells` SET `spellId_2` = 15284, `probability_2` = 100, `castTarget_2` = 1, `delayInitialMin_2` = 2, `delayInitialMax_2` = 8, `delayRepeatMin_2` = 10, `delayRepeatMax_2` = 15 WHERE `entry` = 626040;

-- Desolate Destroyer: Pierce Armor.
DELETE FROM `creature_spells` WHERE `entry` = 626050;
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES
(626050, 'Upper Karazhan Halls - Desolate Destroyer', 6016, 100, 1, 1, 5, 15, 20);
UPDATE `creature_template` SET `spell_list_id` = 626050 WHERE `entry` = 62605;


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
