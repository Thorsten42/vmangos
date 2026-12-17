# mod-challenge-modes

The TortoiseWoW challenge modes (Slow & Steady, Exhaustion, War, Hardcore, Vagrant's Endeavor, Boaring Adventure,
Traveling Craftmaster, Level One Lunatic, Path of the Brewmaster, Trial of Heroism). A challenge is on while the
character knows its spell (50000, 50004, 50008, 50014, 50071, 57738, 57736, 57746, 57846). Hardcore is the core's
mortality status: `HasChallenge(player, CHALLENGE_HARDCORE)` is `Player::IsHardcore()`; create-screen bit 0 calls
`Player::SetupHardcoreMode()`, the same path as the Mysterious Stranger (mod-hardcore).

Needs mod-player-state (its table `character_variables` holds the pending create-screen mask). No SQL of its own.

- API for other modules: `src/mod_challenge_modes_api.h` (`Challenges`, `ChallengeSpells`, `HasChallenge(player, CHALLENGE_X)`).
- Core hooks used: `MCM_HOOK_CHAR_CREATE_EXTRA` (the mask the client sends after the outfit byte), `MCM_HOOK_PLAYER_XP_RATE`
  (with the group share, mode 2), `MCM_HOOK_PLAYER_QUEST_XP`, `MCM_HOOK_PLAYER_EXPLORE_XP`, `MCM_HOOK_PLAYER_REST`,
  `MCM_HOOK_UNIT_KILLED`, `MCM_HOOK_PLAYER_PVP_STATE`, `MCM_HOOK_PLAYER_CAN_EQUIP`; `OnGiveXP`, `OnLevelChanged`, `OnLogin`.
- Rules: Slow & Steady 0.5x XP, no Rate.XP.Kill / Rate.XP.Quest and 5% of a level lost on a death not caused by a player
  (outside battlegrounds); War 1.2x kill, group, quest and exploration XP and PvP always on; Exhaustion keeps the rest pool empty;
  Heroic quest XP only from quests 3+ levels above; Brewmaster XP only while smashed; Heroic stops
  at level 58 (only mobs 3+ levels above give XP), Boaring XP only from boars; Craftmaster / Vagrant equip rules.
- Open (not ported): the double weapon skill of exhaustion, the Lunatic level override of dungeon entrances
  (maps 36, 43, 389, 822), the battleground ban, titles and reward mails.
- Conf: `mod-challenge-modes.Enable`, `.SlowXpFactor`, `.WarXpFactor`, `.HeroicMaxLevel`.
