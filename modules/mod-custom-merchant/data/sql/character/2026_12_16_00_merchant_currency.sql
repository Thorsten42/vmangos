CREATE TABLE IF NOT EXISTS `character_merchant_currency` (
  `guid` int(10) unsigned NOT NULL,
  `honor` int(10) unsigned NOT NULL DEFAULT 0,
  `conquest` int(10) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
