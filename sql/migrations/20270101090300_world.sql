DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101090300');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101090300');
-- Add your query below.

-- turtle-dump: on top
-- Three innkeepers lacked the goods of Love is in the Air: Charlie the Cheerful, Alaenas and Innkeeper Faladora.
-- Condition 440: only while the festival runs, as at the 42 other innkeepers.
DELETE FROM `npc_vendor` WHERE `entry` IN (51590, 51593, 62924) AND `item` IN (21815, 21829, 21833);
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `itemflags`, `condition_id`) VALUES
(51590, 0, 21815, 0, 0, 0, 440),
(51590, 0, 21829, 0, 0, 0, 440),
(51590, 0, 21833, 0, 0, 0, 440),
(51593, 0, 21815, 0, 0, 0, 440),
(51593, 0, 21829, 0, 0, 0, 440),
(51593, 0, 21833, 0, 0, 0, 440),
(62924, 0, 21815, 0, 0, 0, 440),
(62924, 0, 21829, 0, 0, 0, 440),
(62924, 0, 21833, 0, 0, 0, 440);
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
