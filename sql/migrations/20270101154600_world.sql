DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101154600');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101154600');
-- Add your query below.

-- turtle-dump: on top
-- Omen of Clarity: a fixed chance of 10% for every hit and offensive spell, not 4 per minute by weapon speed. Savage Bite doesn't trigger it.
UPDATE `spell_proc_event` SET `ppmRate`=0, `CustomChance`=10, `SpellFamilyMask0`=`SpellFamilyMask0` & ~0x2000000000 WHERE `entry`=16864;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
