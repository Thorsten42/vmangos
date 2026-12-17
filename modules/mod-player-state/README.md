# mod-player-state (local only, not for the core)

TortoiseWoW keeps per-character variables (`character_variables`) and four saved talent specializations
(`character_spell_dual_spec`) as members of `Player`. The MCM core has neither, so this module owns them.

- State lives in the player's keyed module data (`McmObjectData`, key `mod-player-state.state`); it is loaded at
  login and the changed variables are written at the player's save (`OnSave`). Saving a spec writes its rows at once.
- `src/mod_player_state_api.h` is the API for other modules (header only, include it by relative path):
  `GetPlayerVariable`, `SetPlayerVariable`, `GetPlayerVariableInt`, `HasSavedTalentSpec`, `SpecTalentPoints`,
  `SaveTalentSpec`, `ActivateTalentSpec`, and the `PlayerVariables` ids of Tortoise.
- Free respec: the variable `FreeTalentResets` (4) greater than 0 makes the talent reset free through the core hook
  `MCM_HOOK_PLAYER_RESPEC_COST`; each such reset takes one off (`OnTalentsReset`).
- `mod-player-state.Enable = 0`: nothing is registered, variables are not saved, no free respec.
- The tables are created at registration if missing (`data/sql/characters`).

A saved spec at the highest level that spent fewer talent points than the character has is dropped at login, with a
chat line (as Tortoise does). The Tortoise range check `< 1 && > 4` is written `< 1 || > 4` here.
