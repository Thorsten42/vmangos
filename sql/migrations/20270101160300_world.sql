DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101160300');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101160300');
-- Add your query below.

-- turtle-dump: on top
-- Lawbringer Battlegear, three pieces (51801): "Judgement of Righteousness and Judgement of Command deal an additional 148 Holy damage", the second one's class bit is above 32 and was missing
UPDATE `spell_template` SET `effectItemType1`=`effectItemType1` | 0x400000000 WHERE `entry`=51801;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
