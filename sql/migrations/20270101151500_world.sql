DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101151500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101151500');
-- Add your query below.

-- turtle-dump: on top
-- Shaman: Ethereal Form takes 30% off all physical damage (aura 87, school mask 1) instead of adding 30% to melee damage (aura 126).
UPDATE `spell_template` SET `effectApplyAuraName1` = 87, `effectBasePoints1` = -31 WHERE `entry` = 45502 AND `effectBasePoints1` = 29;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
