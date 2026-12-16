CREATE TABLE IF NOT EXISTS `spell_damage_falloff` (
  `spell_id` int(10) unsigned NOT NULL COMMENT 'spell_template.entry',
  `eff_index` tinyint(3) unsigned NOT NULL DEFAULT 0 COMMENT 'the school damage effect (0-2) the falloff applies to',
  `add_max` float NOT NULL DEFAULT 0 COMMENT 'the most the falloff adds to the effect damage, at full_until_yd or nearer',
  `full_until_yd` float NOT NULL DEFAULT 0 COMMENT 'yards up to which add_max is added whole',
  `per_yd` float NOT NULL DEFAULT 0 COMMENT 'points taken off the addition per yard beyond full_until_yd, down to 0',
  `skip_caster` tinyint(3) unsigned NOT NULL DEFAULT 0 COMMENT '1 the caster itself takes 0 from this effect',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`spell_id`, `eff_index`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='Distance addition to a school damage effect, where no spell script is bound to the spell';

CREATE TABLE IF NOT EXISTS `spell_target_condition` (
  `spell_id` int(10) unsigned NOT NULL COMMENT 'spell_template.entry',
  `eff_index` tinyint(3) unsigned NOT NULL DEFAULT 0 COMMENT 'the spell effect (0-2) the filter applies to',
  `condition_id` int(10) unsigned NOT NULL COMMENT 'conditions.condition_entry; a unit that does not meet it is not a target of that effect',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`spell_id`, `eff_index`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='Target filter per spell effect, where no spell script is bound to the spell';

-- Arcane Bomb (Upper Karazhan Halls): 1000 base + 7000 at 1 yd or nearer, 6900 / 99 less per yard; the carrier takes 0.
INSERT IGNORE INTO `spell_damage_falloff` (`spell_id`, `eff_index`, `add_max`, `full_until_yd`, `per_yd`, `skip_caster`, `comment`)
VALUES (51099, 0, 7000, 1, 69.69697, 1, 'Arcane Bomb: spell_arcane_bomb of mod-upper-karazhan-halls as a row');
