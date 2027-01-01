DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101144500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101144500');
-- Add your query below.

-- turtle-dump: on top
-- Cenarion Harness: spell_druid_ferocious_bite rolls the frenzy, the aura itself would do it for Rip as well.
UPDATE `spell_template` SET `effectApplyAuraName1`=4 WHERE `entry`=52352 AND `effectApplyAuraName1`=109;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
