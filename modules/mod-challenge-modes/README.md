# mod-challenge-modes

The TortoiseWoW challenge modes (Slow & Steady, Exhaustion, War, Hardcore, Vagrant's Endeavor, Boaring Adventure,
Traveling Craftmaster, Level One Lunatic, Path of the Brewmaster, Trial of Heroism). A challenge is on while the
character knows its spell (50000, 50004, 50008, 50014, 50071, 57738, 57736, 57746, 57846). Hardcore is the core's
mortality status: `HasChallenge(player, CHALLENGE_HARDCORE)` is `Player::IsHardcore()`; create-screen bit 0 calls
`Player::SetupHardcoreMode()`, the same path as the Mysterious Stranger (mod-hardcore).

Needs mod-player-state (its table `character_variables` holds the pending create-screen mask). No SQL of its own.

- API for other modules: `src/mod_challenge_modes_api.h` (`Challenges`, `ChallengeSpells`, `HasChallenge(player, CHALLENGE_X)`).
- Core hooks used: `MCM_HOOK_CHAR_CREATE_EXTRA` (the mask the client sends after the outfit byte), `MCM_HOOK_PLAYER_XP_RATE`,
  `MCM_HOOK_PLAYER_PVP_STATE`, `MCM_HOOK_PLAYER_CAN_EQUIP`; `OnGiveXP`, `OnLevelChanged`, `OnLogin`.
- Rules: Slow & Steady 0.5x XP and no Rate.XP.Kill; War 1.2x XP and PvP always on; Brewmaster XP only while smashed; Heroic stops
  at level 58 (only mobs 3+ levels above give XP), Boaring XP only from boars; Craftmaster / Vagrant equip rules.
- Open (not ported): exhaustion effects (no rested XP, double weapon skill), the Lunatic level override of dungeon entrances
  (maps 36, 43, 389, 822), the battleground ban, titles and reward mails.
- Conf: `mod-challenge-modes.Enable`, `.SlowXpFactor`, `.WarXpFactor`, `.HeroicMaxLevel`.
