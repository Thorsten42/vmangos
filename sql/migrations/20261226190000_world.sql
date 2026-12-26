DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261226190000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261226190000');
-- Add your query below.


-- turtle-dump: on top
-- Cho'Rush the Observer (14324) rolls a class for each instance, and his script loads the
-- weapon that goes with it: 12070 priest, 12071 shaman, 12072 mage. None of the three rows
-- existed, so he held the staff of his template, the mage's, whatever he cast.
-- The staffs are the ones CMaNGOS gives him.
DELETE FROM `creature_equip_template` WHERE `entry` IN (12070, 12071, 12072);
INSERT INTO `creature_equip_template` (`entry`, `probability`, `item1`, `item2`, `item3`, `patch_min`, `patch_max`) VALUES
(12070, 1, 2176, 0, 0, 0, 10),  -- Monster - Staff, Ornate Priest Staff
(12071, 1, 18123, 0, 0, 0, 10), -- Monster - Staff, Feathered Silver Glow
(12072, 1, 14618, 0, 0, 0, 10); -- Monster - Staff, Jeweled Red Staff Low Red Flame

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
