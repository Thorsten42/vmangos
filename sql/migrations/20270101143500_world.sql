DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101143500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101143500');
-- Add your query below.

-- turtle-dump: on top
-- Idol of the Moonfang: twice as much for a critical strike.
UPDATE `spell_template` SET `script_name`='spell_druid_idol_of_the_moonfang' WHERE `entry`=36576;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
