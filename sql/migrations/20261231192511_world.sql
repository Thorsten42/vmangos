DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261231192511');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261231192511');
-- Add your query below.

-- turtle-dump: on top
-- Fade did nothing: its effects need a script.
UPDATE `spell_template` SET `script_name` = 'spell_priest_fade' WHERE `entry` IN (586, 9578, 9579, 9592, 10941, 10942) AND `script_name` = '';

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
