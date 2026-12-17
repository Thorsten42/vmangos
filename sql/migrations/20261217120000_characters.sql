DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261217120000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261217120000');
-- Add your query below.


-- Player::IsIgnoringTitles: the character does not show its honor rank title.
ALTER TABLE `characters`
  ADD COLUMN `ignore_titles` tinyint(3) unsigned NOT NULL DEFAULT 0 AFTER `custom_flags`;


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
