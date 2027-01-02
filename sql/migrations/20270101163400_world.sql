DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101163400');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101163400');
-- Add your query below.

-- turtle-dump: on top
-- Effective Strike answers every ability that hits, Thunder Clap as well.
REPLACE INTO `spell_proc_event` (`entry`, `procFlags`) VALUES (51899, 0x10010);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
