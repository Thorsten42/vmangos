DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101144000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101144000');
-- Add your query below.

-- turtle-dump: on top
-- Idol of Propagation: the fungus bursts on its bearer, not on the druid.
UPDATE `spell_template` SET `script_name`='spell_druid_fungal_infection' WHERE `entry`=56539;
UPDATE `spell_template` SET `effectImplicitTargetA1`=6, `effectImplicitTargetA2`=6, `rangeIndex`=6 WHERE `entry`=56540;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
