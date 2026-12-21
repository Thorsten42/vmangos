-- 47: the table of the upstream script classes the module frees at start-up (TortoiseDbScripts.DropLegacyScripts):
-- `mcm_drop_legacy_script` names them (creature template -> no script, EventAI). Its rows are content and come with the rows package (47_legacy_shadow_rows.sql).
CREATE TABLE IF NOT EXISTS `mcm_drop_legacy_script` (`script_name` varchar(64) NOT NULL, `comment` varchar(255) NOT NULL DEFAULT '', PRIMARY KEY (`script_name`)) ENGINE=InnoDB DEFAULT CHARSET=utf8;
