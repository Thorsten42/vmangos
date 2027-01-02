DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101161900');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101161900');
-- Add your query below.

-- turtle-dump: on top
-- Seal Fate counts for Surprise Attack, Mark for Death and Noxious Assault too.
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 0x8A00000000 WHERE `entry` IN (14186, 14190, 14193, 14194, 14195);
UPDATE `spell_proc_event` SET `SpellFamilyMask0` = `SpellFamilyMask0` | 0x8A00000000 WHERE `entry` = 14186;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
