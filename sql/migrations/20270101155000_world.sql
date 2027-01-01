DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101155000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101155000');
-- Add your query below.

-- turtle-dump: on top
-- Mage talents and set bonuses for Arcane spells: Arcane Surge and Arcane Rupture too.
UPDATE `spell_template` SET `effectItemType1`=`effectItemType1` | 0x300000000 WHERE `entry` IN (45403, 45404, 51262, 51987, 51988, 51989, 51990, 52568, 52570, 52580, 52589, 52590);
UPDATE `spell_proc_event` SET `SpellFamilyMask0`=`SpellFamilyMask0` | 0x300000000 WHERE `entry`=15058;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
