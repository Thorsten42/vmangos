DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101154900');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101154900');
-- Add your query below.

-- turtle-dump: on top
-- Totem of the Rotten Roots: only Earth Shock, not every harmful spell.
REPLACE INTO `spell_proc_event` (`entry`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`) VALUES (44079, 11, 0x100000, 0x100000, 0x100000);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
