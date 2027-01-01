DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101160900');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101160900');
-- Add your query below.

-- turtle-dump: on top
-- Predator's Armor, 3 pieces: shorter cooldowns only. The second effect took 1000 off Wing Clip's damage.
UPDATE `spell_template` SET `effect2` = 0, `effectApplyAuraName2` = 0, `effectBasePoints2` = 0, `effectItemType2` = 0 WHERE `entry` = 24465;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
