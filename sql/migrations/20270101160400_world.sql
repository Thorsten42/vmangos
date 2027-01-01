DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101160400');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101160400');
-- Add your query below.

-- turtle-dump: on top
-- Libram of Virtue: only Holy Light readies the smite, only Holy Strike uses it up.
DELETE FROM `spell_proc_event` WHERE `entry` IN (41823, 41824);
INSERT INTO `spell_proc_event` (`entry`, `SpellFamilyName`, `SpellFamilyMask0`) VALUES
(41823, 10, 0x100000000),
(41824, 10, 0x80000000);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
