DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101162700');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101162700');
-- Add your query below.

-- turtle-dump: on top
-- Charges of 1.18.1's poisons, as their tooltips say.
REPLACE INTO `spell_enchant_charges` (`entry`, `charges`) VALUES
(45612, 115),
(45877, 100),
(45881, 115),
(51923, 105),
(52575, 105);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
