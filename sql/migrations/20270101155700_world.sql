DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101155700');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101155700');
-- Add your query below.

-- turtle-dump: on top
-- Master Demonologist: the Felguard is a Greater Demon like the Infernal and the Doomguard.
REPLACE INTO `spell_pet_auras` (`spell`, `pet`, `aura`) VALUES (23785, 17252, 51725), (23822, 17252, 51726), (23823, 17252, 51727), (23824, 17252, 51728), (23825, 17252, 51729);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
