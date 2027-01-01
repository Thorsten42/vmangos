DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101063500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101063500');
-- Add your query below.

-- turtle-dump: on top
-- The Great Iqa'quluk (41983) asks for Iqa'quluk the Moonfish, and nothing gave it. The original's fish bites in the North
-- Sea (area 5027) at night (18:00 to 6:00, condition 153) for players on the quest, one catch in five.
INSERT INTO `fishing_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max`) VALUES
(5027, 42271, -20, 0, 1, 1, 153, 0, 10);
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
