DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101161600');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101161600');
-- Add your query below.

-- turtle-dump: on top
-- Envenom and Shadow of Death are finishing moves for Ruthlessness too.
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 0x5000000000 WHERE `entry` IN (14156, 14160, 14161);
UPDATE `spell_proc_event` SET `SpellFamilyMask0` = `SpellFamilyMask0` | 0x5000000000, `SpellFamilyMask1` = `SpellFamilyMask1` | 0x5000000000, `SpellFamilyMask2` = `SpellFamilyMask2` | 0x5000000000 WHERE `entry` = 14156;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
