DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101160500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101160500');
-- Add your query below.

-- turtle-dump: on top
-- Libram of the Farraki Zealot: the healing ground comes with Consecration, and with nothing else.
DELETE FROM `spell_proc_event` WHERE `entry` = 52429;
INSERT INTO `spell_proc_event` (`entry`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `procEx`) VALUES
(52429, 10, 32, 32, 524288);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
