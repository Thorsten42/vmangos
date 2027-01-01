DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101145500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101145500');
-- Add your query below.

-- turtle-dump: on top
-- Shaman: Totem of Eruption and the set Earthshatterer's Garb name Molten Blast, not Flame Shock (bit 28).
UPDATE `spell_template` SET `effectItemType1` = 562949953421312 WHERE `entry` IN (46110, 46113) AND `effectItemType1` = 562950221856768;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
