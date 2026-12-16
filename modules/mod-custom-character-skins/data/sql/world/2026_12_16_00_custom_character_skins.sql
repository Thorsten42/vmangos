CREATE TABLE IF NOT EXISTS `custom_character_skins` (
  `token_id` mediumint(8) unsigned NOT NULL DEFAULT 0 COMMENT 'References item_template entry',
  `skin_male` smallint(5) unsigned NOT NULL DEFAULT 0,
  `skin_female` smallint(5) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`token_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='Custom character skins';

INSERT IGNORE INTO `custom_character_skins` VALUES (50105,0,10),(50290,0,12),(50106,11,11),(81210,12,0),(83091,13,0),(50291,14,0),(50292,15,13),(83090,16,14),(50204,9,9),(50250,10,9),(50251,11,9),(50252,12,9),(50205,14,15),(50206,16,0),(81229,24,0),(50207,9,9),(50220,10,9),(50221,11,9),(50208,10,10),(50209,12,0),(81255,14,0),(50223,15,0),(50224,16,0),(50210,19,19),(50225,19,14),(50211,16,0),(51010,12,12),(51011,13,13),(81208,20,20),(81230,7,6),(50212,6,8),(81206,17,17),(81209,18,16),(81228,20,12),(83092,15,11),(83099,16,12),(83100,17,0),(61104,11,13),(61105,12,14),(61106,13,0),(51920,6,6),(51921,6,6);

INSERT IGNORE INTO `custom_character_skins` VALUES (61111,19,18),(61112,1,15),(81256,21,13);

UPDATE `spell_template` SET `script_name` = 'spell_item_skin_change_token' WHERE `entry` = 56053;
