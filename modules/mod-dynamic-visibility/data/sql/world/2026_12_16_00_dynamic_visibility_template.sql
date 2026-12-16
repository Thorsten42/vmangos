CREATE TABLE IF NOT EXISTS `dynamic_visibility_template` (
  `area_id` int(10) unsigned NOT NULL,
  `min_vis_distance` int(10) unsigned NOT NULL,
  `max_vis_distance` int(10) unsigned NOT NULL,
  `decrease_tick_diff` int(10) unsigned NOT NULL,
  `increase_tick_diff` int(10) unsigned NOT NULL,
  PRIMARY KEY (`area_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
