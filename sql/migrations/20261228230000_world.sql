DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261228230000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261228230000');
-- Add your query below.


-- turtle-dump: on top
-- The red, green and black forms of the Evolving Ectoplasm (spells 7943, 7945, 7946) and the
-- night elf forms of the Lunar Festival Harbinger and Vendor (26383, 26384). VMaNGOS's rows.
INSERT INTO `creature_template` (`entry`, `patch`, `name`, `subname`, `level_min`, `level_max`, `faction`, `npc_flags`, `gossip_menu_id`, `display_id1`, `display_id2`, `display_id3`, `display_id4`, `display_scale1`, `display_scale2`, `display_scale3`, `display_scale4`, `display_probability1`, `display_probability2`, `display_probability3`, `display_probability4`, `display_total_probability`, `mount_display_id`, `speed_walk`, `speed_run`, `detection_range`, `call_for_help_range`, `leash_range`, `type`, `pet_family`, `rank`, `unit_class`, `xp_multiplier`, `health_multiplier`, `mana_multiplier`, `armor_multiplier`, `damage_multiplier`, `damage_variance`, `damage_school`, `base_attack_time`, `ranged_attack_time`, `holy_res`, `fire_res`, `nature_res`, `frost_res`, `shadow_res`, `arcane_res`, `trainer_type`, `trainer_spell`, `trainer_class`, `trainer_race`, `loot_id`, `pickpocket_loot_id`, `skinning_loot_id`, `gold_min`, `gold_max`, `spell_list_id`, `pet_spell_list_id`, `spawn_spell_id`, `totem_spell_id`, `auras`, `ai_name`, `movement_type`, `inhabit_type`, `civilian`, `racial_leader`, `equipment_id`, `trainer_id`, `vendor_id`, `mechanic_immune_mask`, `school_immune_mask`, `immunity_flags`, `static_flags1`, `static_flags2`, `flags_extra`, `script_name`) VALUES
(5776,0,'Evolving Ectoplasm (Red)',NULL,17,18,14,0,0,4267,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1.14286,20,5,0,10,0,1,1,1,3,1,1,2.8,0.14,0,2000,2000,0,0,0,0,0,0,0,0,0,0,3640,3640,0,0,0,0,0,0,0,NULL,'',1,3,0,0,0,0,0,0,0,0,0,0,0,''),
(5777,0,'Evolving Ectoplasm (Green)',NULL,17,18,14,0,0,2568,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1.14286,20,5,0,10,0,1,1,1,3,1,1,2.8,0.14,0,2000,2000,0,0,0,0,0,0,0,0,0,0,3640,3640,0,0,0,0,0,0,0,NULL,'',1,3,0,0,0,0,0,0,0,0,0,0,0,''),
(5778,0,'Evolving Ectoplasm (Black)',NULL,17,18,14,0,0,4535,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1.14286,20,5,0,10,0,1,1,1,3,1,1,2.8,0.14,0,2000,2000,0,0,0,0,0,0,0,0,0,0,3640,3640,0,0,0,0,0,0,0,NULL,'',1,3,0,0,0,0,0,0,0,0,0,0,0,''),
(15899,7,'Lunar Festival Vendor','',55,55,35,4,0,15870,0,0,0,1,0,0,0,0,0,0,0,0,0,1,1.14286,18,5,0,7,0,0,8,1,1,1,1,4,0.14,0,2000,2000,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'','',0,3,0,0,0,0,0,0,0,0,524288,0,0,''),
(15900,7,'Lunar Festival Harbinger','',55,55,35,3,6918,15871,0,0,0,1,0,0,0,0,0,0,0,0,0,1,1.14286,18,5,0,7,0,0,8,1,1,1,1,4,0.14,0,2000,2000,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'','',0,3,0,0,0,0,0,0,0,0,524288,0,0,'');


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
