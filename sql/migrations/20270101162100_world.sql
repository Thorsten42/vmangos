DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101162100');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101162100');
-- Add your query below.

-- turtle-dump: on top
-- Head Rush counts for Noxious Assault too.
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 0x8000000000 WHERE `entry` = 28812;
UPDATE `spell_proc_event` SET `SpellFamilyMask0` = `SpellFamilyMask0` | 0x8000000000 WHERE `entry` = 28812;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
