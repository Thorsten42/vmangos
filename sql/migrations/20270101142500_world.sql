DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101142500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101142500');
-- Add your query below.

-- turtle-dump: on top
-- Owlkin Frenzy: once every 30, 25 and 20 seconds (ranks 1, 2 and 3), not every 20 with each rank.
DELETE FROM `spell_proc_event` WHERE `entry` IN (45734, 51426, 51427);
INSERT INTO `spell_proc_event` (`entry`, `Cooldown`, `build_min`, `build_max`) VALUES
(45734, 30000, 0, 5875),
(51426, 25000, 0, 5875),
(51427, 20000, 0, 5875);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
