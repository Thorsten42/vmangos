# mcm-tortoise-vmangos-core

Private local core repository for the MCM vmangos server: upstream Progressive Vanilla (`vmangos/core`) with the MCM core series and the optional module system. Core code carries no Turtle-specific logic; content lives in optional modules (the rows engine `modules/mod-tortoise-db-scripts` and the C++ modules under `modules/`). The companion database repository is `mcm-tortoise-vmangos-db`.

Status: local only, not pushed anywhere. The remote (private GitLab) waits for the director's word and namespace.

## Upstream pin and history

- Upstream base: `89a0aefe4dcf3d2de292bdff3b90391aaab3ecea` (`vmangos/core`, development; full upstream history is present, 7513 commits).
- MCM series: 60 commits on top of the pin, branch `main` (the clean `mcm-1318-drift` rebase; `7cf38f1c7` MapExtractor MVER 19 fix is included).
- `MCM-ADAPTER.md` is the module/core contract (identity, ABI, reserved blocks, hooks, registries).
- Neutrality status: tracked by board item **MCM-1324** (classification of every series commit as a/b/c and the neutrality switches); this README will list each commit's class there once that audit lands.

## Modules

- All module sources live under `modules/`; every module directory with a `src/` is discovered by CMake.
- `modules/mod-tortoise-db-scripts` - the rows engine (developer branch `mcm-tortoise-db-scripts`, `b6b0cf196c1881969d24ba9ac2634b4fbbcd5f05`).
- `modules/mod-lab` - optional lab commands/seams (branch `mcm-lab`, `7d9043f73364dc3ed192b8209b841b841bad275b`): `.debug clock|timescale|instancedata`, `.lab roll|pick`, `.trace mark|status`; only for lab worlds, never a release requirement.
- C++ content modules - copied unchanged from the Tortoise core `modules/` folder at `c5a42880f`; `modules/templates` and `modules/mod-probe` / `modules/mod-real` are the module scaffolding and self-test modules carried by the MCM series.
- Per-module origins are one line each in `modules/ORIGINS.md`. `TortoiseBots` is a separate repository and is not part of this core repo.
- `modules/README.md` documents module layout, configs, SQL auto-update and the `MCM_*` CMake helpers.

## Build choices

Requires a matching 64-bit Windows toolchain/dependencies of the vmangos core (see upstream docs) and CMake. Out-of-source Release build; `-DMODULES=disabled` builds the core without any module, global `dynamic`/`static` sets the default for every discovered module, and each module can be overridden with `-DMODULE_<UPPER_NAME>=disabled|static|dynamic` (for `mod-tortoise-db-scripts`: `-DMODULE_MOD_TORTOISE_DB_SCRIPTS=...`).

1. **MCM only** (core without content modules):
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
3. **C++ modules** (core + C++ content modules, without the rows engine or optional self-tests):
   ```sh
   cmake -S . -B build-cpp -DCMAKE_BUILD_TYPE=Release -DMODULES=dynamic -DMODULE_MOD_TORTOISE_DB_SCRIPTS=disabled -DMODULE_MOD_LAB=disabled -DMODULE_MOD_PROBE=disabled -DMODULE_MOD_REAL=disabled
   cmake --build build-cpp --config Release --target mangosd realmd
   ```
   Individual modules can be turned off/on with `-DMODULE_<UPPER_NAME>=disabled|static|dynamic`.
4. **Both** (core + rows engine + C++ modules, the normal full lab shape):
   ```sh
   cmake -S . -B build-both -DCMAKE_BUILD_TYPE=Release -DMODULES=dynamic
   cmake --build build-both --config Release --target mangosd realmd
   ```
   Use `-DMODULES=static` for a statically linked core; `mod-lab` stays optional and is normally disabled on release worlds.

Built binaries go to `bin/Release/` (`mangosd.exe`, `realmd.exe`, dynamic modules in `bin/modules/Release/`). Module identity/ABI is checked at load time (`MCM-ADAPTER.md`); the core refuses a module built against a different API major/toolchain fingerprint.

## Companion repositories

- `../mcm-tortoise-vmangos-db` - the database repository (`sql/setup_databases.*`, `sql/create_databases.sql`, dated `sql/database_updates/`, `sql/wip_updates/`).
- `../mcm-tortoise-restoration-tool` (trt) - test runner and cards; `vmangos-attach` supports `vm*` database prefixes.
- Worlds/lab data and client extractors are local lab assets, not part of this repository.

## Status / license

This is a local working repository; do not publish or push without the director's explicit word. Upstream license files remain in the tree.
