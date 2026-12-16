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

## Client data extraction

The client-data extractors live in `contrib/`: `extractor` (`MapExtractor`), `vmap_extractor` (`VMapExtractor`), `vmap_assembler` (`VMapAssembler`), and `mmap` (`MoveMapGenerator`). Configure with `-DBUILD_EXTRACTORS=ON` (default OFF) and build those targets; they output to `bin/Release/` alongside the server. The MCM series commits include the Turtle patch archive list (`patch.MPQ`, `patch-2..9.MPQ`, highest patch wins) and the MVER 19 acceptance for the eight Azeroth ADTs (`0dcea6abb`, patch-identical to `7cf38f1c`).

- **Client folder:** `C:/WOW/1.18.1-7272-Hotfix-2026-04-12` (Turtle 1.18.1, build 7272; `Data/` holds `patch.MPQ` + `patch-2..9.MPQ`). Read-only: the extractor only reads the client and writes the output folder.
- **Run all stages (A maps/DBC/cameras + raw vmaps, B vmap assembly, C mmaps):**
  ```powershell
  powershell -NoProfile -ExecutionPolicy Bypass -File tools\extract_all.ps1 `
    -ClientDir C:\WOW\1.18.1-7272-Hotfix-2026-04-12 `
    -OutputDir C:\WOW\mcm\p5-extract-<date> `
    -Flags "-f 1 -h 1" -Threads 14 `
    -ExtractorDir <path-to-this-repo>\bin\Release
  ```
  Build the four extractor targets (`MapExtractor VMapExtractor VMapAssembler MoveMapGenerator`) with `BUILD_EXTRACTORS=ON` first; they are written to `bin/Release`.
  Stage A runs MapExtractor and VMapExtractor in parallel; stage C runs MoveMapGenerator with all threads. Fresh timing on the lab (14 threads): A ~1 min, B ~50 s, C ~29 min, total ~31 min.
- **Expected fresh-run folders and counts** (`1.18.1-7272`, `-f 1 -h 1`): `dbc/` **158** files; `maps/` **2805** files (`MAPSz1.4`); `Cameras/` **13** files; `vmaps/` **6940** files (57 `.vmtree`, 1573 `.vmtile`, 5309 `.vmo`, `temp_gameobject_models`; format `VMAP_7.0`); `mmaps/` **2029** files (56 `.mmap` map headers, 1973 `.mmtile`, including transport `go*.mmtile`). `work/` keeps stage logs and `mmapwork/` the stage-C junctions.
- **Core `DataDir` layout:** `mangosd` appends the client build folder (`5875/`) to `DataDir`. Expose the extracted sets as `<DataDir>/5875/{dbc,maps,vmaps,mmaps}` (directory junctions are fine; the lab clean world uses `C:/WOW/mcm/p5-extract-20261216-script` with junctions under `5875/`).
- **Data check:** compare the fresh output with the old Turtle reference (`C:/WOW/data - pro 1.18.2_7272` by default):
  ```powershell
  python tools\vmangos_data_check.py --new C:\WOW\mcm\p5-extract-<date> --old "C:\WOW\data - pro 1.18.2_7272"
  ```
  Expected gate: `[gate] PASS`; DBC 158/158 identical; maps 2805 names, old-only 0, new-only 0, identical 1877, differ 928 (liquid block only: 640 `liquid:size`, 288 `liquid:data`, 0 real-diff); vmaps 6940 (57 vmtrees present; `VMAP_6.0` -> `VMAP_7.0` format change; 19 new-only names); mmaps 2029 (56/56 map headers present; transport names `go*.mmtile` instead of old `go*.mmap`; old-only regular tiles reported).
- **Known issue — 5 encrypted blocks:** the 1.18.1 archives carry 5 MPQ blocks flagged `0x30000` (`ENCRYPTED | FIX_KEY`): one in `patch-4`, two in `patch-8`, two in `patch-9`. They are probably `(listfile)`/`attributes`, not payload used by extraction; libmpq decrypts with the filename key if read. The data check does not cover them and they are not a blocker (fresh extraction yields all 2805 maps and 158 DBC).

## Running a world from a fresh clone (plain or rows)

`tools/testlab_pipeline/Install-Testlab.ps1 -ConfigPath <testlab.config.json>` automates the steps below on Windows (selection contract, clone/build, extraction, database setup/backup, templates, first account, start; `setup-testlab.sh` is the Linux twin, written NOT RUN; see `tools/testlab_pipeline/README.md` and `selection.contract.md`). The manual steps remain:

1. **Create the databases** from the companion repository:
   ```powershell
   powershell -File ..\mcm-tortoise-vmangos-db\sql\setup_databases.ps1 `
     -DbHost 127.0.0.1 -Port 3306 -User <privileged-user> -Password <password> `
     -Prefix <prefix> -MySQL C:\path\to\mysql.exe
   ```
   The user must have server-level `CREATE`/`DROP` and database `ALTER`/`INDEX`/`INSERT` privileges (the lab `mangos` user on port 3306 only has per-prefix `tw_*`/`w1_*`/`w2_*`/`t1_*` grants; `root` was used for the clean pass). The result is `<prefix>` (world), `<prefix>_characters`, `<prefix>_logon`, `<prefix>_logs`. `-MySQL` is needed when the MariaDB client is not on `PATH`. Some tools accept only certain prefixes (the test runner accepts `vm*` for clean worlds).
Apply core world migrations whose timestamp is not yet recorded in `<prefix>.migrations` (the core refuses to start when one is missing; on the current base snapshot only `sql/migrations/20261216120000_world.sql` is new, adding `module_string` and `module_string_locale`):
```powershell
mysql -h127.0.0.1 -P3306 -u<user> -p<password> <prefix> < sql\migrations\20261216120000_world.sql
```
2. **Rows layer (rows/both selections):** apply the module hook tables, then the import package:
   ```powershell
   mysql -h127.0.0.1 -P3306 -u<user> -p<password> <prefix> < modules\mod-tortoise-db-scripts\sql\module_tables.sql
   python modules\mod-tortoise-db-scripts\sql\import\apply.py --db <prefix> --host 127.0.0.1 --port 3306 --user <user> --password <password> --mysql C:\path\to\mysql.exe
   ```
   Expected: `PACKAGE PASS` with `conditions 6704`, `generic_scripts 99588`, `mcm_condition_map 267`. The plain (MCM-only) selection does not need this step.
3. **World folder:** create `<server>/{bin,etc,logs}`; copy `bin/Release/mangosd.exe` and `realmd.exe` (plus `modules/mod-tortoise-db-scripts.dll` under `bin/modules/` for rows) into `bin/`. CMake's `install` step packages the runtime DLLs; a plain build does not: copy `libeay32.dll` and `libmySQL.dll` next to the exes from `dep/windows/lib/x64_release/` (or a matching existing server `bin`). Copy `build/src/mangosd/mangosd.conf.dist` to `etc/mangosd.conf` and `src/realmd/realmd.conf.dist.in` to `etc/realmd.conf`; edit both `LogsDir` to `<server>/logs`, `DataDir` to the extraction root from the section above (the core appends `5875/`), the database connection lines to `<host>;<port>;<user>;<password>;<prefix[_logon]>`, `WorldServerPort`, and `RealmServerPort` to free ports, and set `SkipCinematics = 1` in `mangosd.conf`. In `realmd.conf` add `VanillaLayoutMaxBuild = 7272` for the 1.18.1 (build 7272) client.
4. **Logon rows:** insert the `realmlist` row (`address=127.0.0.1`, `port=<world port>`, `icon=1`, `realmflags=0`, `timezone=1`, `allowedSecurityLevel=0`, `realmbuilds='5875 6005 6141  7272'`) and the build 7272 `allowed_clients` row (`major_version=1`, `minor_version=18`, `bugfix_version=1`, `hotfix_version=''`, `build=7272`, `os='Win'`, `platform='x86'`, integrity hash `95EDB27C7823B363CBDDAB56A392E7CB73FCCA20`). **First account and character creation is not shipped yet (MCM-1320 content gap):** the clean acceptance pass seeded `VM10_01`/`One` by copying the account and character rows from the existing clean lab database.
5. **Start** from `bin/` with `mangosd.exe -c ..\etc\mangosd.conf` and `realmd.exe -c ..\etc\realmd.conf` (or a small wrapper that sets logs/PATH). Expected boot log: `MCM ABI ... api=1.13` (current core), `Loaded dynamic module mod-tortoise-db-scripts` (rows), and `World initialized.`. The test runner's attach mode expects a `logs/server_<YYYY-MM-DD_HH-MM-SS>.log` file next to `Server.log`; a bare start writes only `Server.log`, so save a hardlink (`New-Item -ItemType HardLink`) for card runs.

## Companion repositories

- `../mcm-tortoise-vmangos-db` - the database repository (`sql/setup_databases.*`, `sql/create_databases.sql`, dated `sql/database_updates/`, `sql/wip_updates/`).
- `../mcm-tortoise-restoration-tool` (trt) - test runner and cards; `vmangos-attach` supports `vm*` database prefixes.
- `tools/extract_all.ps1` - one-command client-data extraction orchestrator (maps/DBC/cameras + vmaps + mmaps, stages A/B/C with timings and counts); copied here for MCM-1335.

## Status / license

Local working repository mirrored to the private GitLab `tortoise/mcm-tortoise-vmangos-core`; do not publish to GitHub without the director's explicit word. Upstream license files remain in the tree.
