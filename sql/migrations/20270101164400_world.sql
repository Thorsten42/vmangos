DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101164400');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101164400');
-- Add your query below.

-- turtle-dump: on top
-- Blessed Wildfire: the bonuses of Power Word: Shield (52941) and Chastise (52940) give their number of stacks
UPDATE `spell_template` SET `script_name`='spell_priest_blessed_wildfire_shield' WHERE `entry`=52941;
UPDATE `spell_template` SET `script_name`='spell_priest_blessed_wildfire_chastise' WHERE `entry`=52940;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
