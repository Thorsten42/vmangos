DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101160100');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101160100');
-- Add your query below.

-- turtle-dump: on top
-- Aquadynamic Fish Attractor (8089): the row still holds the 5 minutes of 1.12, the 1.18.1 client has 10 minutes
DELETE FROM `spell_effect_mod` WHERE `Id`=8089 AND `EffectIndex`=0;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
