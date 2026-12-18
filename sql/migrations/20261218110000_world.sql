DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261218110000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261218110000');
-- Add your query below.


-- turtle-dump: on top
-- (A fix of Turtle's data that TortoiseWoW's world does not have: the dump
-- keeps Tortoise's rows, and a realm applies this migration after it.)
--
-- Four stable masters of Turtle's new zones have no NPC flag at all, so a
-- hunter cannot open their stables (nor talk to them): Leander Hering
-- (Ambershire, Northwind), Farwyn Barleynight (Dun Kithas, Grim Reaches),
-- Badel Wildlance (Narvalis Point) and Hula Swiftmane (Moonhoof Village, both
-- Moonwhisper Coast). They get the stable master flag (8192) that every other
-- stable master of Turtle's has; none of them has a gossip menu.
UPDATE `creature_template` SET `npc_flags` = `npc_flags` | 8192
WHERE `entry` IN (62161, 62401, 62909, 63058);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
