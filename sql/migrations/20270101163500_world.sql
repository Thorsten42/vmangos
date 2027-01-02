DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101163500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101163500');
-- Add your query below.

-- turtle-dump: on top
-- Increased Pet Damage +4% is an aura, no healthstone.
UPDATE `spell_template` SET `script_name` = '' WHERE `entry` = 27230;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
