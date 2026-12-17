-- mod-player-state: per-character variables and saved talent specs (the module also creates them at registration if missing).
CREATE TABLE IF NOT EXISTS `character_variables` (
  `lowGuid` int(10) unsigned NOT NULL,
  `variableType` int(10) unsigned NOT NULL,
  `value` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`lowGuid`, `variableType`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

CREATE TABLE IF NOT EXISTS `character_spell_dual_spec` (
  `guid` int(10) unsigned NOT NULL,
  `spell` int(10) unsigned NOT NULL,
  `spec` tinyint(3) unsigned NOT NULL,
  PRIMARY KEY (`guid`, `spell`, `spec`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
