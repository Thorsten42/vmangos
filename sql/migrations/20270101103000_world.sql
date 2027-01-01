DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101103000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101103000');
-- Add your query below.

-- turtle-dump: on top
-- Earth Shield's ranks are a chain now: the server takes the first rank's 3 seconds for all of them and refuses rows of higher ranks.
DELETE FROM `spell_proc_event` WHERE `entry` IN (51525, 51526);
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
