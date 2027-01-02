DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101164300');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101164300');
-- Add your query below.

-- turtle-dump: on top
-- Stormhowl Garb (51891): Elemental Mastery gives Stormwolf's Cunning, critical Nature spells refresh it
UPDATE `spell_template` SET `script_name`='spell_shaman_elemental_mastery' WHERE `entry`=16166;
UPDATE `spell_template` SET `script_name`='spell_shaman_stormwolfs_cunning' WHERE `entry`=51890;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
