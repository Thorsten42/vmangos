DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101153500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101153500');
-- Add your query below.

-- turtle-dump: on top
-- Priest: Searing Light triggers from a critical Chastise too (class bit 33; a spell for friend and enemy counts as a helpful ability, 0x400).
UPDATE `spell_proc_event` SET `SpellFamilyMask0` = `SpellFamilyMask0` | 0x200000000, `procFlags` = `procFlags` | 0x400 WHERE `entry` = 51466 AND `SpellFamilyName` = 6;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
