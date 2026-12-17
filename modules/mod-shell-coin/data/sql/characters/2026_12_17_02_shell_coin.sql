-- mod-shell-coin: the world's shell coin count (one row) and the price log (the module also creates them at registration if missing).
CREATE TABLE IF NOT EXISTS `mod_shell_coin` (
  `id` tinyint(3) unsigned NOT NULL,
  `count` int(11) NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

CREATE TABLE IF NOT EXISTS `logs_shellcoin` (
  `time` bigint(20) NOT NULL DEFAULT 0,
  `count` int(11) NOT NULL DEFAULT 0,
  `price` int(11) NOT NULL DEFAULT 0,
  KEY `time` (`time`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
