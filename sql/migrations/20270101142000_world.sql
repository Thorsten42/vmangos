DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101142000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101142000');
-- Add your query below.

-- turtle-dump: on top
-- Omen of Clarity: Savage Bite is a melee attack too, its class bit was missing among the offensive spells.
UPDATE `spell_proc_event` SET `SpellFamilyMask0`=`SpellFamilyMask0` | 0x2000000000 WHERE `entry`=16864;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
