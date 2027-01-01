DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101045202');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101045202');
-- Add your query below.

-- turtle-dump: on top
-- Poisonous Blood (24320), the cloud of a dead Son of Hakkar, lasts 3 seconds and has no period in the client's data.
-- The core gives such an aura 5 seconds, so the cloud was gone before its first tick and nobody got the poison (24321)
-- that Hakkar's Blood Siphon looks for. Every half second reaches whoever runs through the cloud.
UPDATE `spell_effect_mod` SET `EffectAmplitude` = 500 WHERE `Id` = 24320 AND `EffectIndex` = 0 AND `EffectAmplitude` = -1;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
