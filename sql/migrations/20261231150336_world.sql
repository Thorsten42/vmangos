DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261231150336');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261231150336');
-- Add your query below.

-- turtle-dump: on top
-- Talents reach the spells their tooltips name. effectItemType is the class mask.
-- Shaman: Convection, Concussion, Elemental Fury, Elemental Mastery and Clearcasting include Earthquake.
UPDATE `spell_template` SET `effectItemType1` = 1125902323810307 WHERE `entry` IN (16039, 16109, 16110, 16111, 16112) AND `effectItemType1` = 2416967683;
UPDATE `spell_template` SET `effectItemType1` = 1125902323810307 WHERE `entry` IN (16035, 16105, 16106, 16107, 16108) AND `effectItemType1` = 2416967683;
UPDATE `spell_template` SET `effectItemType1` = 1125903449982007 WHERE `entry` IN (56556, 56557) AND `effectItemType1` = 3543139383;
UPDATE `spell_template` SET `effectItemType2` = 1125902323810307 WHERE `entry` = 16166 AND `effectItemType2` = 2416967683;
UPDATE `spell_template` SET `effectItemType1` = 1125902323810307 WHERE `entry` IN (16246, 48019) AND `effectItemType1` = 2416967683;
UPDATE `spell_template` SET `effectItemType1` = 1132499393576963 WHERE `entry` IN (45542, 46761) AND `effectItemType1` = 6599486734339;
-- Shaman: Enhancing Totems raises Grace of Air by its first value (Stoneskin is scripted).
UPDATE `spell_template` SET `effectItemType1` = 196608 WHERE `entry` IN (16259, 16295) AND `effectItemType1` = 65536;
UPDATE `spell_template` SET `effectItemType2` = 0 WHERE `entry` IN (16259, 16295) AND `effectItemType2` = 131072;
-- Shaman: Restorative Totems makes Mana Spring Totem cheaper and raises Healing Stream only.
UPDATE `spell_template` SET `effectItemType1` = 8192 WHERE `entry` IN (16187, 16205, 16206, 16207, 16208) AND `effectItemType1` = 24576;
UPDATE `spell_template` SET `effectItemType2` = 549755813888 WHERE `entry` IN (16187, 16205, 16206, 16207, 16208) AND `effectItemType2` = 4504149383184384;
-- Shaman: Tidal Focus includes Mana Spring Totem.
UPDATE `spell_template` SET `effectItemType2` = 550293213208 WHERE `entry` IN (16179, 16214, 16215, 16216, 16217) AND `effectItemType2` = 537399320;
-- Shaman: Call of Flame raises the direct damage of Flame Shock, Molten Blast and Flametongue.
UPDATE `spell_template` SET `effectItemType1` = 1377828864 WHERE `entry` IN (16038, 16160, 16161) AND `effectItemType1` = 1073741824;
-- Hunter: Savage Strikes includes Raptor Strike, Mongoose Bite and Wing Clip.
UPDATE `spell_template` SET `effectItemType1` = 283467841602 WHERE `entry` IN (19159, 19160) AND `effectItemType1` = 283467841536;
-- Hunter: Killer Instinct includes Carve and Lacerate.
UPDATE `spell_template` SET `effectItemType2` = 283467841602 WHERE `entry` IN (19370, 19371, 19373) AND `effectItemType2` = 66;
-- Hunter: Resourcefulness includes every trap, not Feign Death.
UPDATE `spell_template` SET `effectItemType1` = 420906795202 WHERE `entry` IN (51570, 51571, 51572, 51573, 51574) AND `effectItemType1` = 420906795330;
-- Hunter: Untamed Trapper reduces the cost of the traps, not of their effects.
UPDATE `spell_template` SET `effectItemType2` = 137438953472 WHERE `entry` = 51586 AND `effectItemType2` = 4;
-- Mage: Arcane Focus covers the arcane spells (Polymorph, Arcane Surge), not Fireball and Frostbolt.
UPDATE `spell_template` SET `effectItemType1` = 12904038400 WHERE `entry` IN (11222, 12839, 12840, 12841, 12842) AND `effectItemType1` = 9666035712;
-- Mage: Clearcasting includes Arcane Rupture, Arcane Surge and Icicles.
UPDATE `spell_template` SET `effectItemType1` = 47794100983 WHERE `entry` = 12536 AND `effectItemType1` = 549460727;
-- Priest: Piercing Light, Divinity and Force of Will include Chastise; Holy Reach only that one of its group.
UPDATE `spell_template` SET `effectItemType1` = 9805234304 WHERE `entry` IN (51462, 51463, 51464) AND `effectItemType1` = 1215299712;
UPDATE `spell_template` SET `effectItemType1` = 8748539520 WHERE `entry` IN (14889, 15008, 15009, 15010, 15011) AND `effectItemType1` = 158604928;
UPDATE `spell_template` SET `effectItemType1` = 8740446352 WHERE `entry` IN (18544, 18547, 18548, 18549, 18550) AND `effectItemType1` = 150511760;
UPDATE `spell_template` SET `effectItemType2` = 8595710096 WHERE `entry` IN (18544, 18547, 18548, 18549, 18550) AND `effectItemType2` = 5775504;
UPDATE `spell_template` SET `effectItemType1` = 8590983296 WHERE `entry` IN (27789, 27790) AND `effectItemType1` = 10738466944;
-- Priest: Shadow Reach includes Mana Burn.
UPDATE `spell_template` SET `effectItemType1` = 109223952 WHERE `entry` IN (17322, 17323) AND `effectItemType1` = 109223936;
-- Warlock: Suppression includes Drain Soul; Suppression, Grim Reach and Fel Concentration include Dark Harvest.
UPDATE `spell_template` SET `effectItemType1` = 281325454362 WHERE `entry` IN (18174, 18175, 18176, 18177, 18178) AND `effectItemType1` = 6447531034;
UPDATE `spell_template` SET `effectItemType1` = 281325454362 WHERE `entry` IN (18218, 18219) AND `effectItemType1` = 6447547418;
UPDATE `spell_template` SET `effectItemType1` = 277025407000 WHERE `entry` IN (17783, 17784) AND `effectItemType1` = 2147500056;
-- Rogue: Cold Blood includes Noxious Assault; Lethality and Remorseless Attacks every ability that awards a combo point.
UPDATE `spell_template` SET `effectItemType1` = 549755945478 WHERE `entry` = 14177 AND `effectItemType1` = 131590;
UPDATE `spell_template` SET `effectItemType1` = 558446412302 WHERE `entry` IN (14128, 14132, 14135, 14136, 14137) AND `effectItemType1` = 100663310;
UPDATE `spell_template` SET `effectItemType1` = 558446412302 WHERE `entry` IN (14143, 14149) AND `effectItemType1` = 100663814;
-- Druid: Predatory Strikes includes Savage Bite, Nature's Reach the cures.
UPDATE `spell_template` SET `effectItemType2` = 137438959616 WHERE `entry` IN (16972, 16974, 16975) AND `effectItemType2` = 6144;
UPDATE `spell_template` SET `effectItemType1` = 17186162183 WHERE `entry` IN (16819, 16820) AND `effectItemType1` = 6292999;
-- Warrior: Impale includes Whirlwind and Master Strike.
UPDATE `spell_template` SET `effectItemType1` = 313236933870 WHERE `entry` IN (16493, 16494) AND `effectItemType1` = 3999288558;
-- Master Strike had no class bit.
UPDATE `spell_template` SET `spellFamilyFlags` = 274877906944 WHERE `entry` = 54023 AND `spellFamilyFlags` = 0;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
