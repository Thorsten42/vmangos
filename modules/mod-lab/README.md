# mod-lab

Chat commands for a test world: a decision clock, a timer scale, forced random draws and target picks, and trace marks. A release world does not load this module. The core carries only the seams these commands move (`src/game/Mcm/McmLab.h`), each with a release default (scale 1, clock offset 0, no forced draws), so a world without mod-lab behaves as it always did.

## Commands

| command | security | console | what it does |
|---|---|---|---|
| `.debug clock show` | administrator | yes | prints the real clock and the decision clock with its offset |
| `.debug clock offset <seconds>` | administrator | yes | shifts the decision clock; whole minutes, -34560000..34560000 s (400 days). Logs `Decision clock offset <s> s` and wakes the game event update on the next world tick |
| `.debug clock clear` | administrator | yes | offset back to 0 |
| `.debug timescale set <factor>` | administrator | yes | event AI timers and script delays run `<factor>` times faster, 0.01..1000 (10 = ten times faster). Logs `Lab timer scale <f>` |
| `.debug timescale clear` | administrator | yes | factor back to 1 |
| `.debug timescale show` | administrator | yes | prints the factor |
| `.lab roll force <entry> <lo> <hi> <value> [uses]` | administrator | yes | the next `uses` (default 1) draws of exactly (`lo`, `hi`) made inside the AI update or script run of creature `entry` return `value`, clamped into the range. Each fired force logs `LABROLL fired roll <entry> <lo>-<hi> -> <value>` |
| `.lab roll list` | administrator | yes | the forced rolls and picks with the uses left |
| `.lab roll clear [entry]` | administrator | yes | drops the rows of `entry`, or every row of both tables |
| `.lab pick force <entry> <player> [uses]` | administrator | yes | the next `uses` random attack-target picks of creature `entry` return the suitable player with that name (case-insensitive). Each fired force logs `LABROLL fired pick <entry> 0-<n> -> <name>` |
| `.trace on` / `.trace off` | administrator | yes | switches the server trace (one TSV file per dungeon or raid instance) on or off; answers the status text. `.reload config` never switches a running trace off |
| `.trace status` | developer | yes | the status text: on or off, the directory, the maps traced |
| `.trace mark <text>` | developer | no | a `mark` line in the trace of the map the GM stands in; answers `trace mark <text> \| map <id> instance <id> file <name>` (`\|` in the text shows as `/`), `trace is off`, or `trace mark: map <id> is not traced` |
| `.trace state [<entry>\|g<guid>] ...` | developer | no | one JSON (build, d6 row, modules, map, kills, the named creatures) in numbered chat pieces |
| `.trace scene <entry>\|g<guid> [clear=trash\|none] [fresh=1] [r=<yd>] [dist=<yd>] [party=0]` | administrator | no | brings the GM (and his group) to the target's dungeon spot, optionally in a new instance, and despawns the trash around it |
| `.trace clear [r=<yd>] [<x> <y> [<z>]]` | administrator | no | despawns the hostile trash around a point; bosses, their groups and links stay |
| `.trace at creature\|creature_entry\|gameobject\|gameobject_entry <n> [dist=<yd>]` | developer | no | teleports the GM next to the live object, else to its DB spawn |
| `.lab castfail <entry> <spell> <word> [n]`, `clear`, `list` | administrator | yes | the next `n` cast attempts of that creature with that spell are refused with `word` without a Spell being built |
| `.lab loot` | administrator | no | prints canbelooted, dynflags and recipient of the selected creature |
| `.lab walk <x> <y> <z> [back_s]`, `stop` | administrator | no | the selected player (a bot) walks a real spline, optionally to and fro |

## State commands for lab checks

Opt-in GM commands that bring a character into a state no ordinary command reaches; each acts on the selected player, else on the GM's own character, and logs a `LABSTATE` line.

| command | what it does |
|---|---|
| `.lab honor set <n>` | the spendable honor of mod-custom-merchant to exactly `n` (its own `.merchantcurrency` only adds); needs that module |
| `.lab durability <percent>` | every equipped item to that percent of its maximum durability through `Player::DurabilityPointsLoss`; does nothing while the core's durability loss is off (the reply says so) |
| `.lab refund <itemId>` | calls `Player::RemoveTransmogsToItem(itemId)`, which fires `MCM_HOOK_PLAYER_REMOVE_TRANSMOGS_TO_ITEM` at the modules, as a refund or buyback does |
| `.lab bot on [roles=<mask>] [door=<trigger>]` / `off` / `show` / `roles` (prints what the LFG role check counts the player with) | declares the player a module-managed bot for the core's bot seams (API 1.78/1.79, no TortoiseBots needed): releasing the spirit inside a dungeon revives just inside the entrance (`MCM_HOOK_BOT_REPOP_ENTRANCE`, `door` = another registered entrance into the map); `roles` (1 tank, 2 healer, 4 damage) replace the class roles in the LFG queue and in `Group::CalculateLFGRoles` (`IsManagedBot` / `GetBotRoles`). Logs `LABSTATE bot ...` |

## Per instance (`here`)

`.debug timescale set|clear`, `.lab roll force|clear`, `.lab pick force` and `.lab castfail ... | clear` take a trailing word `here`: the knob then holds only in the map instance the GM stands in (API 1.76, `McmLabInstanceKey`). Without `here` a knob is global as before, and nothing changes for a run that never says `here`. Rules:

- An instance's own rows and scale win over the global ones (rows of the instance are tried first, then the global rows). The instance's rows and scale go with the instance when it is destroyed.
- `clear` without `here` drops only the global rows, `clear here` only the rows of the GM's instance; another instance's rows stay.
- The old-style `McmLabRollScope(entry)` constructor names no instance, so a `here` row never fires inside it; scopes made with `McmLabRollScope(entry, map)` do.
- `here` on a continent scopes the whole continent, for every player on it.
- An empty dungeon that unloads and is recreated under the same saved id is a new instance for the lab: its knob is gone, issue `here` again.
- `.lab pick force <entry> <name> [here]`: a player whose name is `Here` is read as the word, not as the name.
- The C++ boss timers of mod-naxxramas and mod-stratholme (`LabScale.h` in each module) still follow the global scale only; creature event AI, script delays, the script schedule and the mod-tortoise-db-scripts script commands follow the instance scale.
- The core resets the lab hooks when `mod-lab` is unloaded while the server runs; loading it again installs them again.
- After `module unload mod-lab` the core keeps the scales that were set (global and per instance) and keeps applying them, but the `.debug timescale` and `.lab` commands are gone until the module is loaded again.

Forced rows are kept in memory only; a restart clears them. When the module loads it installs its hooks into the core and logs `[mod-lab] module loaded: .lab, .trace, .debug clock|timescale.` .

## What each seam reaches on this core

| seam | read by | not reached |
|---|---|---|
| decision clock (`McmLabLocalTime`) | conditions of type `CONDITION_LOCAL_TIME` | the game event schedule (`GameEventMgr` uses the real clock), any other `time()` / `localtime()` caller |
| timer scale (`McmLabScaled`) | creature event AI timers, script step delays and the map's script schedule | C++ boss AI timers, spell durations, respawn times |
| roll scope (`McmLabRollScope`) | `urand` / `irand` called inside a creature's `UpdateAI` and inside a script command whose source is a creature | draws outside those two scopes |
| pick hook (`McmLabTryForcePick`) | `Creature::SelectAttackingTarget` | other target selections |

## Configuration

`conf/mod-lab.conf.dist`, copied as `mod-lab.conf` into the module config directory:

| key | default | meaning |
|---|---|---|
| `ServerTrace.Enable` | 0 | 1 = the server trace and the test mechanics that share its switch are on from the start (`.trace on` switches the trace later; the mechanics follow the key only) |
| `ServerTrace.Dir` | `<LogsDir>/trace/` | the directory of the trace files |
| `ServerTrace.BossEntries` | none | extra creature entries counted as bosses |
| `ServerTrace.OutdoorMaps` | 1 | 1 = non-instance (continent) maps are traced like instances; 0 = instance maps only |
| `mod-lab.Enable` | 1 | 0 = the module registers nothing (no commands, no hooks, the seams keep their release defaults) and logs `[mod-lab] disabled by mod-lab.Enable: no commands registered.` instead of the load line |

## Supported on this (vmangos) build

The lab module of the TWoW core has more commands. This table is what the vmangos build registers (`src/mod-lab.cpp`):

| command | vmangos build | note |
|---|---|---|
| `.debug clock show`, `offset`, `clear` | yes | moves `CONDITION_LOCAL_TIME` only (see above) |
| `.debug timescale set`, `clear`, `show` | yes | |
| `.lab roll force`, `list`, `clear` | yes | |
| `.lab pick force` | yes | |
| `.trace on`, `off`, `status`, `mark`, `state`, `scene`, `clear`, `at` | yes | the server trace; needs the core's trace seam (`ServerTrace.h`) |
| `.lab castfail`, `.lab loot`, `.lab walk` | yes | |
| `.lab instance done $slot` | yes | through `MCM_HOOK_LAB_ENCOUNTER` (module to module); answered by the rows instance data (mod-tortoise-db-scripts, `instance_hook_script` event 5) |
| `.lab victor kills`, `.lab selector` | no | the core has no seam for them |

## Layout

- `src/mod-lab.cpp`: the command tables and the start-up script; `src/lab_roll.*`: the force tables and the two hooks; `src/lab_trace.*`: the server trace sink (the core's `ITraceSink`); `src/lab_trace_test.cpp`: `.trace state|scene|clear|at` and the other test mechanics.
- `conf/mod-lab.conf.dist`: module config defaults.
- `data/sql/{auth,character,world}`: empty.
- `mod-lab.cmake`: optional CMake hooks (none used).

## Build

```sh
cmake -S . -B build -DMODULES=static
cmake -S . -B build -DMODULES=dynamic
cmake -S . -B build -DMODULE_MOD_LAB=static
```

The exact per-module cache variable is printed by CMake during configuration. `Addmod_labScripts()` is called by the generated module loader.
