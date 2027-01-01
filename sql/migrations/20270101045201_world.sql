DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101045201');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101045201');
-- Add your query below.

-- turtle-dump: on top
-- Baxxil (91297), quest 55048 "WANTED: Hole Escapee": "Time to die" killed the player who chose it, and Baxxil lived.
-- Command 48 (deal damage) hurts the target of the script. A gossip script runs from the creature to the player,
-- so the hit needs SF_GENERAL_TARGET_SELF (4).
UPDATE `gossip_scripts` SET `data_flags` = `data_flags` | 4 WHERE `id` = 6003702 AND `command` = 48 AND `datalong` = 100;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
