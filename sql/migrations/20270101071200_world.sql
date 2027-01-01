DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101071200');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101071200');
-- Add your query below.

-- turtle-dump: on top
-- Five profession trainers were class trainers (type 0) for no class, so they taught nobody. Type 2 teaches professions.
UPDATE `creature_template` SET `trainer_type` = 2 WHERE `trainer_type` = 0 AND `trainer_class` = 0 AND `entry` IN (
61277,  -- Todd Bolder, Blacksmithing
61438,  -- Cassie Copperlight, Engineering
62859,  -- F'eesh, Fishing
62861,  -- Cook Rem'sai, Cooking
62864); -- Master Craftsman T'kalpa, Leatherworking
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
