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
| `.trace mark <text>` | developer | no | writes `TRACE MARK map <id>: <text>` into the console log |
| `.trace status` | developer | yes | answers `trace is off (mod-lab writes marks to the console only)` |

Forced rows are kept in memory only; a restart clears them. On start-up the module installs its two hooks into the core and logs `[mod-lab] module loaded: .lab, .debug clock|timescale.` (the line does not name `.trace`, which is registered as well).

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
| `mod-lab.Enable` | 1 | 0 = the module registers nothing (no commands, no hooks, the seams keep their release defaults) and logs `[mod-lab] disabled by mod-lab.Enable: no commands registered.` instead of the load line |

## Supported on this (vmangos) build

The lab module of the TWoW core has more commands. This table is what the vmangos build registers (`src/mod-lab.cpp`):

| command | vmangos build | note |
|---|---|---|
| `.debug clock show`, `offset`, `clear` | yes | moves `CONDITION_LOCAL_TIME` only (see above) |
| `.debug timescale set`, `clear`, `show` | yes | |
| `.lab roll force`, `list`, `clear` | yes | |
| `.lab pick force` | yes | |
| `.trace mark` | yes, console line only | no server trace on this core |
| `.trace status` | yes, always "off" | |
| `.trace on`, `off`, `state`, `scene`, `clear`, `at` | no | |
| `.lab instance done`, `.lab victor kills`, `.lab castfail`, `.lab selector`, `.lab loot`, `.lab walk` | no | |

## Layout

- `src/mod-lab.cpp`: the command tables and the start-up script; `src/lab_roll.*`: the force tables and the two hooks.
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
