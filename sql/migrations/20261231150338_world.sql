DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261231150338');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261231150338');
-- Add your query below.

-- turtle-dump: on top
-- Earthquake gains 60% of the caster's spell power, its splash and aftershock their 35% and 30% share of that.
UPDATE `spell_template` SET `effectBonusCoefficient1` = 0.6 WHERE `entry` IN (48306, 48307, 48308);
UPDATE `spell_template` SET `effectBonusCoefficient1` = 0.21 WHERE `entry` = 52878;
UPDATE `spell_template` SET `effectBonusCoefficient1` = 0.18 WHERE `entry` = 51489;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
