DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101150000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101150000');
-- Add your query below.

-- turtle-dump: on top
-- Shaman: Elemental Focus triggers from critical strikes that deal damage (melee, ranged, harmful spells and abilities), not from heals.
UPDATE `spell_proc_event` SET `procFlags` = 69972 WHERE `entry` = 45541 AND `procFlags` = 0;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
