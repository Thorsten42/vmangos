DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261231001500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261231001500');
-- Add your query below.

-- turtle-dump: on top
-- What the 1.18.1 abilities of the old raid bosses need

-- Molten Core: spell scripts
UPDATE `spell_template` SET `script_name`='spell_geddon_molten_ground' WHERE `entry`=44060;
UPDATE `spell_template` SET `script_name`='spell_ragnaros_elemental_fire' WHERE `entry`=20564;
UPDATE `spell_template` SET `script_name`='spell_ragnaros_elemental_fire_splash' WHERE `entry`=44058;

-- Firemaw: the jets cannot be selected or attacked
UPDATE `creature_template` SET `script_name`='npc_shadowflame_jet', `unit_flags`=`unit_flags`|33554434, `school_immune_mask`=127 WHERE `entry`=29476;

-- Ebonroc: nothing hurts the sparks
UPDATE `creature_template` SET `school_immune_mask`=127, `spell_list_id`=651510 WHERE `entry`=65151;

-- Razorgore: two more kinds of reinforcements
UPDATE `creature_template` SET `spell_list_id`=501420 WHERE `entry`=50142;
UPDATE `creature_template` SET `spell_list_id`=521530 WHERE `entry`=52153;

DELETE FROM `creature_spells` WHERE `entry` IN (501420, 521530, 651510);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES
(501420, 'Blackwing Lair - Blackwing Marksman', 41832, 100, 1, 8, 2, 2, 2, 2),
(521530, 'Blackwing Lair - Death Talon Scorcher', 41831, 100, 1, 8, 1, 2, 1, 2),
(651510, 'Blackwing Lair - Shadowflame Spark', 30207, 100, 1, 0, 3, 3, 3, 3);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
