DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101150500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101150500');
-- Add your query below.

-- turtle-dump: on top
-- Shaman: Elemental Devastation triggers from every melee critical strike, also from Stormstrike and Lightning Strike.
UPDATE `spell_proc_event` SET `SpellFamilyName` = 0, `SpellFamilyMask0` = 0 WHERE `entry` = 30160 AND `SpellFamilyMask0` = 2419064835;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
