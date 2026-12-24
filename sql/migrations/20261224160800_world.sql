DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224160800');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224160800');
-- Add your query below.


-- turtle-dump: converter
-- VMaNGOS inserted a movement type at 3, so moving to a point became type 9.
-- The conversion shifted the types in scripts but not in the AI events that
-- wait for a creature to reach a point: these 18 kept 8, which is a flight
-- path now, and never fired.
UPDATE `creature_ai_events` SET `event_param1` = 9 WHERE `event_type` = 29 AND `event_param1` = 8;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
