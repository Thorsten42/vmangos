DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101163600');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101163600');
-- Add your query below.

-- turtle-dump: on top
-- Shield Wall and Recklessness: the Brotherhood set's gift to the group ends with them
UPDATE `spell_template` SET `script_name`='spell_warrior_brotherhood_gift' WHERE `entry` IN (871, 1719);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
