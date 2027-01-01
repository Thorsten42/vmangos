DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101155900');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101155900');
-- Add your query below.

-- turtle-dump: on top
-- The Earthshatterer (shaman, 4 pieces): cheaper totems, Mana Spring Totem too.
UPDATE `spell_template` SET `effectItemType1`=`effectItemType1` | 0x8000000000 WHERE `entry`=28818;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
