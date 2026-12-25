DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261225211438');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261225211438');
-- Add your query below.


-- turtle-dump: on top
-- Lorgus Jett stands at one of his four places in Blackfathom Deeps. VMaNGOS picks it by
-- his entry (pool_creature_template), which 20261225053003 left out, so all four stood there.
DELETE FROM `pool_template` WHERE `entry` = 12902;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`, `flags`, `instance`, `patch_min`, `patch_max`) VALUES
(12902, 1, 'Lorgus Jett (12902)', 0, 0, 0, 10);

DELETE FROM `pool_creature_template` WHERE `id` = 12902;
INSERT INTO `pool_creature_template` (`id`, `pool_entry`, `chance`, `description`, `flags`, `patch_min`, `patch_max`) VALUES
(12902, 12902, 0, 'Lorgus Jett', 0, 0, 10);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
