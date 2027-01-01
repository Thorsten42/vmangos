DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101155100');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101155100');
-- Add your query below.

-- turtle-dump: on top
-- Cosmic Residue: after critical strikes only.
REPLACE INTO `spell_proc_event` (`entry`, `procEx`) VALUES (52570, 2);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
