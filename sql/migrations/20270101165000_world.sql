DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101165000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101165000');
-- Add your query below.

-- turtle-dump: on top
-- Crystal Infusion (52690): comes with a mana gem
UPDATE `spell_template` SET `script_name`='spell_mage_mana_gem' WHERE `entry` IN (5405, 10052, 10057, 10058);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
