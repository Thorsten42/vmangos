DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101072000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101072000');
-- Add your query below.

-- turtle-dump: on top
-- Ranks that were not linked: trainers sold every rank without the one before it, and Earthquake's rank 2 and 3 without the talent.
DELETE FROM `spell_chain` WHERE `spell_id` IN (36916, 36917, 36918, 36919, 36920, 36921, 45525, 51525, 51526, 48306, 48307, 48308, 51933, 51934, 51935, 51936, 51743);
INSERT INTO `spell_chain` (`spell_id`, `prev_spell`, `first_spell`, `rank`, `req_spell`, `build_min`, `build_max`) VALUES
-- Molten Blast
(36916, 0, 36916, 1, 0, 0, 5875),
(36917, 36916, 36916, 2, 0, 0, 5875),
(36918, 36917, 36916, 3, 0, 0, 5875),
(36919, 36918, 36916, 4, 0, 0, 5875),
(36920, 36919, 36916, 5, 0, 0, 5875),
(36921, 36920, 36916, 6, 0, 0, 5875),
-- Earth Shield
(45525, 0, 45525, 1, 0, 0, 5875),
(51525, 45525, 45525, 2, 0, 0, 5875),
(51526, 51525, 45525, 3, 0, 0, 5875),
-- Earthquake
(48306, 0, 48306, 1, 0, 0, 5875),
(48307, 48306, 48306, 2, 0, 0, 5875),
(48308, 48307, 48306, 3, 0, 0, 5875),
-- Arcane Surge
(51933, 0, 51933, 1, 0, 0, 5875),
(51934, 51933, 51933, 2, 0, 0, 5875),
(51935, 51934, 51933, 3, 0, 0, 5875),
(51936, 51935, 51933, 4, 0, 0, 5875),
-- Flash of Light
(51743, 19943, 19750, 7, 0, 0, 5875);
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
