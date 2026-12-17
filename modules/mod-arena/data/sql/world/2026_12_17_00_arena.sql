-- mod-arena: the Blood Ring arena template (battleground type 4, map 26), three against three, levels 0-60
-- (only level 60 can queue). Marks: 29129 winner (spell script: quest 41110 "Victory in Blood Ring"), 29128 loser.
-- Start locations: WorldSafeLocs.dbc 154 (Alliance) and 157 (Horde), both on map 26; the module puts the
-- players on the exact arena points with their facing when a match is made.
DELETE FROM `battleground_template` WHERE `id` = 4;
INSERT INTO `battleground_template` (`id`, `patch`, `min_players_per_team`, `max_players_per_team`, `min_level`, `max_level`, `alliance_win_spell`, `alliance_lose_spell`, `horde_win_spell`, `horde_lose_spell`, `alliance_start_location`, `horde_start_location`, `player_loot_id`) VALUES
(4, 0, 3, 3, 0, 60, 29129, 29128, 29129, 29128, 154, 157, 0);
