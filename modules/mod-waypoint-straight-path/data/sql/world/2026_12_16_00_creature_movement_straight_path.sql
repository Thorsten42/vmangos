-- the column is the module's own: nodes with straight_path = 1 are walked without the navmesh
ALTER TABLE `creature_movement` ADD COLUMN IF NOT EXISTS `straight_path` tinyint(1) unsigned NOT NULL DEFAULT 0;
