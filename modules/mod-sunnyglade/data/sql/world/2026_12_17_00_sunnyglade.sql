-- mod-sunnyglade: the Sunnyglade Valley template (battleground type 5, map 27), 6 to 20 per team, levels 51-60.
-- Start locations: WorldSafeLocs.dbc 130 (Alliance base) and 131 (Horde base); the module
-- sends the dead to 132/133 (the team graveyards) while the match runs.
DELETE FROM `battleground_template` WHERE `id` = 5;
INSERT INTO `battleground_template` (`id`, `patch`, `min_players_per_team`, `max_players_per_team`, `min_level`, `max_level`, `alliance_win_spell`, `alliance_lose_spell`, `horde_win_spell`, `horde_lose_spell`, `alliance_start_location`, `horde_start_location`, `player_loot_id`) VALUES
(5, 0, 6, 20, 51, 60, 0, 0, 0, 0, 130, 131, 0);

-- the battleground texts (start messages, tower names, node messages)
DELETE FROM `mangos_string` WHERE `entry` BETWEEN 10051 AND 10063;
INSERT INTO `mangos_string` (`entry`, `content_default`) VALUES
(10051, 'The battle for Sunnyglade Valley begins in 1 minute.'),
(10052, 'The battle for Sunnyglade Valley begins in 30 seconds. Prepare yourselves!'),
(10053, 'Let the battle for Sunnyglade Valley begin!'),
(10054, 'The %s has taken %s'),
(10055, '$n has defended %s'),
(10056, '$n has assaulted %s'),
(10057, '$n claims %s! If left unchallenged, the %s will control it in 1 minute!'),
(10058, 'Past grudges led you to your failure, what a waste...'),
(10059, 'The timeway been changed and we were unable to find which events shifted it, and now it will take unpredictable effect.'),
(10060, 'The final battle is at hand, heroes. Join the fray and locate the hidden agents of the Infinite Dragonflight amongst your enemies!'),
(10061, 'Gladeshire Tower'),
(10062, 'Gol\'Dregar Tower'),
(10063, 'Fort Valiance');
