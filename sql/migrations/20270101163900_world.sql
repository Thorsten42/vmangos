DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101163900');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101163900');
-- Add your query below.

-- turtle-dump: on top
-- Totem of Flowing Water (41111): the gift follows the water totem that stands, the one of Mana Spring pays out
UPDATE `spell_template` SET `script_name`='spell_shaman_flowing_water' WHERE `entry`=41111;
UPDATE `spell_template` SET `script_name`='spell_shaman_flowing_water_mana_spring' WHERE `entry`=41107;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
