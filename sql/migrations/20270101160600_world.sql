DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101160600');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101160600');
-- Add your query below.

-- turtle-dump: on top
-- Lionheart Armor: 10% more healing from Holy Strike (Mending Light), not 10% more damage.
UPDATE `spell_template` SET `effectItemType1` = 0x2000000000 WHERE `entry` = 46000 AND `effectItemType1` = 0x100000000;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
