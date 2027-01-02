DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101163700');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101163700');
-- Add your query below.

-- turtle-dump: on top
-- Toxic Surge: at most once in its 2 seconds
UPDATE `spell_template` SET `script_name`='spell_rogue_toxic_surge' WHERE `entry`=58175;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
