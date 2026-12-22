# Review guide - MCM core

## What this is
A fork of the VMaNGOS 1.12.x server that adds a module layer (`modules/mod-*`, each built as a dynamic library, about 150 of them), a stable module interface, and a rows layer: creature and instance scripts live as database rows (`mod-tortoise-db-scripts`) and the data comes from the companion database repository. An installer builds the server, prepares the databases and boots it.

## Install a clean server
Needs this repository, the database repository (sibling checkout), a game client folder (or extracted data made with this core's extractors, data version 7.0; older data does not work), MariaDB/MySQL, and on Windows Visual Studio Build Tools + vcpkg. Exact commands and the questions to answer first are in `AGENTS.md`; in short:
1. `python tools/testlab_pipeline/make_config.py --os windows --root <root> --client-dir <client> --vcpkg-dir <vcpkg> --db-user <user> --out testlab.config.json`
2. Set `MCM_DB_PASSWORD` in the shell, run `Install-Testlab.ps1 -ConfigPath testlab.config.json -CheckOnly`, then without `-CheckOnly` (Linux: `setup-testlab.sh --config ... [--check-only]`).
3. The summary must end `RESULT: PASS` with every gate PASS.

## What to look at
- Module architecture: `modules/`, the loader and the interface (`docs/`, the interface repository).
- Hooks: where the core calls into modules (search `sModuleMgr` / hook headers).
- Rows layer: `modules/mod-tortoise-db-scripts` and the database repository's `sql/rows_package`.
- ABI: `src/game/Mcm/abi_layout.h` (the hash a module is checked with; API 1.80 added the loot structs) and `abi/`. Modules and TortoiseBots must be rebuilt against 1.80.
- Gates: `docs/INSTALLER-V2.md` section 3 lists every check the installer runs.

## Deliberately not included
The source-game data, the tools that converted it, and any built or converted world: a clean install is made from the vmangos base plus the rows package (`--world-source stock`, the default); the base data is the vmangos one. Internal planning and test-card material stay private.

## Feedback
Open a GitHub issue: what you ran, the exact command, and the relevant lines of `install_console.log`.
