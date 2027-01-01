DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101160000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101160000');
-- Add your query below.

-- turtle-dump: on top
-- Dreamwalker Raiment, four pieces (28743): a row of 2017 sets the class of the bonus to 0, so it matches no spell. The 1.18.1 client names the four spells in the bonus's own mask
DELETE FROM `spell_mod` WHERE `Id`=28743;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
