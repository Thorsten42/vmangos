DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101071100');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101071100');
-- Add your query below.

-- turtle-dump: on top
-- Supplies for Survival that five vendors sell in the original: Woodcutting Axe (36700), Whittle (42004), Remedy Herbs (42005)
-- and Springy Rope (42006).
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `itemflags`, `condition_id`) VALUES
(50070, 100, 36700, 0, 0, 0, 0), -- Rufus Hardwick
(50070, 101, 42004, 0, 0, 0, 0),
(50070, 102, 42005, 0, 0, 0, 0),
(50070, 103, 42006, 0, 0, 0, 0),
(60965, 100, 42005, 0, 0, 0, 0), -- Shali Nosewrench
(60965, 101, 42006, 0, 0, 0, 0),
(61721, 100, 42005, 0, 0, 0, 0), -- Daxx Rightblast
(91216, 100, 36700, 0, 0, 0, 0), -- Wuzgut
(91882, 100, 42005, 0, 0, 0, 0), -- Dudley
(91882, 101, 42006, 0, 0, 0, 0);
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
