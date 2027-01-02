DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101162000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101162000');
-- Add your query below.

-- turtle-dump: on top
-- Nightblade's gift is for Surprise Attack, Mark for Death and Noxious Assault too, and Noxious Assault can bring it.
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 0x8A00000000 WHERE `entry` = 52563;
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 0x8000000000 WHERE `entry` = 52564;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
