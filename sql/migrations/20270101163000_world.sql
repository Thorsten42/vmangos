DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101163000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101163000');
-- Add your query below.

-- turtle-dump: on top
-- Unyielding Assault gives its rage when Heroic Strike or Slam is dodged or parried, not when they hit.
REPLACE INTO `spell_proc_event` (`entry`, `procEx`) VALUES (52686, 48);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
