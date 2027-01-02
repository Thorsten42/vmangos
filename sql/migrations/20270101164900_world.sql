DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101164900');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101164900');
-- Add your query below.

-- turtle-dump: on top
-- Improved Presence of Mind (52566): free spells when Presence of Mind was used
UPDATE `spell_template` SET `script_name`='spell_mage_presence_of_mind' WHERE `entry`=12043;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
