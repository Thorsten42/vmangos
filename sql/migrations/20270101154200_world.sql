DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101154200');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101154200');
-- Add your query below.

-- turtle-dump: on top
-- Flametongue Totem's own attack: the same share of spell power as the weapon's.
UPDATE `spell_template` SET `effectBonusCoefficient1`=0.1 WHERE `entry`=52373;

-- Elemental Weapons: only the weapon's Flametongue gives Enkindled Flames.
UPDATE `spell_template` SET `effectItemType2`=0x40000000000000 WHERE `entry` IN (16266, 29079, 29080);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
