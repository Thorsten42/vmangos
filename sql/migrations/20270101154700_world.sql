DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101154700');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101154700');
-- Add your query below.

-- turtle-dump: on top
-- Bloodlust: only a critical melee strike gives the party its haste.
REPLACE INTO `spell_proc_event` (`entry`, `procEx`) VALUES (45509, 2);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
