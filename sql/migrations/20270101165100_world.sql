DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101165100');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101165100');
-- Add your query below.

-- turtle-dump: on top
-- Enigma Regalia (26127): Blizzard has a 30% chance to be uninterruptible
UPDATE `spell_template` SET `script_name`='spell_mage_blizzard' WHERE `entry` IN (10, 6141, 8427, 10185, 10186, 10187);
UPDATE `spell_template` SET `script_name`='spell_mage_enigma_blizzard_bonus' WHERE `entry`=26127;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
