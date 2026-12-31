DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261231205557');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261231205557');
-- Add your query below.

-- turtle-dump: on top
-- Set bonuses without a trigger rule reacted to nearly every spell or hit. Each one now
-- triggers on what its tooltip names.

DELETE FROM `spell_proc_event` WHERE `entry` IN (24486, 26173, 41360, 51774, 51777, 51778, 51780, 51782, 51784, 51796, 51809, 51814, 51815, 51817, 51840, 51844, 51846, 51855,
    51870, 52328, 52330, 52333, 52349, 52357, 52360, 52366, 52368, 52572, 52580, 52584, 52592, 52882, 52930, 52932, 53208, 58150, 58153, 58156, 58158, 58165, 58166, 58167, 58169);
INSERT INTO `spell_proc_event` (`entry`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `procFlags`, `procEx`, `ppmRate`, `CustomChance`, `Cooldown`, `build_min`, `build_max`) VALUES
(24486,  0,  5,             2,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Improved Corruption: Corruption
(26173,  0,  9,         16384,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Striker's bonus: Serpent Sting damage
(41360,  0,  6,          2048,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Empowered Flash Heal: Flash Heal
(51774, 32,  0,             0,         0,          0,      0,     0, 0,  0, 10000, 0, 5875), -- Epiphany: shadow damage
(51777,  0,  6,          8192,         0,          0,  65536,     2, 0,  0,     0, 0, 5875), -- Dark Transcendance buff: Mind Blast crit
(51778,  0,  6,         32768,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Dark Transcendance: Shadow Word: Pain damage
(51780,  0,  6,          8192,         0,          0,      0,     2, 0,  0,     0, 0, 5875), -- Rapid Mind Blasting: Mind Blast crit
(51782,  0,  6,       8388608,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Searing Shadows: Mind Flay damage
(51784, 32,  0,             0,         0,          0,      0,     0, 0,  0, 10000, 0, 5875), -- Vampiric Aura: shadow damage
(51796,  0,  6,    8589934592,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Oracle's Insight: Chastise
(51809,  0,  0,             0,         0,          0,      0,     2, 0,  0,     0, 0, 5875), -- Surge of Light: heal crit
(51814,  0,  0,             0,         0,          0,      0,    64, 0,  0,     0, 0, 5875), -- Iron Shield buff: block
(51815,  0,  0,             0,         0,          0,      0,    64, 0,  0,     0, 0, 5875), -- Iron Shield: block
(51817,  0, 10,    3223347200,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Spirit of Arathor: Holy Shock, Flash of Light, Holy Light
(51840,  0, 11,       1048576,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Aftershock: Earth Shock
(51844,  0, 11, 4398046511104,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Echoed Thunder: Lightning Strike
(51846,  0, 11, 2199023255552,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Seeking Thunder: Stormstrike
(51855,  0, 11,       1048576, 268435456, 2147483648,      0,     0, 0,  0,     0, 0, 5875), -- Shock Mastery: Earth Shock, Flame Shock, Frost Shock
(51870,  0, 11,             1,         0,          0,      0,     0, 0,  0,  3000, 0, 5875), -- Lightning Bolt Duplication: Lightning Bolt
(52328,  0,  7,             0,         0,          0,  65536,     2, 0,  0,     0, 0, 5875), -- Thorned Bulwark: Balance crit
(52330,  0,  7,             2,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Astral Shower: Moonfire
(52333,  0,  0,             0,         0,          0,      0, 65536, 0,  0,     0, 0, 5875), -- Lesser Innervate: the script asks for Innervate
(52349,  0,  7,    8589934592,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Blooming Bud: Swiftmend
(52357,  0,  7, 4398046511104,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Frenzied Defense: Frenzied Regeneration
(52360,  0,  7,       8392704,         0,          0, 262160,     0, 0, 10,     0, 0, 5875), -- Improved Attacks: Rake and Rip damage
(52366,  0,  7,  137438953472,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Grizzled Hide: Savage Bite
(52368,  0,  7,         36864,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Sharpened Claws: Claw, Rake, Shred
(52572,  0,  3,    4294967296,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Oversurge: Arcane Surge
(52580, 64,  0,             0,         0,          0,      0,     2, 0,  0,     0, 0, 5875), -- Coalesced Mana: arcane crit
(52584,  0,  0,             0,         0,          0,      0,     2, 0,  0,     0, 0, 5875), -- Guardian's Barrier: spell crit
(52592,  0,  3,   12884901888,         0,          0,      0,     2, 0,  0,     0, 0, 5875), -- Reality Fracture: Arcane Rupture and Arcane Surge crit
(52882,  0,  6,           128,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Castigation: Smite
(52930,  0,  0,             0,         0,          0,      0,     2, 0,  0,     0, 0, 5875), -- Coil of the Hydra: spell crit
(52932, 28,  0,             0,         0,          0,      0,     0, 0,  0,     0, 0, 5875), -- Tricolored Blast: direct Fire, Nature, Frost damage
(53208,  0,  0,             0,         0,          0,      0,     2, 0,  0,     0, 0, 5875), -- Rallying Cry: melee crit
(58150,  0,  0,             0,         0,          0,      0,   112, 0,  0,     0, 0, 5875), -- Mounting Protection: dodge, parry, block
(58153,  0,  0,             0,         0,          0,      0,     2, 0,  0,     0, 0, 5875), -- Hippogryph Spirit: melee or ranged crit
(58156,  0,  0,             0,         0,          0,      0,     0, 0, 20,     0, 0, 5875), -- Ursine Restoration: melee hit; the chance is an estimate
(58158,  0,  0,             0,         0,          0,      0,     2, 0,  0,     0, 0, 5875), -- Brooding Rage: melee crit
(58165,  0,  0,             0,         0,          0,      0,     1, 0,  0,     0, 0, 5875), -- Stag's Edict: direct spell damage that is no crit
(58166,  0,  0,             0,         0,          0,      0,     2, 0,  0,     0, 0, 5875), -- Stag's Edict buff: spell crit
(58167,  0,  0,             0,         0,          0,      0,     2, 0, 25,     0, 0, 5875), -- Cervid Rejuvenation: spell crit; the chance is an estimate
(58169,  0,  0,             0,         0,          0,      0,     0, 0,  7,  5000, 0, 5875); -- Hippogryph Charge: melee or ranged hit, 7% and 5 sec. in logs

-- What they trigger.
UPDATE `spell_template` SET `script_name` = 'spell_warlock_corruption_on_application' WHERE `entry` = 24486;
UPDATE `spell_template` SET `script_name` = 'spell_priest_dark_transcendance', `procCharges` = 0 WHERE `entry` = 51777;  -- the script removes it, a Mind Blast that doesn't crit leaves it
UPDATE `spell_template` SET `script_name` = 'spell_priest_searing_shadows' WHERE `entry` = 51782;
UPDATE `spell_template` SET `script_name` = 'spell_priest_vampiric_aura' WHERE `entry` = 51783;
UPDATE `spell_template` SET `script_name` = 'spell_priest_oracles_insight' WHERE `entry` = 51796;
UPDATE `spell_template` SET `script_name` = 'spell_priest_castigation' WHERE `entry` = 52882;
UPDATE `spell_template` SET `script_name` = 'spell_shaman_echoed_thunder' WHERE `entry` = 51843;
UPDATE `spell_template` SET `script_name` = 'spell_shaman_lightning_bolt_duplication' WHERE `entry` = 51870;
UPDATE `spell_template` SET `script_name` = 'spell_druid_hurricane' WHERE `entry` IN (16914, 17401, 17402);
UPDATE `spell_template` SET `script_name` = 'spell_druid_lesser_innervate' WHERE `entry` = 52333;
UPDATE `spell_template` SET `script_name` = 'spell_druid_improved_attacks' WHERE `entry` = 52360;
UPDATE `spell_template` SET `script_name` = 'spell_mage_coalesced_mana' WHERE `entry` = 52580;
UPDATE `spell_template` SET `script_name` = 'spell_item_tricolored_blast' WHERE `entry` = 52932;
UPDATE `spell_template` SET `script_name` = 'spell_item_brooding_rage' WHERE `entry` = 58158;
UPDATE `spell_template` SET `script_name` = 'spell_item_cervid_rejuvenation' WHERE `entry` = 58167;

-- Earth Shield Resistance Bonus, Aviana's Torrent: only markers, the scripts of Earth Shield and Hurricane read them.
UPDATE `spell_template` SET `effectApplyAuraName1` = 4, `effectTriggerSpell1` = 0, `procFlags` = 0 WHERE `entry` IN (51867, 52341);
-- Brooding Rage: the roar comes with the last stack, not with every one.
UPDATE `spell_template` SET `effect2` = 0, `effectTriggerSpell2` = 0 WHERE `entry` = 58159;
-- Copies of damage that already has the caster's bonuses in it.
UPDATE `spell_template` SET `attributesEx3` = `attributesEx3` | 0x20000000 WHERE `entry` IN (51769, 51781, 51842);
UPDATE `spell_template` SET `attributesEx2` = `attributesEx2` | 0x20000000 WHERE `entry` = 51869;
-- Aviana's Torrent: 40% of the Hurricane tick in logs, the default share of spell power gave more than half.
UPDATE `spell_template` SET `effectBonusCoefficient1` = 0.022 WHERE `entry` IN (52338, 52339, 52340);
-- Flat amounts in logs, without the caster's spell power: Qiraji Venom, Surge of Light, Blooming Bud, Hippogryph Charge.
UPDATE `spell_template` SET `effectBonusCoefficient1` = 0 WHERE `entry` IN (51770, 51808, 52347, 58171);
UPDATE `spell_template` SET `attributesEx2` = `attributesEx2` | 0x20000000 WHERE `entry` = 51808;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
