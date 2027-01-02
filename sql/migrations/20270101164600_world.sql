DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101164600');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101164600');
-- Add your query below.

-- turtle-dump: on top
-- Burning Zeal (52981): Holy Fire turns the priest's own Shadow Word: Pain into it
UPDATE `spell_template` SET `script_name`='spell_priest_burning_zeal' WHERE `entry`=52981;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
