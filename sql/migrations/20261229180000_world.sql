DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261229180000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261229180000');
-- Add your query below.

-- turtle-dump: on top

-- Timbermaw Hold: what the players' crowd control, bleeds, poisons and spell schools did to each enemy in six recordings.
UPDATE `creature_template` SET `school_immune_mask` = (`school_immune_mask` | 8) WHERE `entry` = 2139; -- Loktanag the Vile: immune to nature (355)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 51608; -- Tremor of Ormanos: immune to bleed (60 of 60 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 51609; -- Son of Ormanos: immune to bleed (16 of 16 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 3072) WHERE `entry` = 60684; -- Foulheart Manipulator: immune to snare (7 of 7 tries), immune to stun (23 of 23 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62870; -- Withermaw Defiler: immune to stun (9 of 9 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62871; -- Withermaw Shaman: immune to stun (7 of 7 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62872; -- Withermaw Pathfinder: immune to stun (3 of 3 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2050) WHERE `entry` = 62873; -- Withermaw Totemic: immune to disorient (3 of 3 tries), immune to stun (4 of 4 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62875; -- Withermaw Tracker: immune to stun (7 of 7 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62876; -- Withermaw Den Watcher: immune to stun (4 of 4 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62877; -- Withermaw Ursa: immune to stun (16 of 16 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048), `school_immune_mask` = (`school_immune_mask` | 8) WHERE `entry` = 62878; -- Tainted Mass: immune to stun (11 of 11 tries), immune to nature (310)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62879; -- Corruption of Loktanag: immune to stun (9 of 9 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048), `immunity_flags` = (`immunity_flags` | 16) WHERE `entry` = 62880; -- Twisted Rumbler: immune to stun (8 of 8 tries), immune to diseases (3)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62881; -- Foulheart Deceiver: immune to stun (6 of 6 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62882; -- Foulheart Satyr: immune to stun (4 of 4 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62883; -- Foulheart Trickster: immune to stun (2 of 2 tries, and as the rest of its kind)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62884; -- Foulheart Hellcaller: immune to stun (4 of 4 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 62885; -- Son of Ursol: immune to stun (11 of 11 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 62935; -- Ormanos the Cracked: immune to bleed (458 of 458 tries)

-- Tower of Karazhan: the same from four recordings.
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 59901; -- Felheart: immune to bleed (4 of 4 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384), `immunity_flags` = (`immunity_flags` | 16) WHERE `entry` = 59957; -- Fragment of Rupturan: immune to bleed (940 of 940 tries), immune to diseases (8)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 59958; -- Living Fragment: immune to bleed (34 of 34 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 59959; -- Living Stone: immune to bleed (74 of 74 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384), `immunity_flags` = (`immunity_flags` | 16) WHERE `entry` = 59960; -- Crumbling Exile: immune to bleed (163 of 163 tries), immune to diseases (9)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 59961; -- Rupturan the Broken: immune to bleed (349 of 349 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 59967; -- King: immune to bleed (34 of 34 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384), `immunity_flags` = (`immunity_flags` | 16) WHERE `entry` = 59968; -- Knight: immune to bleed (526 of 526 tries), immune to diseases (11)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384), `school_immune_mask` = (`school_immune_mask`) & ~93 WHERE `entry` = 59969; -- Ghastly Horseman: immune to bleed (85 of 85 tries), physical hits (385), fire hits (221), arcane hits (23)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 59970; -- Rook: immune to bleed (520 of 520 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 59971; -- Bishop: immune to bleed (351 of 351 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 59972; -- Pawn: immune to bleed (177 of 177 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask`) & ~16384 WHERE `entry` = 59989; -- Manascale Ley-Seeker: bleed works (108 times)
UPDATE `creature_template` SET `school_immune_mask` = (`school_immune_mask` | 4) WHERE `entry` = 59990; -- Nether Infernal: immune to fire (273)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 2048) WHERE `entry` = 59997; -- Red Owl: immune to stun (29 of 29 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 10240) WHERE `entry` = 59998; -- Blue Owl: immune to stun (29 of 29 tries), immune to incapacitate (3 of 3 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 60061; -- Resonating Crystal: immune to bleed (7 of 7 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 33554432) & ~16384, `immunity_flags` = (`immunity_flags`) & ~32 WHERE `entry` = 61936; -- Shadowclaw Darkbringer: bleed works (276 times), immune to interrupt (6 of 6 tries), poisons work (101)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask`) & ~16384, `immunity_flags` = (`immunity_flags`) & ~32 WHERE `entry` = 61937; -- Shadowclaw Worgen: bleed works (308 times), poisons work (126)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask`) & ~16384 WHERE `entry` = 61944; -- Manascale Mageweaver: bleed works (185 times)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384), `school_immune_mask` = (`school_immune_mask` | 64), `immunity_flags` = (`immunity_flags` | 16) WHERE `entry` = 61947; -- Arcane Overflow: immune to bleed (748 of 748 tries), immune to arcane (163), immune to diseases (3)
UPDATE `creature_template` SET `school_immune_mask` = (`school_immune_mask` | 64), `immunity_flags` = (`immunity_flags` | 16) WHERE `entry` = 61948; -- Unstable Arcane Elemental: immune to arcane (128), immune to diseases (5)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384), `school_immune_mask` = (`school_immune_mask` | 64) WHERE `entry` = 61949; -- Disrupted Arcane Elemental: immune to bleed (326 of 326 tries), immune to arcane (72)
UPDATE `creature_template` SET `school_immune_mask` = (`school_immune_mask` | 64) WHERE `entry` = 61950; -- Arcane Anomaly: immune to arcane (65)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384), `school_immune_mask` = (`school_immune_mask` | 64), `immunity_flags` = (`immunity_flags` | 16) WHERE `entry` = 61951; -- Anomalus: immune to bleed (1190 of 1190 tries), immune to arcane (58), immune to diseases (4)
UPDATE `creature_template` SET `immunity_flags` = (`immunity_flags`) & ~32 WHERE `entry` = 61952; -- Crumbling Protector: poisons work (18)
UPDATE `creature_template` SET `immunity_flags` = (`immunity_flags`) & ~32 WHERE `entry` = 61953; -- Karazhan Protector Golem: poisons work (20)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384), `immunity_flags` = (`immunity_flags`) & ~32 WHERE `entry` = 61954; -- Lingering Magus: immune to bleed (176 of 176 tries), poisons work (27)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 61955; -- Lingering Arcanist: immune to bleed (173 of 173 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 61956; -- Lingering Astrologist: immune to bleed (146 of 146 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 61957; -- Lingering Enchanter: immune to bleed (175 of 175 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384) WHERE `entry` = 61958; -- Echo of Medivh: immune to bleed (1079 of 1079 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask`) & ~16384 WHERE `entry` = 62019; -- Warbringer Overseer: bleed works (6 times)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 1088) WHERE `entry` = 62606; -- Ima'ghaol, Herald of Desolation: immune to root (4 of 4 tries), immune to snare (3 of 3 tries)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 16384), `school_immune_mask` = (`school_immune_mask` | 32) WHERE `entry` = 93335; -- Nightmare Crawler: immune to bleed (151 of 151 tries), immune to shadow (8)
UPDATE `creature_template` SET `school_immune_mask` = (`school_immune_mask` | 4) WHERE `entry` = 93337; -- Hellfire Imp: immune to fire (23)
UPDATE `creature_template` SET `mechanic_immune_mask` = (`mechanic_immune_mask` | 19456) WHERE `entry` = 93338; -- Hellfury Shard: immune to snare (7 of 7 tries), immune to stun (21 of 21 tries), immune to bleed (184 of 184 tries)

-- Melee as the recordings show it. A resisted melee hit is not physical, a blocked one is.
UPDATE `creature_template` SET `damage_school` = 2 WHERE `entry` = 59990; -- Nether Infernal: resisted with fire resistance
UPDATE `creature_template` SET `damage_school` = 5 WHERE `entry` = 29481; -- Ursan Horror: resisted, school estimated (shadow)
UPDATE `creature_template` SET `damage_school` = 3 WHERE `entry` = 65152; -- Creeping Expulsion: resisted, school estimated (nature)
UPDATE `creature_template` SET `damage_school` = 0 WHERE `entry` = 61951; -- Anomalus: blocked, never resisted
UPDATE `creature_template` SET `base_attack_time` = 1200 WHERE `entry` IN (62604, 62605); -- Desolate Invader and Destroyer: a swing every 1.2 seconds
UPDATE `creature_template` SET `base_attack_time` = 1500, `damage_multiplier` = 4.49 WHERE `entry` = 2141; -- Corrupted Globule: 1.5 seconds, 0.69 of the damage
UPDATE `creature_template` SET `damage_multiplier` = 6.5 WHERE `entry` = 59999; -- Blood Raven: 1.52 times the damage (729 hits)

-- Keeper Gnarlmoon begins the first Lunar Shift 24 to 27 seconds into the fight.
UPDATE `creature_spells` SET `delayInitialMin_4` = 24, `delayInitialMax_4` = 27 WHERE `entry` = 619390 AND `spellId_4` = 51086;

-- Mephistroth's Burning Hatred burns 250 more with every second of the channel.
UPDATE `spell_template` SET `script_name` = 'spell_burning_hatred' WHERE `entry` = 51945;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
