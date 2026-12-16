# mcm-tortoise-vmangos-core

Private core repository for the MCM vmangos server: upstream Progressive Vanilla (`vmangos/core`) with the MCM core series and the optional module system. Core code carries no Turtle-specific logic; content lives in optional modules (the rows engine `modules/mod-tortoise-db-scripts` and the C++ modules under `modules/`). The companion database repository is `mcm-tortoise-vmangos-db`.

Remote: private GitLab `tortoise/mcm-tortoise-vmangos-core` (`main`). Do not push to GitHub or any public remote.

## Upstream pin and history

- Upstream base: `89a0aefe4dcf3d2de292bdff3b90391aaab3ecea` (`vmangos/core`, development; full upstream history is present).
- MCM series on `main`: the clean `mcm-1318-drift` rebase of 60 commits plus the post-drift core commits added 2026-12-16 (`9a9614b17` `.god`, `8dbe101b3` Lab seams/McmLab, `db54442a2` export list, `7af73a944` `McmSetSpellListTurtleTiming`; API minor 1.8). `git cherry` between the old drift branch and `mcm-world-hooks` shows only these 4 patch-distinct commits.
- `MCM-ADAPTER.md` is the module/core contract (identity, ABI, reserved blocks, hooks, registries).
- Neutrality status: tracked by board item **MCM-1324** (classification of every series commit as a/b/c and the neutrality switches); this README will list each commit's class there once that audit lands.

## Modules

- All module sources live under `modules/`; every module directory with a `src/` is discovered by CMake.
- `modules/mod-tortoise-db-scripts` - the rows engine (source branch `mcm-tortoise-db-scripts`, `b6b0cf196c1881969d24ba9ac2634b4fbbcd5f05`).
- `modules/mod-lab` - optional lab commands/seams (branch `mcm-lab`, `7d9043f73364dc3ed192b8209b841b841bad275b`): `.debug clock|timescale`, `.lab roll|pick`, `.trace mark|status`; lab-only, never a release requirement.
- C++ content modules - 105 Tortoise `mod-*` directories copied unchanged from the Tortoise core `modules/` folder at `c5a42880f`; `modules/mod-probe` and `modules/mod-real` are the MCM self-test modules carried by the core series.
- **C++ compatibility list:** `modules/COMPILES.txt` names only modules that build on this MCM core. Tested on 2026-12-16: **0 of 105** Tortoise modules compile (they target the Tortoise core API and are not ported); the list is empty and the rest stay NOT PORTED in the tree.
- Per-module origins are one line each in `modules/ORIGINS.md`. `TortoiseBots` is a separate repository and is not part of this core repo.
- `modules/README.md` documents module layout, configs, SQL auto-update and the `MCM_*` CMake helpers.

## Build choices

Requires a matching 64-bit Windows toolchain/dependencies of the vmangos core and CMake. Out-of-source Release build. The default is MCM only (`MODULES=disabled`). Global `MODULES=disabled|static|dynamic` sets the default for every discovered module; per-module overrides use `-DMODULE_<UPPER_NAME>=disabled|static|dynamic` (rows engine: `-DMODULE_MOD_TORTOISE_DB_SCRIPTS`). `-DMCM_CPP_COMPILES=ON` enables only the C++ modules named in `modules/COMPILES.txt` (currently none; all other modules stay disabled/not built).

1. **MCM only** (default; core without content modules):
   ```sh
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DMODULES=disabled
   cmake --build build --config Release --target mangosd realmd
   ```
2. **Rows** (core + rows engine only):
   ```sh
   cmake -S . -B build-rows -DCMAKE_BUILD_TYPE=Release -DMODULES=disabled -DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic
   cmake --build build-rows --config Release --target mangosd realmd mod_mod_tortoise_db_scripts
   ```
   (`static` links the rows engine into `mangosd` instead of producing `modules/mod-tortoise-db-scripts.dll`.)
3. **C++ selection** (core + only the compatibility list in `modules/COMPILES.txt`; currently 0 modules):
   ```sh
   cmake -S . -B build-cpp -DCMAKE_BUILD_TYPE=Release -DMODULES=disabled -DMCM_CPP_COMPILES=ON
   cmake --build build-cpp --config Release --target mangosd realmd
   ```
   The unselected Tortoise module folders are present but disabled: not compiled, not registered in the loader, not linked. With an empty `COMPILES.txt` this selection builds the core only; when a module is ported and listed, its `mod_<name>` target builds as a dynamic module.
4. **Both** (rows engine + C++ compatibility list):
   ```sh
   cmake -S . -B build-both -DCMAKE_BUILD_TYPE=Release -DMODULES=disabled -DMCM_CPP_COMPILES=ON -DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic
   cmake --build build-both --config Release --target mangosd realmd mod_mod_tortoise_db_scripts
   ```
   With the current empty `COMPILES.txt` this is equivalent to rows; the same command builds both once `COMPILES.txt` lists ported C++ modules. `mod-lab` is optional and enabled explicitly with `-DMODULE_MOD_LAB=dynamic` on lab worlds.

Built binaries go to `bin/Release/` (`mangosd.exe`, `realmd.exe`, dynamic modules in `bin/modules/Release/`). Module identity/ABI is checked at load time (`MCM-ADAPTER.md`); the core refuses a module built against a different API major/toolchain fingerprint.

## Companion repositories

- `../mcm-tortoise-vmangos-db` - the database repository (`sql/setup_databases.*`, `sql/create_databases.sql`, dated `sql/database_updates/`, `sql/wip_updates/`).
- `../mcm-tortoise-restoration-tool` (trt) - test runner and cards; `vmangos-attach` supports `vm*` database prefixes.
- `tools/extract_all.ps1` - one-command client-data extraction orchestrator (maps/DBC/cameras + vmaps + mmaps, stages A/B/C with timings and counts); copied here for MCM-1335.

## Status / license

Local working repository mirrored to the private GitLab `tortoise/mcm-tortoise-vmangos-core`; do not publish to GitHub without the director's explicit word. Upstream license files remain in the tree.
