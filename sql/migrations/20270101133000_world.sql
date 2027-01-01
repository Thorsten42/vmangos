DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101133000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101133000');
-- Add your query below.

-- turtle-dump: on top
-- Equilibrium (druid set bonus): only the damage of Moonfire and Insect Swarm triggers it.
DELETE FROM `spell_proc_event` WHERE `entry`=52335;
INSERT INTO `spell_proc_event` (`entry`, `SpellFamilyName`, `SpellFamilyMask0`, `procFlags`, `procEx`, `Cooldown`, `build_min`, `build_max`) VALUES
(52335, 7, 0x0000200002, 0, 0, 0, 0, 5875);

-- Improved Attacks (druid set bonus): 15 points more critical strike chance, not 15% of the chance.
UPDATE `spell_template` SET `effectApplyAuraName2`=107 WHERE `entry`=52359 AND `effectApplyAuraName2`=108;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
