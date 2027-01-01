DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101073000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101073000');
-- Add your query below.

-- turtle-dump: on top
-- Eight objects of the Grim Reaches were on Dragonmaw Retreat's map (816), where there is no ground at their place. On the map of
-- the Eastern Kingdoms each of them stands on the floor.
UPDATE `gameobject` SET `map` = 0 WHERE `map` = 816 AND `guid` IN (
5021153, -- Ghost Gate at the back entrance
5025073, -- Campfire
5026094, -- Ancient Wildhammer Tome, starts quest 41893
5027775, -- Simple Wood Tree
5027776,
5027777,
5027779,
5027945);
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
