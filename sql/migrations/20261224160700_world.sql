DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224160700');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224160700');
-- Add your query below.


-- turtle-dump: on top
-- The Sproutling of the Idol of the Forgotten Wilds heals the druid and the group and attacks nobody.
UPDATE `creature_template` SET `script_name`='npc_sproutling' WHERE `entry`=57644;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
