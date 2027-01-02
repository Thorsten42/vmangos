DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101164700');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101164700');
-- Add your query below.

-- turtle-dump: on top
-- Mana Renewal (41358): 15% of what Renew costs, from the ticks of Renew (ticks that heal need a row of their own)
UPDATE `spell_template` SET `script_name`='spell_priest_mana_renewal' WHERE `entry`=41358;
REPLACE INTO `spell_proc_event` (`entry`, `SpellFamilyName`, `SpellFamilyMask0`, `procEx`) VALUES (41358, 6, 64, 262144);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
