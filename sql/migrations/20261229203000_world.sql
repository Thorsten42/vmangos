DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261229203000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261229203000');
-- Add your query below.

-- turtle-dump: on top

-- Stormwrought Ruins: spells, targets and times as recorded on the original realm (May 2026, two full runs).
-- The lists replace the earlier estimates; the bosses' plain spells move here from their scripts.
DELETE FROM `creature_spells` WHERE `entry` IN (62533, 62534, 62535, 62536, 62537, 62538, 62539, 62540, 62541, 62542, 62543, 62545, 62547, 62548, 62549, 62550, 62551, 62552, 62645, 62647, 62649, 62650, 62651, 62652, 62653, 62656, 62657, 62658, 62659, 62660, 62661, 62662, 62663, 62666, 62669, 62670);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES
(62533, 'Stormwrought Ruins - Stormreaver Ambusher', 12540, 100, 1, 0, 64, 4, 4, 17, 21), -- Gouge
(62534, 'Stormwrought Ruins - Stormreaver Hunter', 15620, 100, 1, 0, 128, 0, 0, 3, 4), -- Shoot
(62645, 'Stormwrought Ruins - Shadow Council Alchemist', 44036, 100, 0, 0, 0, 9, 15, 30, 40), -- Mighty Leechroot Potion
(62649, 'Stormwrought Ruins - Leechspore Horror', 45997, 100, 1, 0, 0, 0, 0, 25, 29), -- Fungal Spores
(62650, 'Stormwrought Ruins - Leechspore Shambler', 9856, 100, 17, 0, 0, 0, 6, 14, 18), -- Regrowth
(62653, 'Stormwrought Ruins - Corroding Sludge', 44037, 100, 1, 0, 0, 0, 0, 11, 16), -- Corrosive Bolt
(62657, 'Stormwrought Ruins - Rotgrip Lasher', 44038, 100, 1, 0, 64, 0, 3, 26, 29), -- Razorlash
(62658, 'Stormwrought Ruins - Disgorging Razormaw', 44040, 100, 1, 0, 64, 1, 2, 15, 17), -- Bile Breath
(62659, 'Stormwrought Ruins - Shadow Council Torturer', 44044, 100, 1, 0, 0, 0, 0, 18, 24), -- Piercing Pain
(62660, 'Stormwrought Ruins - Acrid Razormaw', 44039, 100, 1, 0, 64, 0, 0, 15, 20), -- Shredded Muscle
(62661, 'Stormwrought Ruins - Eldermaw the Primordial', 44041, 100, 4, 0, 64, 0, 0, 25, 27), -- Tail Slap
(62662, 'Stormwrought Ruins - Blooddrained Carcass', 44046, 100, 1, 0, 64, 0, 4, 25, 30), -- Draining Rot
(62663, 'Stormwrought Ruins - Sinister Interrogator', 44047, 100, 1, 0, 64, 4, 4, 13, 15), -- Lash of Lust
(62666, 'Stormwrought Ruins - Brutish Felguard', 16856, 100, 1, 0, 64, 0, 1, 20, 26), -- Mortal Strike
(62669, 'Stormwrought Ruins - Shadow Council Soulweaver', 44056, 100, 4, 0, 0, 0, 0, 6, 10); -- Soul Harvest
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`) VALUES
(62535, 'Stormwrought Ruins - Stormreaver Firecaller', 8401, 100, 1, 0, 0, 0, 0, 9, 12, 2602, 100, 19, 2602, 0, 5, 5, 15, 20), -- Fireball, Fire Shield IV
(62536, 'Stormwrought Ruins - Stormreaver Slaver', 16509, 100, 1, 0, 64, 0, 0, 9, 13, 13608, 100, 1, 0, 0, 4, 4, 20, 25), -- Rend, Hooked Net
(62537, 'Stormwrought Ruins - Stormreaver Battlemaster', 15584, 100, 1, 0, 64, 0, 0, 10, 15, 6713, 100, 1, 0, 64, 4, 4, 19, 21), -- Cleave, Disarm
(62538, 'Stormwrought Ruins - Stormreaver Grunt', 12169, 100, 0, 0, 0, 0, 0, 16, 20, 12461, 100, 1, 0, 64, 5, 6, 15, 18), -- Shield Block, Backhand
(62540, 'Stormwrought Ruins - Stormreaver Necrolyte', 7641, 100, 1, 0, 0, 0, 0, 9, 13, 11445, 100, 0, 0, 0, 4, 4, 34, 38), -- Shadow Bolt, Bone Armor
(62541, 'Stormwrought Ruins - Translucent Guest', 14875, 100, 4, 0, 0, 0, 0, 11, 15, 18327, 100, 1, 0, 64, 4, 4, 17, 22), -- Curse of Agony, Silence
(62543, 'Stormwrought Ruins - Tethered Noble', 6060, 100, 4, 0, 0, 0, 0, 9, 13, 5588, 100, 1, 0, 0, 4, 4, 18, 22), -- Smite, Hammer of Justice
(62545, 'Stormwrought Ruins - Stormcage Skeleton', 12058, 100, 1, 0, 0, 0, 0, 19, 24, 945, 100, 0, 0, 0, 4, 4, 11, 12), -- Chain Lightning, Lightning Shield
(62647, 'Stormwrought Ruins - Shadow Council Summoner', 11659, 100, 1, 0, 0, 0, 0, 8, 17, 44045, 100, 0, 0, 0, 1, 4, 24, 30), -- Shadow Bolt, Summon Impling
(62651, 'Stormwrought Ruins - Shadow Council Cultist', 11667, 100, 4, 0, 0, 0, 0, 11, 18, 8400, 100, 4, 0, 0, 4, 5, 6, 14), -- Immolate, Fireball
(62652, 'Stormwrought Ruins - Subjugator Halthas Shadecrest', 10215, 100, 1, 0, 0, 0, 0, 18, 21, 27641, 100, 4, 0, 0, 6, 6, 26, 28), -- Flamestrike, Fear
(62656, 'Stormwrought Ruins - Rotgrip Strangler', 19983, 100, 1, 0, 64, 0, 0, 6, 9, 22415, 100, 4, 0, 0, 4, 4, 14, 16), -- Cleave, Entangling Roots
(62670, 'Stormwrought Ruins - Remains of the Innocent', 21070, 100, 0, 0, 0, 0, 0, 13, 15, 6907, 100, 4, 0, 0, 4, 4, 30, 35); -- Noxious Cloud, Diseased Slime
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `spellId_3`, `probability_3`, `castTarget_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`) VALUES
(62539, 'Stormwrought Ruins - Stormreaver Sorcerer', 11831, 100, 1, 0, 64, 0, 0, 28, 38, 8408, 100, 1, 0, 8, 1, 1, 3, 4, 11677, 100, 1, 0, 0, 5, 5, 22, 26), -- Frost Nova, Frostbolt, Rain of Fire
(62542, 'Stormwrought Ruins - Corroding Mass', 20667, 100, 1, 0, 64, 0, 0, 10, 14, 14539, 100, 1, 0, 64, 1, 1, 20, 23, 6814, 100, 4, 0, 0, 6, 6, 15, 18), -- Corrosive Acid Breath, Putrid Enzyme, Sludge Toxin
(62552, 'Stormwrought Ruins - Librarian Theodorus', 8492, 100, 1, 0, 64, 0, 0, 18, 22, 8408, 100, 1, 0, 0, 4, 4, 13, 15, 8364, 100, 4, 0, 0, 7, 8, 18, 24); -- Cone of Cold, Frostbolt, Blizzard
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `spellId_3`, `probability_3`, `castTarget_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `spellId_4`, `probability_4`, `castTarget_4`, `targetParam2_4`, `castFlags_4`, `delayInitialMin_4`, `delayInitialMax_4`, `delayRepeatMin_4`, `delayRepeatMax_4`) VALUES
(62547, 'Stormwrought Ruins - Dagar the Glutton', 3604, 100, 1, 0, 64, 0, 0, 13, 15, 16128, 100, 1, 0, 64, 4, 4, 20, 25, 3393, 100, 1, 0, 64, 7, 7, 6, 6, 57076, 100, 1, 0, 64, 12, 14, 15, 20), -- Tendon Rip, Infected Bite, Consume Flesh, Slavering Bite
(62548, 'Stormwrought Ruins - Oronok Torn-Heart', 11433, 100, 1, 0, 0, 0, 0, 22, 26, 28447, 100, 1, 0, 64, 13, 14, 15, 20, 6789, 100, 1, 0, 0, 12, 15, 18, 24, 11659, 100, 4, 0, 0, 15, 16, 12, 16), -- Death & Decay, Shadow Burst, Death Coil, Shadow Bolt
(62550, 'Stormwrought Ruins - Deathlord Tidebane', 11445, 100, 0, 0, 0, 0, 0, 16, 19, 16563, 100, 0, 0, 0, 1, 3, 28, 30, 18270, 100, 5, 0, 0, 5, 5, 12, 15, 16005, 100, 4, 0, 0, 7, 8, 28, 30), -- Bone Armor, Drowning Death, Dark Plague, Rain of Fire
(62551, 'Stormwrought Ruins - Chieftain Stormsong', 52422, 100, 1, 0, 0, 0, 0, 7, 10, 20299, 100, 1, 0, 0, 1, 1, 16, 20, 8599, 100, 0, 0, 0, 6, 6, 29, 31, 16497, 100, 4, 0, 0, 14, 17, 25, 30); -- Lightning Strike, Forked Lightning, Enrage, Stun Bomb
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `spellId_3`, `probability_3`, `castTarget_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `spellId_4`, `probability_4`, `castTarget_4`, `targetParam2_4`, `castFlags_4`, `delayInitialMin_4`, `delayInitialMax_4`, `delayRepeatMin_4`, `delayRepeatMax_4`, `spellId_5`, `probability_5`, `castTarget_5`, `targetParam2_5`, `castFlags_5`, `delayInitialMin_5`, `delayInitialMax_5`, `delayRepeatMin_5`, `delayRepeatMax_5`) VALUES
(62549, 'Stormwrought Ruins - Duke Balor the IV', 7713, 100, 0, 0, 0, 0, 0, 11, 14, 22371, 100, 1, 0, 0, 1, 1, 8, 13, 18807, 100, 1, 0, 0, 5, 5, 9, 14, 22574, 100, 1, 0, 64, 9, 11, 9, 12, 13704, 100, 0, 0, 0, 11, 13, 23, 29); -- Wailing Dead, Curse of Impotence, Mind Flay, Dark Strike, Psychic Scream
UPDATE `creature_template` SET `spell_list_id` = `entry` WHERE `entry` IN (62533, 62534, 62535, 62536, 62537, 62538, 62539, 62540, 62541, 62542, 62543, 62545, 62547, 62548, 62549, 62550, 62551, 62552, 62645, 62647, 62649, 62650, 62651, 62652, 62653, 62656, 62657, 62658, 62659, 62660, 62661, 62662, 62663, 62666, 62669, 62670);

-- The Stormreaver Sorcerer stands and casts after its Frost Nova, it does not back away.
DELETE FROM `creature_spells_scripts` WHERE `id` = 11831;

-- Two creatures enrage at low health.
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (62532, 62666);
DELETE FROM `creature_ai_scripts` WHERE `id` IN (6253201, 6266601);
INSERT INTO `creature_ai_events` (`id`, `creature_id`, `event_type`, `event_chance`, `event_flags`, `event_param1`, `action1_script`, `comment`) VALUES
(6253201, 62532, 2, 100, 4, 30, 6253201, 'Stormreaver Berserker - Cast Enrage at 30% HP'),
(6266601, 62666, 2, 100, 4, 50, 6266601, 'Brutish Felguard - Cast Enrage at 50% HP');
INSERT INTO `creature_ai_scripts` (`id`, `command`, `datalong`, `datalong2`, `data_flags`, `comments`) VALUES
(6253201, 15, 8599, 1, 4, 'Stormreaver Berserker - Cast Spell Enrage'),
(6266601, 15, 8269, 1, 4, 'Brutish Felguard - Cast Spell Enrage');
UPDATE `creature_template` SET `ai_name` = 'EventAI' WHERE `entry` IN (62532, 62666);

-- Mergothid's announcement ends with an exclamation mark.
UPDATE `script_texts` SET `content_default` = '%s gazes into the rift!' WHERE `entry` = -1999996;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
