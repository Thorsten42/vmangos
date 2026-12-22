-- 00: schema. The clean tables are too narrow for this core's rows: conditions.type carries 1000+type of the module's own conditions
-- (tinyint cannot), generic_scripts.data_flags carries the flags 0x20..0x4000 (tinyint cannot), gossip_menu.entry / gossip_menu_option.menu_id carry menu ids above 65535 (smallint cannot). The ALTERs are repeatable.
ALTER TABLE `conditions` MODIFY `type` smallint(6) NOT NULL DEFAULT 0;
ALTER TABLE `generic_scripts` MODIFY `data_flags` smallint(5) unsigned NOT NULL DEFAULT 0;
ALTER TABLE `gossip_menu` MODIFY `entry` mediumint(8) unsigned NOT NULL DEFAULT 0;
ALTER TABLE `gossip_menu_option` MODIFY `menu_id` mediumint(8) unsigned NOT NULL DEFAULT 0;
CREATE TABLE IF NOT EXISTS `mcm_import_state` (
  `numbering_version` int(10) unsigned NOT NULL,
  `tool_version` int(10) unsigned NOT NULL,
  `imported_at` datetime NOT NULL,
  PRIMARY KEY (`numbering_version`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8 COMMENT='Written last by tools/tw_minus_upstream.py: the script rows hold this core''s numbering';

-- The six tables of mod-tortoise-db-scripts's script layer. Apply to the world database before the first start with the module:
--   mysql <world db> < modules/mod-tortoise-db-scripts/sql/module_tables.sql
-- Safe to repeat. The module also boots with these tables missing (it logs and loads 0 rows).

CREATE TABLE IF NOT EXISTS `instance_data_slot` (
  `map` smallint(5) unsigned NOT NULL COMMENT 'map_template.entry, a dungeon or raid',
  `slot` tinyint(3) unsigned NOT NULL COMMENT 'the generic store''s slot, 0-63',
  `flags` int(10) unsigned NOT NULL DEFAULT 0 COMMENT '0x1 IN_PROGRESS back to 0 on load, 0x2 an encounter',
  `name` varchar(100) NOT NULL DEFAULT '' COMMENT 'for the tools',
  PRIMARY KEY (`map`,`slot`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8 COLLATE=utf8_general_ci COMMENT='The generic instance store''s slots';

CREATE TABLE IF NOT EXISTS `script_polygon` (
  `id` mediumint(8) unsigned NOT NULL COMMENT 'the polygon''s id, 1-999999: the o of a TEMP_SUMMON_CREATURE step with position type 22',
  `point` tinyint(3) unsigned NOT NULL COMMENT 'the vertex''s place along the outline; a polygon needs 3 points or more',
  `x` double NOT NULL COMMENT 'the vertex''s world x',
  `y` double NOT NULL COMMENT 'the vertex''s world y',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`id`,`point`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8 COLLATE=utf8_general_ci COMMENT='Polygons in the x, y plane that script steps draw random points in';

CREATE TABLE IF NOT EXISTS `areatrigger_generic_script` (
  `trigger_id` int(10) unsigned NOT NULL COMMENT 'areatrigger_template.id',
  `script_id` int(10) unsigned NOT NULL COMMENT 'generic_scripts.id; the player is its source and target',
  `condition_id` int(10) unsigned NOT NULL DEFAULT 0 COMMENT 'conditions.condition_entry, of the player; 0 always',
  `flags` int(10) unsigned NOT NULL DEFAULT 0 COMMENT '0x1 alive only, 0x2 not for a game master',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`trigger_id`,`script_id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8 COLLATE=utf8_general_ci COMMENT='An area trigger starting generic script rows';

CREATE TABLE IF NOT EXISTS `aura_event_script` (
  `spell_id` int(10) unsigned NOT NULL COMMENT 'spell_template.entry',
  `eff_index` tinyint(3) unsigned NOT NULL DEFAULT 0 COMMENT 'the aura effect (0-2) the event runs for; a spell hook runs once per effect',
  `event` tinyint(3) unsigned NOT NULL DEFAULT 0 COMMENT '0 apply, 1 remove (any mode), 2 expire (removed by its duration), 3 periodic tick (end of the tick), 4 dispel (once per aura, eff_index 0; before it is removed)',
  `script_id` int(10) unsigned NOT NULL COMMENT 'generic_scripts.id; the aura target is its source, the aura caster its target',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`spell_id`,`eff_index`,`event`,`script_id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8 COLLATE=utf8_general_ci COMMENT='Generic script rows started on an aura event, where no aura script is bound to the spell';

CREATE TABLE IF NOT EXISTS `map_player_script` (
  `map_id` int(10) unsigned NOT NULL COMMENT 'map_template.entry',
  `event` tinyint(3) unsigned NOT NULL DEFAULT 0 COMMENT '0 a player enters the map, 1 one leaves it (its steps at once only), 2 a tick every `interval` ms for each player in the map',
  `script_id` int(10) unsigned NOT NULL COMMENT 'generic_scripts.id; the player is its source and target',
  `condition_id` int(10) unsigned NOT NULL DEFAULT 0 COMMENT 'conditions.condition_entry, of the player and the map; 0 always',
  `flags` int(10) unsigned NOT NULL DEFAULT 0 COMMENT '0x1 alive only, 0x2 not for a game master, 0x4 (event 2) the first passing player only',
  `interval` int(10) unsigned NOT NULL DEFAULT 0 COMMENT 'event 2 only: ms between two ticks, counted on the map from its first update; above 0',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`map_id`,`event`,`script_id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8 COLLATE=utf8_general_ci COMMENT='A map starting generic script rows for a player entering or leaving it';

CREATE TABLE IF NOT EXISTS `instance_hook_script` (
  `map` int(10) unsigned NOT NULL COMMENT 'map_template.entry, a dungeon or raid',
  `event` tinyint(3) unsigned NOT NULL DEFAULT 0 COMMENT '0 creature create (source and target the creature), 1 creature death (source the creature, target its killer), 2 custom spell cast (source the caster, target the target), 3 player death (source and target the dead player; entry 0)',
  `entry` int(10) unsigned NOT NULL COMMENT 'creature_template.entry (events 0 and 1), spell_template.entry (event 2) or 0 (event 3)',
  `script_id` int(10) unsigned NOT NULL COMMENT 'generic_scripts.id',
  `condition_id` int(10) unsigned NOT NULL DEFAULT 0 COMMENT 'conditions.condition_entry, of the target, the map and the source; 0 always',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`map`,`event`,`entry`,`script_id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8 COLLATE=utf8_general_ci COMMENT='Generic script rows started by an instance hook, where no instance script is loaded for the map';

