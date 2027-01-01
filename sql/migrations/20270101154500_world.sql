DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101154500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101154500');
-- Add your query below.

-- turtle-dump: on top
-- Ascendance: purges crowd control (its second effect lists it) and nothing else.
UPDATE `spell_template` SET `effectApplyAuraName1`=4 WHERE `entry`=52962;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
