DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101164500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101164500');
-- Add your query below.

-- turtle-dump: on top
-- Flickering Light (52886): "your instant Smite casts", which only the cast itself knows, so no trigger of its own
UPDATE `spell_template` SET `procFlags`=0 WHERE `entry`=52886;
UPDATE `spell_template` SET `script_name`='spell_priest_smite' WHERE `entry` IN (585, 591, 598, 984, 1004, 6060, 10933, 10934, 45968);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
