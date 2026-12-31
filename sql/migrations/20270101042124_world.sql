DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101042124');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101042124');
-- Add your query below.

-- turtle-dump: on top
-- Stag's Edict asks for direct spell damage, the cast of Corruption also gave it.
UPDATE `spell_template` SET `script_name` = 'spell_item_stags_edict' WHERE `entry` = 58165;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
