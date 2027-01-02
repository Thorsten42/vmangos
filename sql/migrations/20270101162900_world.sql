DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101162900');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101162900');
-- Add your query below.

-- turtle-dump: on top
-- Improved Shield Slam counts for Shield Slam only, not for Mortal Strike and Bloodthirst.
UPDATE `spell_template` SET `effectItemType1` = 0x100000000 WHERE `entry` IN (51598, 51599);
UPDATE `spell_proc_event` SET `SpellFamilyMask1` = 0x100000000 WHERE `entry` = 51598;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
