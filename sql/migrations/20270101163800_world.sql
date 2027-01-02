DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101163800');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101163800');
-- Add your query below.

-- turtle-dump: on top
-- Improved Arcane Rupture (52588): "all Arcane spells that deal damage", so Arcane Surge (bit 32) too, damage and cost
UPDATE `spell_template` SET `effectItemType1`=`effectItemType1` | 0x100000000, `effectItemType2`=`effectItemType2` | 0x100000000 WHERE `entry`=52588;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
