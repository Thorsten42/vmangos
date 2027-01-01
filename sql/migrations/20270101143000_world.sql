DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101143000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101143000');
-- Add your query below.

-- turtle-dump: on top
-- Idol of Evergrowth: once for each Demoralizing Roar, no other spell triggers it. The damage is that of the Thorns, without spell power.
UPDATE `spell_template` SET `script_name`='spell_druid_idol_of_evergrowth' WHERE `entry`=52362;
UPDATE `spell_template` SET `effectBonusCoefficient1`=0 WHERE `entry`=52361;
DELETE FROM `spell_proc_event` WHERE `entry`=52362;
INSERT INTO `spell_proc_event` (`entry`, `SpellFamilyName`, `SpellFamilyMask0`, `procEx`, `build_min`, `build_max`) VALUES
(52362, 7, 0x8, 524288, 0, 5875);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
