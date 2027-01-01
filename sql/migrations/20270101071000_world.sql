DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101071000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101071000');
-- Add your query below.

-- turtle-dump: on top
-- Master Craftsman T'kalpa (62864) lacked the three Hydracoil patterns, which nobody else teaches, and had an empty shop.
-- Skill, level and price as in the original data.
INSERT INTO `npc_trainer` (`entry`, `spell`, `spellcost`, `reqskill`, `reqskillvalue`, `reqlevel`, `build_min`, `build_max`) VALUES
(62864, 36754, 25000, 165, 280, 50, 0, 5875), -- Hydracoil Trousers
(62864, 36756, 15000, 165, 265, 50, 0, 5875), -- Hydracoil Gauntlets
(62864, 36758, 20000, 165, 275, 50, 0, 5875); -- Hydracoil Spaulders
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `itemflags`, `condition_id`) VALUES
(62864, 0, 2320, 0, 0, 0, 0),
(62864, 1, 2321, 0, 0, 0, 0),
(62864, 2, 2325, 0, 0, 0, 0),
(62864, 3, 2604, 0, 0, 0, 0),
(62864, 4, 2605, 0, 0, 0, 0),
(62864, 5, 4289, 0, 0, 0, 0),
(62864, 6, 4291, 0, 0, 0, 0),
(62864, 7, 4340, 0, 0, 0, 0),
(62864, 8, 4341, 0, 0, 0, 0),
(62864, 9, 4342, 0, 0, 0, 0),
(62864, 10, 6260, 0, 0, 0, 0),
(62864, 11, 6261, 0, 0, 0, 0),
(62864, 12, 7005, 0, 0, 0, 0),
(62864, 13, 8343, 0, 0, 0, 0),
(62864, 14, 10290, 0, 0, 0, 0),
(62864, 15, 14341, 0, 0, 0, 0),
(62864, 16, 15725, 0, 0, 0, 0),
(62864, 17, 15741, 0, 0, 0, 0),
(62864, 18, 50231, 0, 0, 0, 0);
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
