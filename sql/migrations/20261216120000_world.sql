INSERT INTO `migrations` VALUES ('20261216120000');

-- Per-module localized strings (read by ObjectMgr::LoadModuleStrings / GetModuleString).
CREATE TABLE IF NOT EXISTS `module_string` (
  `module` varchar(64) NOT NULL,
  `id` int(10) unsigned NOT NULL,
  `content_default` text NOT NULL,
  PRIMARY KEY (`module`, `id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

CREATE TABLE IF NOT EXISTS `module_string_locale` (
  `module` varchar(64) NOT NULL,
  `id` int(10) unsigned NOT NULL,
  `locale` tinyint(3) unsigned NOT NULL,
  `content` text NOT NULL,
  PRIMARY KEY (`module`, `id`, `locale`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
