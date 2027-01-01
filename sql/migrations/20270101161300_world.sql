DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101161300');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101161300');
-- Add your query below.

-- turtle-dump: on top
-- Daybreak: critical heals of Holy Strike (Mending Light) give it too, next to Holy Light, Flash of Light and Holy Shock.
REPLACE INTO `spell_proc_event` (`entry`, `SpellFamilyName`, `SpellFamilyMask0`, `procEx`) VALUES (51323, 10, 0x20C0202000, 2);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
