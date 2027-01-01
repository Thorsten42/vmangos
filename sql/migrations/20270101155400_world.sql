DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101155400');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101155400');
-- Add your query below.

-- turtle-dump: on top
-- Blessed Wildfire of Chastise: not from Dispel Magic, Abolish Disease and others that share a bit with it.
UPDATE `spell_proc_event` SET `SpellFamilyMask0`=0x200000000 WHERE `entry`=52940;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
