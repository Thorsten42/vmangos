DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101155800');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101155800');
-- Add your query below.

-- turtle-dump: on top
-- Shaman: bonuses for instant cast spells also for those whose class bit is above 32: Cure Poison and Cure Disease, Mana Spring Totem,
-- Earth Shield, Stormstrike, Lightning Strike, Water Shield, Spirit Link and Purge.
UPDATE `spell_template` SET `effectItemType1`=`effectItemType1` | 0xCF8800000000 WHERE `entry` IN (51837, 51885);
UPDATE `spell_template` SET `effectItemType3`=`effectItemType3` | 0xCF8800000000 WHERE `entry` IN (29082, 29084, 29086, 29087, 29088);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
