DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101155300');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101155300');
-- Add your query below.

-- turtle-dump: on top
-- Pestilence: from Mind Blast and Mind Flay only.
REPLACE INTO `spell_proc_event` (`entry`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`) VALUES (51795, 6, 0x802000, 0x802000, 0x802000);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
