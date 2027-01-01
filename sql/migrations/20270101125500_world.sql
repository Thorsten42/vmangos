DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101125500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101125500');
-- Add your query below.

-- turtle-dump: on top
-- Druid idols and the Cenarion Regalia react to any spell or ability: only to the ones their tooltips name.
DELETE FROM `spell_proc_event` WHERE `entry` IN (36576, 36727, 51016, 52325, 56541);
INSERT INTO `spell_proc_event` (`entry`, `SpellFamilyName`, `SpellFamilyMask0`, `procFlags`, `procEx`, `Cooldown`, `build_min`, `build_max`) VALUES
(36576, 7, 0x2000008002, 0, 0, 0, 0, 5875), -- Idol of the Moonfang: Moonfire, Shred, Savage Bite
(36727, 7, 0x0000000040, 0, 0, 0, 0, 5875), -- Idol of the Forgotten Wilds: Regrowth
(51016, 7, 0x0000008000, 0, 0, 0, 0, 5875), -- Idol of Laceration: Shred
(52325, 7, 0x0000000000, 65536, 0, 0, 0, 5875), -- Cenarion Regalia: harmful spells
(56541, 7, 0x0000200000, 0, 0, 0, 0, 5875); -- Idol of Propagation: Insect Swarm

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
