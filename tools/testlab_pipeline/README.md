# MCM testlab pipeline installer

This folder contains the testlab installer deliverables:

- `selection.contract.md` — authoritative selection/config contract.
- `testlab.config.example.json` — example config file.
- `Install-Testlab.ps1` — Windows installer (PowerShell 5.1 compatible; the tested path).
- `setup-testlab.sh` — Linux parity twin (first real run PASS on lab-dev 2026-12-16: mcm and rows).
- `dbtool_shim.py` — runs a database-repo tool (`tools/db/*.py`) against the configured DB
  server (the tools default to the lab server); the password goes only into `MYSQL_PWD`.
- `account_srp6.py` — pure Python 3 stdlib helper for the core's SRP6 `v`/`s` account-row formula.
- `module_script_names.py` — switches the module-owned script names between module C++ and EventAI rows (see below).
- `README.md` — this file.

**Installer v2** (design and the DB-route decision: `docs/INSTALLER-V2.md`): every module is
on by default (`selection: all` + `modules.off`), the world is converted from a Tortoise
source (`database.world.source: pipeline`, the own-source mode) or loaded from a published converted
dump (`dump`, default; downloaded and verified), the selected modules' SQL is applied, and self-check gates (`boot_gate`,
`carry_src`, `bg_safe_locs`, ...) decide PASS/FAIL before the server starts. Bots stay
off by default. The Linux twin (`setup-testlab.sh`) implements the same v2 contract and has been run to PASS with selection `all`.

The installer is self-contained inside the core checkout. It reads one JSON config, derives
CMake flags from `selection` and `bots`, and records resolved non-secret values in
`<server_dir>/etc/testlab.resolved.json`. No lab path, port, or database is hard-coded; every
path comes from the config file or a script parameter.

## Configure

Copy `testlab.config.example.json` next to your working area as `testlab.config.json` and edit
the paths for your machine. Relative paths resolve against `testlab_root` (which defaults to
the folder containing the config file).

Key config sections (full schema in `selection.contract.md`):

| Key | Meaning |
|---|---|
| `testlab_root` | Base folder for relative config paths; defaults to the config file's folder. |
| `source` | `{ "dir", "repo_url", "ref" }` for the core checkout. `repo_url` enables clone/fetch; never force/reset. |
| `db_repo` | `{ "dir", "repo_url", "ref" }` for the companion database repo containing `sql/setup_databases.ps1`. |
| `client_dir` | Client root containing `Data/` (required when `extract.enabled` is true and `-NoExtract` is not set). |
| `data_dir`, `build_dir`, `server_dir` | Data set folder, CMake build directory, and staged server directory. `data_dir` is optional and defaults to `<server_dir>/data` (inside the server folder, as in the original pipeline); a configured value still wins. |
| `data_source`, `data_source_mode` | Optional path to an existing complete data set (`dbc`, `maps`, `vmaps`, `mmaps`; counts 158/2805/6940/2029). With it, extraction is not run: `copy` (default) copies it into `data_dir` (robocopy per top-level folder / `cp -r`, one progress line per folder), `link` makes `data_dir` a junction (Windows) / symlink (Linux) to it. Link safety: a rerun, `-ForceDb` or cleanup removes only the link itself (`Directory.Delete(path, false)` / `rm` of the symlink), never through it; a real non-empty `data_dir` is refused, never replaced; copy never writes through a link. In link mode the `5875/` layout folder is created inside the source. Skip logic stays by counts. `data_source` and `data_dir` must not be nested. |
| `selection` | `all` (default: every module under `modules/`), or legacy `mcm`, `rows`, `cpp`, `both`. |
| `modules` | `{ "off": [ ... ] }` — module folder names switched off; only with `selection: all`; an unknown name is an error. |
| `bots` | `off` (default), `static`, or `dynamic`. When not `off`, `bots_dir` must be a TortoiseBots checkout containing `src/`. | Optional install step `bots-sql` (default off, with `bots`): the module's own `data/sql/world/*_world.sql` and `data/sql/character/*_char.sql` from `bots_dir` are imported into the world and characters DBs, tolerating exactly the 7 files listed in `bots_sql_tolerated.tsv` (each with its reason; the recruiter NPCs 95000..95067 stay excluded); both confs are placed (`etc/modules/tortoise_bots.conf`, `etc/aiplayerbot.conf`, an edited `aiplayerbot.conf` is kept) and a missing `tortoise_bots.conf` stops the install with a clear line. No bot data lives in this repo. Gate: `bots_sql_tolerated_test.py` (live part with `BOTS_DIR`, `BOTS_SCRATCH_*`). The DLL is rebuilt per core API.
| `extract` | `{ "enabled", "threads", "flags", "extractor_dir" }`; when enabled the installer configures `-DBUILD_EXTRACTORS=ON` and builds the extractor targets. |
| `database` | MySQL connection (`host`, `port`, `user`, `password`, `prefix`; an empty `password` falls back to the environment variable `MCM_DB_PASSWORD`) and optional `mysql`/`mysqldump` paths. |
| `database.world` | World content: `source` = `dump` (default; the converted world dump: `dump.file` `.sql`/`.sql.gz`, or empty to download `dump.url` / `asset_url` of the db repo's `sql/world-converted.source` and verify `dump.sha256` / `asset_sha256`), `stock` (vmangos base + rows package) or `pipeline` (own-source mode: convert `pipeline.source_db`, by default `tw_world_src`, on the same server; when it does not exist, import `pipeline.source_dump` or build it from `pipeline.tortoise_sql_dir`); `module_sql` (default true). Keys in `selection.contract.md`. |
| `gates` | Self-check gates, all on by default: `boot_gate`, `carry_src`, `bg_safe_locs`, `areatrigger_scripts_bound`, `conf_lab_keys`, `health_exact`, `generic_spell_ai`, `live_overlay`, `flags_extra_remap`, `ai_name_blank` (ai_name left empty on the entries the reference leaves without an AI name; applied last, after every step that sets ai_name, and checked against `flags_extra_source_db` or `carry_source_db` when set), plus `boot_max_errors` (0 or more, default 0; the boot gate FAILs when the unexplained ERROR count is above it; its detail also prints `unexplained warnings N`, not enforced), `boot_wait`, `carry_source_db`, `flags_extra_source_db` (the reference-numbering source world of a dump: the remap is applied and checked against it; defaults to `carry_source_db`; without it the dump route only checks for bits this core does not define). The pipeline route remaps in the converter, applies `flags_extra_remap.py apply` after `carry_src` (a no-op on a fresh conversion) and gates on `check`. |
| `backup` | `{ "enabled", "dir" }`; existing target databases are dumped before any rebuild. |
| `ports` | `{ "world", "realm", "soap" }`, each 1–65535. |
| `realm_name` | Name written to `realmlist` id 1. |
| `first_account` | `{ "username", "password", "gmlevel" }`. `username` defaults to `ADMIN`; explicitly empty skips account creation. |
| `vcpkg_dir`, `vcpkg_triplet` | Optional vcpkg checkout (default: the `VCPKG_ROOT` environment variable) and triplet (default `x64-windows`). When `<vcpkg_dir>\installed\<triplet>` exists the installer configures CMake with `-DCMAKE_PREFIX_PATH`, `-DACE_ROOT` and `-DBOOST_ROOT` pointing at it, so ACE, Boost, OpenSSL, the MariaDB client and zlib are found there (`vcpkg install ace boost openssl libmariadb zlib --triplet x64-windows`). |
| `runtime_dll_dir` | Optional folder containing the dependencies' runtime DLLs (`libcrypto-3*.dll`, `libssl-3*.dll`, `libmariadb.dll` or `libmysql.dll`, optionally `zlib1.dll`); if empty, the installer searches `<vcpkg_dir>\installed\<triplet>\bin`, the MySQL/MariaDB `bin` folder next to `database.mysql`, and `PATH`. |
| `start` | If true, start `realmd.exe` and `mangosd.exe` after staging and wait for readiness. |

Optional overrides: `cmake_generator` and `cmake_arch`. On Windows the default generator is
`Visual Studio 18 2026` with `-A x64` when CMake reports it available, otherwise
`Visual Studio 17 2022` with `-A x64`. CMake 3.15 or newer is required: the installer passes
multiple targets to `cmake --build --target`.

Selections:

| selection | CMake configure flags | built content |
|---|---|---|
| `all` (default) | `-DMODULES=dynamic -DMCM_CPP_COMPILES=OFF` + `-DMODULE_<NAME>=dynamic` per module (`disabled` for `modules.off`) | core + every module except `modules.off` |
| `mcm` | `-DMODULES=disabled` | core only (`mangosd`, `realmd`) |
| `rows` | `-DMODULES=disabled -DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic -DMODULE_MOD_WORLD_SAFE_LOCS=dynamic` | core + `mod-tortoise-db-scripts.dll` + the WorldSafeLocs adapter (`mod-world-safe-locs`, the Tortoise dbc numbers differ from 1.12) |
| `cpp` | `-DMODULES=disabled -DMCM_CPP_COMPILES=ON` | core + only the modules listed in `modules/COMPILES.txt` (legacy allow-list; `all` ignores it) |
| `both` | `-DMODULES=disabled -DMCM_CPP_COMPILES=ON -DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic` | rows DLL + the C++ list |

`-DCMAKE_BUILD_TYPE=Release` is always added. When `bots` is not `off`,
`-DMODULE_TORTOISEBOTS=<static|dynamic>` is added, plus `-DTB_CORE=mcm` if `bots_dir` contains `compat/mcm` (the checkout's own adapter for this core; the core's overlay is then not applied). When `extract.enabled` is true,
`-DBUILD_EXTRACTORS=ON` is added.

**World and rows module.** A `pipeline` or `dump` world is in rows format and needs
`mod-tortoise-db-scripts`: the installer refuses it in preflight (and with `-CheckOnly` /
`--check-only`) with selection `cpp` or `mcm`, or with the module in `modules.off`. The
supported worlds are selection `all`, `rows` and `both` (`both` proven on Windows: a real install, 35/35 modules, boot gate 0 unexplained); `cpp` and `mcm` stay rejected. A world on stock data with C++ modules (data
source stock) is unsupported: the raid modules depend on the Tortoise data. No C++ module needs
the rows module to build; `mod-blackwing-lair`, `mod-ruins-of-ahnqiraj` and `mod-zone-ironforge`
read some rows at runtime. The boot gate FAILs when the unexplained ERROR count is above
`gates.boot_max_errors` (default 0, negative refused) or the unexplained WARNING count is above
`gates.boot_max_warnings` (default 0, negative refused); its detail prints `unexplained warnings N`. See `selection.contract.md`.

## Run on Windows

From the core repo root:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\testlab_pipeline\Install-Testlab.ps1 `
  -ConfigPath .\testlab.config.json
```

First validate config/tools/paths and print the derived CMake flags and the install plan
(modules on/off, world steps, gates) without writing anything:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\testlab_pipeline\Install-Testlab.ps1 `
  -ConfigPath .\testlab.config.json -CheckOnly
```

### Look and behaviour (same as the original installer)

The console output follows the original `Instalation_pipeline.ps1`: an 80-character `=` banner with
`>>> PIPELINE STEP <NN: NAME> - HH:mm:ss` per step, ` -> ` sub-lines, `[OK]` / `[SKIP]` lines,
`[cmd] <exe> - HH:mm:ss` / `[cmd] <exe> finished in X.` around external commands (arguments are never printed),
`Step '<name>' ran for X before this failure.` on a failure, and `[OK] Total pipeline run time` plus
`[OK] Pipeline execution fully completed! Server environment is ready.` at the end. The step numbers are the original's 00..16, in the order the steps run, in both installers:

| Banner | Step | | Banner | Step |
| --- | --- | --- | --- | --- |
| 00 | Starting variable definitions | | 09 | Installation and directory restructuring |
| 00b | Preflight | | 10 | Configuration Injection & Tuning |
| 01 | Client Data Verification | | 11 | Importing bot module SQL data (bots only) |
| 02 | Dependency Check (not "Vcpkg": this build has no vcpkg) | | 12 | Playerbot Configuration (bots only) |
| 03 | Git Source Management | | 13 | Configuring local realmlist DB options... |
| 03b | Promoting sql/wip_updates (skipped: not used) | | 13b | Self-Check Gates |
| 04 | Environment Cleanup (guard, backup, drop) | | 13c | First Account |
| 05 | Database Generation & Imports | | 14 | Runtime Application Directory Factory |
| 05a | World Content (pipeline / dump / stock) | | 15 | SERVER LAUNCHER SCRIPTS |
| 05b | Importing module SQL data | | 16 | Starting realmd and mangosd |
| 06 | Database User Configuration (skipped: existing user) | | 08 | Compilation and Build |
| 07 | Honor Maintenance Tables (skipped: nothing to inject) | | 08a | Client Data Extraction |

The database steps (04-07) run before the build (08), so a refusal without `-ForceDb` stops the run before the long
build; the guard refuses first, the backup and the drop happen only after it. Running servers are not stopped (a busy
port refuses the start). A skipped step prints `NN: NAME - skipped (reason).` with the same title it has when it runs.

**Progress.** The first line says `Press Ctrl+C to stop; progress lines show what runs`. A long external command shows
one refreshing status line (elapsed time, a progress text, the last output line; a console that cannot refresh gets a
new line every 15 s, the transcript/log keeps one per 60 s): extraction shows the phase against the known totals
(`maps 1200/2805 43% ETA ...`), the build `compiling N of M` or `built N of M targets`, module SQL `file N of M`. A
long step opens with `this step takes about X on this machine (last run: Y)`; the last durations are kept in
`<testlab root>\step_timings.tsv` (a rough estimate is shown until a run has been recorded). Lines that may hold a
secret are never shown.

**Stopping.** Ctrl+C ends the installer and every process it started (Windows: one job object, kill-on-close, so a
closed window or a crash does too; Linux: the process trees of the pids it started), removes its lock and prints
`Interrupted by user at step NN, cleaned up N processes` (exit code 130). A hard stop for a run whose window is gone:
`Stop-Testlab.bat -ConfigPath ...` / `stop-testlab.sh --config ...` kills the PID named in `install_running.lock` and its
tree (never by image name) and removes the lock.

**After the install the server is already running** (step 16 starts realmd and mangosd; the summary prints their PIDs and ports). Do not
start `2.Realm server.bat` / `3.World server.bat` then: both launchers now test their TCP port first and say the server is running instead of the
server's bare "can not bind". Stop the running server by PID (`Stop-Process -Id <pid>`; Linux `kill <pid>`), never by image name.
`Stop-Testlab` is for an installer that is still running. An old launcher the installer wrote is refreshed on the next run; a hand-edited one is kept.

A run (not `-CheckOnly`) keeps a transcript in `<testlab root>\install_console.log` and a lock file
`<testlab root>\install_running.lock` (plus a named mutex on Windows, `flock` on Linux): a second install on the same
machine stops with a clear message.

`Run-Testlab.bat` is the original-style wrapper (forwards its arguments, keeps the window open on failure, never
overrides the execution policy):

```bat
Run-Testlab.bat -ConfigPath .\testlab.config.json -CheckOnly
Run-Testlab.bat -ConfigPath .\testlab.config.json -NoBuild
Run-Testlab.bat -ConfigPath .\testlab.config.json -ForceDb
```

After the install, `2.Realm server.bat` and `3.World server.bat` are written into the server directory (only when
missing). `1.Start mysql.bat` is not written: the testlab owns no MariaDB. On Linux `setup-testlab.sh` prints the same
banners and lines in plain text (colours only on a terminal) and states the start commands in the summary instead.

Parameters:

- `-ConfigPath <path>` — defaults to `.\testlab.config.json`.
- `-CheckOnly` — validate config/tools/paths, print resolved CMake flags, write nothing.
  When `source.dir` does not exist yet and `source.repo_url` is set, runtime DLL lookup is
  reported as deferred until after the clone (unless `runtime_dll_dir` is configured, which
  is validated immediately).
- `-NoExtract`, `-NoBuild`, `-NoDb`, `-NoStart` — skip the named stage for partial runs.
  With `-NoBuild` the core executables are looked up in `<source.dir>/bin/Release`, then `<build_dir>/bin/Release`,
  `<build_dir>/bin`, `<build_dir>/src/<name>/Release`; the `mangosd.conf.dist` template in `<build_dir>/src/mangosd`,
  `<build_dir>/bin/Release`, `<source.dir>/bin/Release`, `<source.dir>/src/mangosd`. A miss names every path tried.
  Core migrations (`sql/migrations/*_world.sql` and `*_characters.sql`) are applied in id order to the world and
  `<prefix>_characters` databases, each recorded in that database's `migrations` table (checked after every file).
  With `extract.enabled` true and `-NoExtract`, preflight does not require `client_dir/Data`
  and extraction still ensures/verifies the `5875/` data-layout links when `data_dir` exists.
- `-NoGates` — skip the self-check gates (the summary marks the install unchecked).
- `-ForceDb` — required to drop/rebuild the four configured DBs when any target DB already
  exists and is non-empty (contains at least one table). Without it the installer backs up
  existing DBs first and stops clearly naming the non-empty DBs and backup dir (never drops
  silently).

Windows installer flow:

1. **Preflight** — parses/validates the JSON config, selection, bots, ports, paths, tools
   (`git` only when repo operations are configured, `cmake`, `powershell`, `python` when
   needed for rows import/first account, configured/PATH `mysql` and `mysqldump`), client
   `Data/` when extraction is enabled and `-NoExtract` is not set, existing data layout when
   extraction is disabled, runtime DLLs, and MySQL connectivity with `SELECT 1`. Stops before
   any write on a missing input. If `source.dir` does not exist yet and `source.repo_url` is
   set with no `runtime_dll_dir`, runtime DLL resolution is deferred until after the clone;
   `-CheckOnly` reports it as deferred instead of failing before the checkout can exist.
2. **Repos** — clones `repo_url` when a repo folder is absent, or fetches + checks out + fast
   forwards an existing repo (`--ff-only`; never force/reset). Verifies required core/db files.
3. **Build** — links `bots_dir` as `<source>/modules/TortoiseBots` when bots are enabled and
   removes a stale `modules/TortoiseBots` junction/symlink when `bots=off` (never deletes a
   real directory), configures CMake in `build_dir`, builds Release targets (core, rows
   target, selected C++ targets, dynamic bots target, extractor targets when enabled), and
   verifies `bin/Release/mangosd.exe`/`realmd.exe` under the source tree. Runtime DLLs
   deferred by preflight are resolved after the source checkout and before build/staging.
4. **Extraction** — skips only when `<data_dir>` already has exact counts `dbc`=158,
   `maps`=2805, `vmaps`=6940, `mmaps`=2029; otherwise runs `tools/extract_all.ps1` with the
   configured flags/threads/extractor dir. Ensures `<data_dir>/5875/{dbc,maps,vmaps,mmaps}`
   are junctions to the top-level folders (the core appends `5875/`). With `-NoExtract` when
   `extract.enabled` is true, extraction is skipped but the `5875/` links are still
   ensured/verified if `<data_dir>` exists. Prints final counts.
5. **Database prep** — detects existing target DBs, backs up each existing one with
   `mysqldump` when `backup.enabled` is true (fails on dump failure), checks which existing
   DBs are non-empty via `information_schema.tables`, stops unless `-ForceDb` is given
   (naming the non-empty DBs and backup dir), optionally drops all four configured DBs, runs
   `<db_repo>/sql/setup_databases.ps1` (password via child `MYSQL_PASSWORD`, not the command
   line), verifies `migrations`, then builds the world content: `pipeline` (the Tortoise
   source from `source_db`, your own `source_dump` or a Tortoise repo
   checkout, then the database repo's conversion chain on work databases `mcmwork_<prefix>_*`, result moved into
   `<prefix>`, conversion gates on the way), `dump` (gunzip + import, optional SHA-256) or
   `stock` (with `mod-tortoise-db-scripts` selected: `module_tables.sql` + `apply.py --package-dir <db_repo.dir>/sql/rows_package`,
   password via child `TW_DB_PASSWORD`, requiring `PACKAGE PASS` and the counts of the
   package's `EXPECTED.txt`). Then the core migration sync and the `data/sql` of every
   selected module (world first, then characters/auth).
6. **Server layout/templates** — creates `<server_dir>/{bin,etc,etc/modules,logs,bin/modules}`,
   copies `mangosd.exe`/`realmd.exe`, selected dynamic module DLLs into `bin/modules/`,
   runtime DLLs next to the executables, copies selected modules' `conf/*.conf.dist` files
   into `etc/modules/<name>.conf` (the core's `LoadModulesConfigs()` reads
   `etc/modules/`), generates `etc/mangosd.conf` and `etc/realmd.conf` from the
   build/source templates with the configured DB/DataDir/LogsDir/ports/BindIP/SkipCinematics/ShowHealthValues/the gameplay keys of `conf_lab_keys.py` (ThreatRadius, Visibility.Distance, DynamicRespawn, AllowTwoSide, GM.* ...)/
   SOAP values and `VanillaLayoutMaxBuild = 7272`, and writes `etc/testlab.resolved.json`
   without secrets. Module DLLs of modules no longer selected are removed from `bin/modules/`.
   Then the **self-check gates** (`bots_rows_excluded`, `bg_safe_locs`, `areatrigger_scripts_bound`, `conf_lab_keys`, `boot_gate`; the
   conversion gates ran in step 5): a PASS/FAIL/SKIP table, also in `etc/testlab.gates.json`;
   any FAIL stops the install here.
7. **Logon rows** — `REPLACE`s `realmlist` id 1 and ensures the 1.18.1/7272 Win x86
   `allowed_clients` row (`integrity_hash=95EDB27C7823B363CBDDAB56A392E7CB73FCCA20`).
8. **First account** — creates the account in `<prefix>_logon` using `account_srp6.py`
   (core SRP6 `v`/`s` via upper-ASCII normalization, SHA1 of `USER:PASSWORD`, little-endian
   salt hashing, little-endian SHA1 for `x`, verifier `7^x mod N`), ensures `account_access`
   rows idempotently, leaves an existing account/password unchanged and says so. If the
   configured password is empty and a new account is created, generates a random 16-character
   password, prints it only in the final summary, and stores it only in
   `<server_dir>/testlab.account.txt`.
9. **Start** — when `start` is true and `-NoStart` is not set, starts `realmd.exe -c
   ..\etc\realmd.conf` and `mangosd.exe -c ..\etc\mangosd.conf` from `bin/`, captures
   stdout/stderr to `logs/installer-realmd.log`/`logs/installer-mangosd.log` (and
   `*.err.log` for stderr), waits up to 120 s for `World initialized.` in
   `<server_dir>/logs/Server.log` and for the world/realm TCP ports to accept, verifies
   `Loaded dynamic module <module>` for every selected module, `MCM ABI ... api=X.Y` when
   `mod-tortoise-db-scripts` is selected, `Loaded dynamic module TortoiseBots` when
   `bots=dynamic`, prints a PASS/FAIL summary with the gate table, and on failure stops only
   the processes this installer started.

### What the installer creates

- `<data_dir>/5875/{dbc,maps,vmaps,mmaps}` junctions (when extraction is enabled and runs,
  or when `-NoExtract` leaves an existing `<data_dir>`).
- Windows CMake build outputs under `<build_dir>` and core binaries/module DLLs under
  `<source>/bin/Release` and `<source>/bin/modules/Release`.
- Backup dumps under `<backup.dir>/<yyyyMMdd-HHmmss>/<db>.sql` for existing target DBs.
- Four databases: `<prefix>`, `<prefix>_characters`, `<prefix>_logon`, `<prefix>_logs`.
- The first account; the character database schema is created empty. The installer does not
  create a character — a player creates his own character in the client.
- The world content of the chosen route and the selected modules' SQL; pipeline logs and
  gate logs under `<server_dir>/logs/world-<source>-<stamp>/` (or `pipeline.run_dir`).
- `<server_dir>/bin/` (executables, runtime DLLs), `<server_dir>/bin/modules/` (dynamic
  module DLLs), `<server_dir>/etc/modules/<name>.conf` (from selected modules'
  `conf/*.conf.dist` when present), `<server_dir>/logs/`,
  `<server_dir>/etc/mangosd.conf`, `<server_dir>/etc/realmd.conf`,
  `<server_dir>/etc/testlab.resolved.json` (no secrets), and
  `<server_dir>/testlab.account.txt` only when a new account's password was auto-generated.
- Server stdout/stderr capture logs under `<server_dir>/logs/` when the server is started.
- `realmlist` id 1, the 1.18.1/7272 `allowed_clients` row, the configured first account and
  its `account_access` rows.

### Findings and gaps intentionally handled

- The core appends the client build folder (`5875/`) to `DataDir`, so extraction output at
  `<data_dir>/{dbc,maps,vmaps,mmaps}` is exposed through `5875/` directory junctions.
- The Turtle 1.18.1 client build 7272 needs `VanillaLayoutMaxBuild = 7272` in `realmd.conf`
  and the 1.18.1/7272 Win x86 `allowed_clients` row with its integrity hash.
- The installer passes multiple targets to `cmake --build --target`; CMake 3.15 or newer is
  required (kept as-is rather than changing the build flow).
- Selected modules' `conf/*.conf.dist` files are copied to
  `<server_dir>/etc/modules/<basename>.conf`; the core's config loader reads
  `etc/modules/` relative to `mangosd.conf` and fails startup if a configured module config
  file is missing.
- The core uses SRP6 verifier math with specific salt/digest byte order and ASCII-only
  upper-case normalization; `account_srp6.py` mirrors `SRP6.cpp`/`AccountMgr.cpp` and carries
  a deterministic self-test against the `Check_SRP6()` vector.
- CMake does not package the dependencies' runtime DLLs in a plain build. The installer
  stages the DLLs imported by the binaries, resolved transitively from the vcpkg bin directory:
  it reads the PE import tables of `mangosd.exe`, `realmd.exe` and the module DLLs (no
  name list, no `dumpbin`), looks every imported name up in `runtime_dll_dir` (else the vcpkg
  prefix `bin` folder, the configured MySQL/MariaDB `bin` folder, or `PATH`), skips Windows
  system DLLs, scans each found DLL's own imports in turn, and copies the closed set next to
  the server executables. An imported DLL found nowhere stops the install with its name and
  the importing binary. The staged list is `runtime_dlls` in `etc/testlab.resolved.json`
  (`runtime_imports` holds the staged, runtime-loaded, system and unresolved names). The gate
  `runtime_imports_resolve` re-checks the staged result (every import is a system DLL or
  beside the executable). The old name patterns (`libcrypto-3*`, `libssl-3*`, `libmariadb`)
  remain only as the early existence check and for its error text.
- Runtime-loaded companions are listed separately, because no import table names them:
  `legacy.dll`, the OpenSSL 3 legacy provider. The core loads it by name
  (`src/shared/Crypto/InitializeCrypto.cpp`, `OSSL_PROVIDER_load(nullptr, "legacy")`, then
  again with the working directory as search path) because the client protocol needs RC4,
  which OpenSSL 3 moved out of the default provider; without it `mangosd` stops with
  `OpenSSL: Failed to load openssl legacy provider.`. It is a hard runtime dependency. vcpkg's
  `openssl` puts `legacy.dll` in `<prefix>\bin` (there is no `ossl-modules` folder in the
  `x64-windows` triplet; if a triplet has one, the installer copies it too); the installer
  copies it beside `mangosd.exe`, which is where the core finds it (no `OPENSSL_MODULES` is
  needed). Missing: the gate fails with `runtime-loaded legacy.dll ... missing next to mangosd.exe`.
  On Linux the provider comes with OpenSSL itself: Debian/Ubuntu `libssl3` ships
  `ossl-modules/legacy.so`; verify with `openssl list -providers -provider legacy -provider default`.
  The Linux gate `runtime_imports_resolve` runs `ldd` on `mangosd`, `realmd` and the module
  `.so` files, fails on any `not found` naming the library, and runs that `openssl` check.
- Existing target databases are backed up before any rebuild (when `backup.enabled` is
  true), and the installer refuses to touch/drop/rebuild a prefix when any existing target
  database is non-empty (contains at least one table) unless `-ForceDb` is given.
- The C++ compatibility list is currently empty (`modules/COMPILES.txt`), so `cpp` and `both`
  do not require a C++ module target; module targets are built only when listed.
- A bots checkout is linked into `<source>/modules/TortoiseBots` without modifying the
  external repository (junction on Windows, symlink on Linux). When `bots=off`, a stale
  junction/symlink there is removed, but a real directory is never deleted.
- Secrets never appear in `testlab.resolved.json` or installer log lines: DB passwords reach
  `mysql`/`mysqldump` through `MYSQL_PWD`, `setup_databases.ps1` through child
  `MYSQL_PASSWORD`, and `apply.py` through child `TW_DB_PASSWORD` (never the command line);
  the account password is passed to `account_srp6.py` through `TESTLAB_ACCOUNT_PASSWORD`;
  only an auto-generated account password is printed once in the final summary and stored in
  `testlab.account.txt`.
- On Windows startup, stdout and stderr are captured separately (`installer-<name>.log` and
  `installer-<name>.err.log`) because `Start-Process` cannot redirect both streams to one
  file. Only processes started by this installer are stopped on failure; unrelated processes
  are never killed.

## Linux status (first real run PASS on lab-dev, 2026-12-16)

On Linux the build runs with a capped job count (`cmake --build --parallel N`): min(cores, MemAvailable GiB / 2), at least 1, printed in the "Building targets" line. `MCM_BUILD_JOBS=N` overrides it. A bare `--parallel` is an unlimited `-j` under GNU make and ran a 150-module build out of memory. The Windows installer passes no `--parallel` (Visual Studio builds one project at a time), so it needs no cap.

`setup-testlab.sh` implements the same selection contract and config schema in Bash, reading
the JSON config through one `python3` helper. **It is written for parity and has NOT been
run; Windows is the tested path.** It requires `pwsh` for the Windows PowerShell companion
scripts (`sql/setup_databases.ps1` and `tools/extract_all.ps1`). `tools/extract_all.ps1` is
Windows-only (hardcoded `.exe` extractor names and `cmd.exe`/`mklink` junction calls), so
client-data extraction on Linux is NOT RUN/blocked; use pre-extracted data with
`extract.enabled=false` (or run extraction on Windows). Linux `Unix Makefiles` build outputs
live under `<build_dir>` (for example `<build_dir>/src/...` and `<build_dir>/modules/`), not
`<source>/bin/Release`. The script uses `symlink` for `modules/TortoiseBots` and the `5875/`
data layout, uses the Linux `mysql`/`mysqldump`/`cmake`/`git`/`python3` tools, and does not
stage the Windows-only runtime DLLs. Validate the Linux script in a
disposable environment before relying on it.

First real run on `lab-dev` (Ubuntu 26.04, gcc 15, MariaDB 11.8, Ninja, pwsh 7.7.1,
`libfmt-dev`, `libboost-dev`, `libreadline-dev`), core main `97841e060`, DB prefix `mcmwork_`,
ports world 8095 / realm 3735 / SOAP 7890, data copied from the Windows extraction
(`p5-extract-20261216-script`: dbc, maps, vmaps, mmaps; Linux extraction itself was NOT run
because `extract_all.ps1` is Windows-only):

- `selection: mcm` — configure/build, fresh database setup, first account, start: **PASS**;
  boot log reached `World initialized.` (after the core migration sync fix below).
- `selection: rows` — fresh `--force-db` run: **PASS**; rows package `PACKAGE PASS`
  (conditions 6704, generic_scripts 99588, mcm_condition_map 267); boot log shows
  `MCM ABI ... api=1.12`, `Loaded dynamic module mod-tortoise-db-scripts` and
  `World initialized.`; world stayed up after the installer/SSH exit and answered `.server info`
  on the console FIFO; account `ADMIN` (gmlevel 3) and `allowed_clients` 1.18.1/7272 seeded.
  The installer creates the account only; the characters table is empty (0 rows).
- No Linux game client or lab-runner Linux binary is available on lab-dev, so no boss lab check was run
  (NOT RUN: no Linux client path).

Fixes made during the first run: LF line endings (the Windows-exported copy arrived CRLF, so it was normalized to LF on Linux), MariaDB 11.8 client warning broke the `SELECT 1` check (added
`--skip-ssl-verify-server-cert` to `mysql_run`), rows boot check hardcoded `api=1.8` (now accepts
any `api=X.Y`), core `sql/migrations/*_world.sql` not present in the db repo are now applied by
`sync_core_migrations`, and mangosd gets a FIFO stdin so it stays alive after the installer/SSH
session exits. Two core source compile fixes were needed on Linux and are now in core main: `stricmp` in `src/game/Chat/Chat.cpp` (`strcasecmp` + `<strings.h>`) and the duplicate
`INSTANCE_SAVE_TYPED_MARK` in `modules/mod-tortoise-db-scripts/src/McmTwGenericInstance.h`
(already defined by `ScriptedInstance.h`). Fresh Linux installs also require the core
migration `20261216120000_world.sql` to be present in the db repo or applied by the sync step.

## Switching a world between module C++ and EventAI rows

`module_script_names.py` is the one documented command that moves a database between the module C++ scripts and the
EventAI rows for the module-owned creature names, without reinstalling. The rows package clears these `script_name`
values and each module's own SQL (`modules/<m>/data/sql/world/*script_name*.sql`) restores them; the tool reads exactly
those guarded statements and runs the same change per module (`set` = module C++, `clear` = rows), idempotently, in one
transaction, and exits 3 without writing when a name is neither empty nor the module's.

```
python tools/testlab_pipeline/module_script_names.py status --all --db <world> [--server-dir <server>]
python tools/testlab_pipeline/module_script_names.py clear --module mod-molten-core --db <world>
python tools/testlab_pipeline/module_script_names.py set   --module mod-molten-core --db <world> [--dry-run]
```

The password is read from `MYSQL_PWD` (or `MCM_DB_PASSWORD`), never the command line; the mysql client from `--mysql` or
`MCM_MYSQL`. Restart mangosd afterwards: script names are read at start-up. With a module switched off or its binary
removed, run `clear` for it first, otherwise the boot logs `No script found for script_name` (do not allow-list that
error). `status` prints per name `cpp` / `rows` / `conflict`, the `creature_ai_events` count, and, with `--server-dir`,
a warning when a name is set but the module binary is absent. Reset instances when switching: saves differ between the
C++ and the rows.

## Acceptance checks

The verification checklist for these deliverables:

- `bash -n tools/testlab_pipeline/setup-testlab.sh` — Bash syntax parse of the Linux twin.
- PowerShell parser check on `tools/testlab_pipeline/Install-Testlab.ps1`
  (for example `powershell -NoProfile -Command "[System.Management.Automation.Language.Parser]::ParseFile('tools/testlab_pipeline/Install-Testlab.ps1', [ref]$null, [ref]$null)"`)
  — PowerShell 5.1 syntax parse (no `??`, ternary, or `&&`).
- Re-run `-CheckOnly` for all four selections; deferred runtime DLL lookup is reported
  clearly when `source.dir` does not exist yet and `source.repo_url` is set.
- JSON parse on `tools/testlab_pipeline/testlab.config.example.json`.
- `python tools/testlab_pipeline/account_srp6.py --self-test` — deterministic vector matching
  the core `SRP6.cpp`/`InitializeCrypto.cpp Check_SRP6()` check.
- Review the diff for scope: changes only under `tools/testlab_pipeline/`, no hardcoded lab
  paths/ports/databases, no secrets in logs/resolved JSON.

## For AI agents

`AGENTS.md` in the repository root is the step-by-step install guide for AI coding agents
(questions to ask, preflight, commands, completion check, real errors). `make_config.py`
writes a valid `testlab.config.json` from command-line flags without prompts (it never writes
the database password; the installers read it only from `database.password`); its test is
`make_config_test.py`.
