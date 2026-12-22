# MCM testlab selection contract (authoritative)

This file is the source of truth for `Install-Testlab.ps1`, `setup-testlab.sh`, and
`testlab.config.example.json`. The installer reads one JSON config file, derives the
CMake arguments from `selection` and `bots`, and writes the resolved non-secret values to
`<server_dir>/etc/testlab.resolved.json`.

No lab path, world port, or database is hard-coded by the installer. Every path comes
from the config file or an explicit script parameter. The installer must not touch the
lab worlds, ports, or databases.

## Selections

`selection` is optional and must be exactly one of `all` (default), `mcm`, `rows`, `cpp`,
`both`. Anything else is a clear error before any write.

| selection | CMake configure flags | what is built and loaded |
|---|---|---|
| `all` (default) | `-DMODULES=dynamic -DMCM_CPP_COMPILES=OFF` plus `-DMODULE_<NAME>=dynamic` for every module and `=disabled` for each `modules.off` entry | core + every module under `modules/` (a folder with `src/`, `TortoiseBots` excluded) except `modules.off` |
| `mcm` | `-DMODULES=disabled` | core only (`mangosd`, `realmd`), no content module |
| `rows` | `-DMODULES=disabled -DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic -DMODULE_MOD_WORLD_SAFE_LOCS=dynamic` | core + rows DLL (`mod-tortoise-db-scripts`) + the WorldSafeLocs adapter (`mod-world-safe-locs`: no script names, no content; the Tortoise dbc numbers differ from 1.12) |
| `cpp` | `-DMODULES=disabled -DMCM_CPP_COMPILES=ON` | core + only the modules listed in `<source>/modules/COMPILES.txt` |
| `both` | `-DMODULES=disabled -DMCM_CPP_COMPILES=ON -DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic` | rows DLL + the `COMPILES.txt` list |

`<NAME>` is the folder name upper-cased with every non-alphanumeric character turned
into `_` (`mod-world-safe-locs` -> `MODULE_MOD_WORLD_SAFE_LOCS`), the core CMake rule.
With `all` every discovered module gets an explicit value, so a reused build folder never
keeps a stale per-module cache value.

### modules.off

`"modules": { "off": ["mod-lab", "mod-probe"] }` switches single modules off. It applies
only to `selection` = `all`; a non-empty list with any other selection is an error.
Names are folder names under `modules/`, matched case-sensitively; an unknown name is an
error (a typo must not leave a module on). An off module is not built, its DLL is removed
from `<server_dir>/bin/modules` if an earlier install put it there, its config is not
copied, and its `data/sql` is not applied.

### COMPILES.txt

`modules/COMPILES.txt` is the legacy allow-list read only by `-DMCM_CPP_COMPILES=ON`
(selections `cpp` and `both`). An empty list there means "no C++ module". Selection
`all` ignores the file: "every module" is the default and the off list is the only way
to exclude one.

The module target of a folder `mod-foo` is `mod_mod-foo` (`mod_` + folder name) and its
Windows output is `<source>/bin/modules/Release/mod-foo.dll`.

## Bots flag

`bots` is `off` (default), `static`, or `dynamic`. Any other value is an error.

- `off`: no bots flag, no bots link.
- `static` / `dynamic`: requires non-empty `bots_dir` pointing at a TortoiseBots checkout
  containing `src/`. Adds `-DMODULE_TORTOISEBOTS=<static|dynamic>`, and `-DTB_CORE=mcm` when `bots_dir`
  contains `compat/mcm`.
- The checkout is linked into `<source>/modules/TortoiseBots` without modifying the
  external repository: a directory junction on Windows (fallback `mklink /J`) and a
  symlink on Linux.
- If `bots` is on and `bots_dir` is empty or missing `src/`, stop with a clear error.
- For `dynamic`, the bots DLL is staged into the server module directory; for `static`
  the bots code is linked into `mangosd`.

## Derived CMake arguments and build targets

Always derived:

- `-DCMAKE_BUILD_TYPE=Release`
- The selection flags above (for `all` one `-DMODULE_<NAME>=dynamic|disabled` per module).
- If `bots` is not `off`: `-DMODULE_TORTOISEBOTS=<static|dynamic>`, and `-DTB_CORE=mcm` when `bots_dir/compat/mcm` exists.
- If `extract.enabled` is true: `-DBUILD_EXTRACTORS=ON`.

Default generator on Windows is `Visual Studio 18 2026` with `-A x64` when CMake
reports it available, otherwise `Visual Studio 17 2022` with `-A x64`. Optional
`cmake_generator` / `cmake_arch` config keys override these. The Linux twin defaults to
`Unix Makefiles` unless `cmake_generator` is set.

Selection `all` builds `ALL_BUILD` (Visual Studio) or `all` (other generators) in the
Release configuration, then verifies that every selected module's DLL exists. The other
selections build the explicit core/rows/selected-module targets and never require a C++
module target when the C++ list is empty. The installer passes multiple targets to `cmake --build --target`,
so CMake 3.15 or newer is required. When extraction is enabled the extractor targets are
`MapExtractor`, `VMapExtractor`, `VMapAssembler`, `MoveMapGenerator`. Core outputs on
Windows are `<source>/bin/Release/mangosd.exe`, `<source>/bin/Release/realmd.exe`, and
module DLLs under `<source>/bin/modules/Release/`.

## Config schema

`testlab.config.json` (valid JSON):

```json
{
  "testlab_root": "C:/testlab",
  "source": { "dir": "C:/testlab/core", "repo_url": "", "ref": "main" },
  "db_repo": { "dir": "C:/testlab/db", "repo_url": "", "ref": "main" },
  "client_dir": "C:/path/to/client",
  "data_dir": "C:/testlab/server/data",
  "build_dir": "C:/testlab/build",
  "server_dir": "C:/testlab/server",
  "selection": "all",
  "modules": { "off": [] },
  "bots": "off",
  "bots_dir": "",
  "extract": { "enabled": true, "threads": 4, "flags": "-f 1 -h 1", "extractor_dir": "" },
  "database": {
    "host": "127.0.0.1", "port": 3306, "user": "root", "password": "",
    "prefix": "vmtest", "mysql": "C:/path/to/mysql.exe", "mysqldump": "C:/path/to/mysqldump.exe",
    "world": {
      "source": "pipeline",
      "module_sql": true,
      "pipeline": {
        "source_db": "tw_world_src", "source_dump": "", "source_dump_sha256": "",
        "tortoise_sql_dir": "", "live_db": "",
        "table_list": "", "work_prefix": "", "run_dir": "", "keep_work_dbs": false, "apply_overlay_98": true
      },
      "dump": { "file": "", "sha256": "" }
    }
  },
  "gates": {
    "enabled": true,
    "boot_gate": true, "carry_src": true, "bg_safe_locs": true, "areatrigger_scripts_bound": true, "conf_lab_keys": true,
    "generic_spell_ai": true, "live_overlay": true,
    "boot_max_errors": 0, "boot_max_warnings": 0, "boot_wait": 300, "carry_source_db": ""
  },
  "backup": { "enabled": true, "dir": "C:/testlab/backups" },
  "ports": { "world": 8085, "realm": 3724, "soap": 7878 },
  "realm_name": "vmtest",
  "first_account": { "username": "ADMIN", "password": "", "gmlevel": 6 },
  "vcpkg_dir": "",
  "vcpkg_triplet": "x64-windows",
  "runtime_dll_dir": "",
  "start": true
}
```

### Path and repository rules

- `testlab_root` defaults to the folder containing the config file. All relative paths
  resolve against `testlab_root`.
- `source.dir` / `db_repo.dir` are used when present. If absent and `repo_url` is
  non-empty, they default to `<testlab_root>/core` and `<testlab_root>/db` for cloning.
- If a repo directory is absent and `repo_url` is non-empty, run `git clone`, then check
  out `ref` if needed.
- If a repo directory is present and `repo_url` is set, run `git fetch` and a fast-forward
  only checkout/merge (`git checkout`, `git merge --ff-only`); never force, never reset.
- Verify the core has `CMakeLists.txt`, `modules/mod-tortoise-db-scripts`, and
  `tools/extract_all.ps1`. Verify the database repo has `sql/setup_databases.ps1` and,
  for the pipeline route or the gates, the `tools/db` scripts they run.
- `git` is required only when repository operations are configured.

### Database rules

- `database.prefix` must match `^[A-Za-z0-9_]+$`. The four databases are
  `<prefix>`, `<prefix>_characters`, `<prefix>_logon`, `<prefix>_logs`.
- `database.user` must be able to create the four databases.
- `database.mysql` / `database.mysqldump` are required when `mysql` / `mysqldump` are
  not on `PATH` (detected with `Get-Command` on Windows; `command -v` on Linux). A
  configured path must exist.
- Preflight connectivity is a simple `SELECT 1`. Password values are passed through
  child-process environment variables (`MYSQL_PWD` for mysql/mysqldump, `MYSQL_PASSWORD`
  for `setup_databases.ps1`, `TW_DB_PASSWORD` for `apply.py`), never on command lines,
  and are never written to logs or to `testlab.resolved.json`.
- If any target database exists and `backup.enabled` is true, dump each existing target
  with `mysqldump` to `<backup.dir>/<yyyyMMdd-HHmmss>/<db>.sql`; fail clearly if a dump
  fails.
- If any existing target database is non-empty (contains at least one table in
  `information_schema.tables`) and `-ForceDb`/`--force-db` is not given, stop after
  backup with a clear message naming the non-empty DBs and backup dir (never drop
  silently). With `-ForceDb`, drop all four configured target databases (existing or
  not) before setup.
- Run `<db_repo>/sql/setup_databases.ps1 -DbHost ... -Port ... -User ... -Prefix ...
  -MySQL <mysql>` (no `-Password` argument; pass the password in the child
  `MYSQL_PASSWORD` environment), verify exit code 0 and a `migrations` table in the world
  database.
- After `setup_databases.ps1` (the stock vmangos base) and the core migration sync, the
  world content comes from `database.world.source` (see "World content" below), then the
  core migration sync runs again, then the module SQL.

### World content (`database.world`)

| key | default | meaning |
|---|---|---|
| `source` | `dump` | `dump` (the converted world dump, downloaded unless `dump.file` is set), `stock` (vmangos base + rows package) or `pipeline` (own-source mode) |
| `module_sql` | `true` | apply `modules/<m>/data/sql/{world,character,characters,auth}/*.sql` of every selected module |
| `pipeline.source_db` | `tw_world_src` | database on the same server holding the Tortoise world to convert; used as is when it exists |
| `pipeline.source_dump` | empty | used only when `source_db` does not exist: a `.sql`/`.sql.gz` mysqldump of `tw_world_src`, imported into `<work_prefix>_src`. Checked: SHA-256 (`source_dump_sha256`, else `<file>.sha256`) and, when `tw_world_src.counts.tsv` sits next to the file, every table's row count |
| `pipeline.source_dump_sha256` | empty | expected SHA-256 of `source_dump` (64 hex) |
| `pipeline.tortoise_sql_dir` | empty | used only when `source_db` does not exist: an optional path to a local checkout of the Tortoise `sql/` files (the Tortoise development line); the installer builds `<work_prefix>_src` with the db repository's `tools/db/build_repo_world.py` (`base/tw_world_*.sql`, the client-DBC tables of `sql/tortoise_source/client_dbc_tables.sql`, `database_updates/world/*.sql`, `wip_updates/*.sql`); any file with an error stops the install. Setting both `tortoise_sql_dir` and `source_dump` is an error |
| `pipeline.live_db` | empty | the private live world dump database (`tw_world_cur` in the lab). Empty: the `live_overlay` check runs against the staged copy `<work_prefix>_srclive` instead (proves every staged live-only row reached the result), and `generic_spell_ai` compares with the source |
| `pipeline.table_list` | empty | `convert_run.py --table-list` TSV (optional) |
| `pipeline.work_prefix` | `mcmwork_<prefix>` | work databases `<work_prefix>_src` (only when built or imported), `_srclive`, `_vm`, `_conv`; must start with one of the safe prefixes (`pipeline.safe_db_prefixes`) and match `^[A-Za-z0-9_]+$` (a `convert_run.py` rule) |
| `pipeline.safe_db_prefixes` | `["mcmwork_"]` | array of prefixes (each ending in `_`) that mark a database as disposable; `<database.prefix>_` is always added; passed to `convert_run.py` as `MCM_SAFE_DB_PREFIXES` (comma list) |
| `pipeline.run_dir` | `<server_dir>/logs/world-<source>-<stamp>` | logs of every step and gate |
| `pipeline.keep_work_dbs` | `false` | keep `_src` / `_srclive` / `_vm` after the run |
| `pipeline.apply_overlay_98` | `true` | apply the database repository's `sql/overlay/98_gnomeregan_upstream.sql` (the upstream Gnomeregan rework) after `97_dangling_conditions.sql`; set `false` only to isolate the CHECKSUM TABLE diff against an older pair. Skipped with `overlay 98 skipped by config (apply_overlay_98 = false)`; the state is `overlay_98_applied` in `testlab.resolved.json` |
| `dump.file` | empty | `.sql` or `.sql.gz` converted world dump; empty = download (`dump.url`, else `asset_url` of the database repository's `sql/world-converted.source`) |
| `dump.url` | empty | URL of the dump asset (needs `dump.sha256`, else `asset_sha256` of `sql/world-converted.source`) |
| `dump.sha256` | empty | verified when set (required for a download); `<file>.manifest.json` is printed when present |

- `pipeline`: the regen chain of the database repository (`tools/db/regen_world_live.sh`)
  with the stock world as the base: `live_overlay stage` -> `convert_c0` -> clone of the
  stock world + `widen_to_source` -> rows package `00`-`30` -> `convert_run` (C1,C3,C2,C4,
  C5,C7,C6) -> package overlays `40,45,46,47 (table, rows),48,55,90,91` + `sql/overlay/90_repo_newer_values.sql`
  -> the other package files (`49`-`54` with `53` after `49`-`52`, `56`, `57`-`59`, `60`, `61`, `62`; the content files come from the database repository's `sql/rows_package`, the mechanism files from the module) -> `sql/overlay/98_gnomeregan_upstream.sql` (after 97 in the PowerShell installer, `pipeline.apply_overlay_98`) -> `carry_src apply` (last write) -> conversion
  gates -> the converted tables are moved into `<prefix>` (`RENAME TABLE`). Existing work
  databases are refused without `-ForceDb`. Every database tool runs through
  `dbtool_shim.py`, which points its mysql/mysqldump calls at the configured server (the
  tools default to the lab server) and passes the password only in `MYSQL_PWD`.
- `dump`: `<prefix>` is dropped and re-created (`utf8mb4_general_ci`) and the dump is
  imported (gunzipped first when `.gz`); it must contain a `migrations` table.
- `stock`: the plain vmangos world. When `mod-tortoise-db-scripts` is selected the rows
  package is imported (`module_tables.sql`, then `apply.py` with `TW_DB_PASSWORD`), and the
  installer requires `PACKAGE PASS` and the counts in the package's own `EXPECTED.txt` (in the database repository's `sql/rows_package`, passed to `apply.py` with `--package-dir`)
  (`conditions`, `generic_scripts`, `mcm_condition_map`).
- A `pipeline` or `dump` world is the Tortoise world in rows format: it uses condition types
  of 1000 and above, target ids 128 and above and script commands that only
  `mod-tortoise-db-scripts` registers, and the rows package is applied with it. The
  installer therefore refuses the run in preflight (and in `-CheckOnly` / `--check-only`)
  when the module is not selected: selection `cpp` or `mcm`, or `mod-tortoise-db-scripts` in
  `modules.off`. Message: `The rows package needs mod-tortoise-db-scripts (it registers the
  condition types, target types and script commands the package uses). Use selection all,
  rows or both without modules.off for it, or world source stock for a world without the
  rows package.`

  | selection | `modules.off` | `pipeline` / `dump` | `stock` |
  |---|---|---|---|
  | `all` | without the rows module | supported | accepted, rows package imported |
  | `all` | with `mod-tortoise-db-scripts` | refused | accepted, rows package not imported |
  | `rows`, `both` | (not allowed) | supported | accepted, rows package imported |
  | `cpp`, `mcm` | (not allowed) | refused | accepted, rows package not imported |

  The supported worlds are selection `all`, `rows` and `both` with the rows module (`both` proven on Windows by a real install: 35/35 modules, boot gate 0 unexplained errors and warnings); `cpp` and `mcm` stay rejected with the pipeline. A world on stock
  data with C++ modules (data source stock) is unsupported: the raid modules depend on the
  Tortoise data.
  No C++ module has a build or link dependency on `mod-tortoise-db-scripts`. Three use rows
  at runtime when they exist: `mod-blackwing-lair` (generic script 4690100),
  `mod-ruins-of-ahnqiraj` (generic script 154710) and `mod-zone-ironforge` (condition 83029,
  gossip script 4144901).
- Module SQL: world files of all selected modules first, then character/characters
  (into `<prefix>_characters`) and auth (into `<prefix>_logon`), each pass in byte order of
  the full path. A failing file stops the install.

### Self-check gates (`gates`)

Each gate is PASS, FAIL or SKIP (with the reason). Any FAIL stops the install before the
logon rows and the start; the table is printed and written to
`<server_dir>/etc/testlab.gates.json`. `gates.enabled=false` or `-NoGates` skips all
gates and the summary says the install is unchecked.

| gate | runs | when |
|---|---|---|
| `generic_spell_ai` | `generic_spell_ai.py check --db <world> [--source-db]` | pipeline (on the converted db), dump |
| `carry_src` | `carry_src.py check` and `origin` | pipeline; dump only with `gates.carry_source_db` |
| `live_overlay` | `live_overlay.py check --cur <live_db>`, without `live_db` `--cur <work_prefix>_srclive` | pipeline |
| `bots_rows_excluded` | no `creature_template`/`creature` rows 95000-95067 | bots off (always) |
| `bg_safe_locs` | `bg_safe_locs.py check --dbc <data_dir>/dbc/WorldSafeLocs.dbc` | pipeline, dump (after the module SQL) |
| `areatrigger_scripts_bound` | `areatrigger_scripts_bound.py --source-roots <source>/src/scripts <source>/modules`; FAIL when a registered area-trigger script name with a `scripted_areatrigger` row is not in `areatrigger_template.script_name` | pipeline, dump (after the module SQL) |
| `conf_lab_keys` | `conf_lab_keys.py <etc/mangosd.conf>` (beside the installer, reads only the conf; also usable on any lab conf); FAIL names each key with expected and actual; prints a `GATE_JSON` line | after the server layout |
| `boot_gate` | `boot_gate.py` with the generated `etc/mangosd.conf`, the staged `mangosd.exe`, the world port | after the server layout; PASS needs `World initialized.` and a `Loaded dynamic module` line per selected module; `boot_max_errors` (default 0, a negative value is refused; the gate FAILs when the unexplained ERROR count is above it, and the detail also prints `unexplained warnings N`, a plain number that does not fail the gate yet) |

### Selection-aware gates

A gate that reads tables a content module creates runs only when that module is in the selection
(`selected_modules`: `rows` = `mod-tortoise-db-scripts`; `all` = every module not in `modules.off`;
`mcm` = none; `cpp`/`both` as built). Otherwise it is `SKIP` with the detail
`module <folder> not in the selection`, never a FAIL for tables nobody created. Both installers carry the same
table (`Get-GateModuleNeeds` / `gate_module_needs`); a gate not listed reads the base world or the source
tree and always runs (the conversion gates `carry_src`, `generic_spell_ai`, `live_overlay` and `health_exact`,
`areatrigger_scripts_bound`, `conf_lab_keys`, `runtime_imports_resolve`, `boot_gate`, `bots_rows_excluded`).

| gate | needs module | SKIP condition |
|---|---|---|
| `bg_safe_locs` | `mod-world-safe-locs` (`world_safe_locs_alias`, `map_alias`) | `mod-world-safe-locs` not in the selection (e.g. `rows`, `mcm`) |
| `numbering_state` | `mod-tortoise-db-scripts` (`mcm_import_state`, `mcm_content_version`) | `mod-tortoise-db-scripts` not in the selection (e.g. `mcm`, `cpp`) |

The `stock world` SKIP of `bg_safe_locs` and `health_exact` stays; the module check comes first.
The Linux twin has no `numbering_state` gate yet; its table already lists it.

### Runtime DLL rules

`runtime_dll_dir` is a Windows option. The dependencies come from vcpkg: `vcpkg_dir` (default
`VCPKG_ROOT`) and `vcpkg_triplet` (default `x64-windows`) give the prefix
`<vcpkg_dir>\installed\<triplet>`, which is passed to CMake as `-DCMAKE_PREFIX_PATH`,
`-DACE_ROOT` and `-DBOOST_ROOT`. The runtime DLLs needed are the DLLs imported by the
binaries (`mangosd.exe`, `realmd.exe`, the module DLLs), resolved transitively from the vcpkg bin directory
(PE import tables; Windows system DLLs excluded), plus the runtime-loaded companions that no import table
names (`legacy.dll`, the OpenSSL 3 legacy provider the core loads by name for RC4; a hard dependency). With `runtime_dll_dir` set only that folder is searched; if empty,
search `<prefix>\bin`, the MariaDB/MySQL `bin` folder next to `database.mysql`, and `PATH`.
If a required one is not found, stop with a clear error naming it (CMake does not package
them). The DLLs found are copied next to the server executables and listed as `runtime_dlls`
in the resolved summary (with `vcpkg_prefix`; `runtime_imports` lists staged, runtime-loaded, system
and unresolved names). The gate `runtime_imports_resolve` checks that every import of a staged
executable or module is a system DLL or beside the executable (and that `legacy.dll` is there); it
stays import-based, the runtime-loaded companions are checked by name next to it. The Linux twin does
not stage DLLs; its gate `runtime_imports_resolve` runs `ldd` (no `not found`) and
`openssl list -providers -provider legacy -provider default`.

If `source.dir` does not exist yet and `source.repo_url` is set (fresh checkout) with no
`runtime_dll_dir`, runtime DLL resolution is deferred until after the source clone and
before build/staging; `-CheckOnly` reports it as deferred instead of failing before the
checkout exists. If `runtime_dll_dir` is configured it is validated immediately.

### First account and secrets

- `first_account.username` defaults to `ADMIN` when the property is omitted/null; an
  explicitly empty username skips account creation.
- `first_account.password` may be empty. When creating a new account with an empty
  password, generate a random 16-character password, print it only once in the final
  summary, and store it only in `<server_dir>/testlab.account.txt`.
- If the account already exists, leave the account row and password unchanged and say so.
- Never print a configured password anywhere; never put any password (database or
  account) in logs or `testlab.resolved.json`.

## Windows installer steps

1. **Preflight:** load/validate the JSON config, selection, bots, ports (1-65535),
   paths, tools, client `Data/` when extraction is enabled and `-NoExtract` is not set,
   data layout when extraction is disabled, runtime DLLs (deferred after clone on a
   fresh checkout with no `runtime_dll_dir`, reported clearly by `-CheckOnly`), and DB
   connectivity (`SELECT 1`), the module selection (`modules.off`), and the world
   source inputs (source db / dump file / work prefix). Print the selected mode, bots
   linkage, derived CMake flags and the install plan (modules on/off, world steps,
   gates). Stop before any write when an input is missing (except deferred runtime DLL
   lookup and the module list of a not yet cloned source). `-CheckOnly` is this dry run.
2. **Source/db repos:** resolve/clone/fetch as above and verify required files. Resolve
   deferred runtime DLLs after the source checkout and before build/staging.
3. **Build:** stage the bots junction when enabled and remove a stale
   `modules/TortoiseBots` junction/symlink when `bots=off` (never delete a real
   directory); configure and build Release; verify `bin/Release/mangosd.exe` and
   `bin/Release/realmd.exe`.
4. **Extraction:** when `extract.enabled` and not `-NoExtract`, skip only when `<data_dir>`
   has exact counts `dbc/`=158, `maps/`=2805, `vmaps/`=6940, `mmaps/`=2029; otherwise run
   `<source>/tools/extract_all.ps1 -ClientDir ... -OutputDir ... -Flags ... -Threads ...
   -ExtractorDir <extractor_dir or source/bin/Release>`. Ensure
   `<data_dir>/5875/{dbc,maps,vmaps,mmaps}` are directory junctions to the top-level
   folders (the core appends `5875/`). With `-NoExtract` and `extract.enabled`, still
   ensure/verify those `5875/` links when `<data_dir>` exists. Print final counts.
5. **DB prep:** perform existence/backup/non-empty guard/`-ForceDb` handling (backup
   existing target DBs first; refuse any non-empty target DB without `-ForceDb`; drop
   all four configured DBs with `-ForceDb`), run `setup_databases.ps1` without a
   command-line password (child `MYSQL_PASSWORD`), verify `migrations`, build the world
   content (`pipeline` / `dump` / `stock`, above), sync core migrations, apply the module
   SQL, then the bots SQL when bots is on.
6. **Server layout/templates:** create
   `<server_dir>/{bin,etc,etc/modules,logs,bin/modules}`; copy `mangosd.exe`,
   `realmd.exe`, the DLL of every selected module (stale DLLs of modules no longer
   selected are removed), bots DLL when dynamic, and the runtime DLLs next to the
   executables. Copy selected modules'
   `conf/*.conf.dist` to `<server_dir>/etc/modules/<basename>.conf` (the core config
   loader reads `etc/modules/` relative to `mangosd.conf`). Copy
   `<build_dir>/src/mangosd/mangosd.conf.dist` and
   `<source>/src/realmd/realmd.conf.dist.in` to `etc/mangosd.conf` and
   `etc/realmd.conf`, replacing DB connection lines, `DataDir`, `LogsDir`,
   `WorldServerPort`, `BindIP = "0.0.0.0"`, `SkipCinematics = 1`, `ShowHealthValues = 1` (exact health in the client; lab checks read exact max HP) and every gameplay key listed in `conf_lab_keys.py` (`ServerTrace.Enable`, `ThreatRadius`, `Visibility.Distance.Continents/Instances`, `DynamicRespawn.*`, `AllowTwoSide.*`, `GM.*` ... at the values of the reference lab),
   `SOAP.Enabled = 0`, `SOAP.Port`, `RealmServerPort`, and adding
   `VanillaLayoutMaxBuild = 7272` to `realmd.conf`. Keep all other defaults.
   Write `<server_dir>/etc/testlab.resolved.json` with resolved non-secret values
   (including `selected_modules`, `off_modules`, `world_source`). Then the self-check
   gates (above); any FAIL stops here.
7. **Logon rows:** replace `realmlist` id 1 with the configured realm name/addresses/
   world port (`icon=1`, `realmflags=0`, `timezone=1`, `allowedSecurityLevel=0`,
   `population=0`, `gamebuild_min=0`, `gamebuild_max=0`, `flag=2`, `realmbuilds`
   `5875 6005 6141  7272`), and ensure the 1.18.1/7272 Win x86 `allowed_clients` row
   (`integrity_hash=95EDB27C7823B363CBDDAB56A392E7CB73FCCA20`) idempotently.
8. **First account:** create the account in `<prefix>_logon` using `account_srp6.py`
   with the core's SRP6 `v`/`s` formula (ASCII upper-case normalization, SHA1 of
   `USER:PASSWORD`, little-endian salt hashing, little-endian SHA1 for x, and verifier
   `7^x mod N`), insert/replace `account_access` (`RealmID=1`), preserve existing
   accounts, and handle generated-password storage as above.
9. **Start:** when `start` is true and not `-NoStart`, start `realmd.exe -c
   ..\etc\realmd.conf` and `mangosd.exe -c ..\etc\mangosd.conf` from `bin/` as normal
   children, capturing stdout/stderr to `logs/installer-realmd.log` and
   `logs/installer-mangosd.log`. Wait up to 120 s for `World initialized.` in
   `<server_dir>/logs/Server.log` and for the world/realm TCP ports to accept. Verify
   `Loaded dynamic module <module>` for every selected module and, when
   `mod-tortoise-db-scripts` is selected, `MCM ABI ... api=X.Y`. For `bots=dynamic`,
   verify `Loaded dynamic module TortoiseBots`. Print a PASS/FAIL
   summary (ports, DB names, account username, generated password only if generated)
   and next steps. On failure stop only the processes this installer started and exit
   non-zero.

## Linux twin status

`setup-testlab.sh` implements the same contract and config schema as the Windows installer
(selections `all`, `mcm`, `rows`, `cpp`, `both`; `modules.off`; `database.world`; `gates`),
reading the JSON config through one `python3` helper. It has been run to PASS on a Linux lab
host with selection `all`. It requires `pwsh` for the PowerShell companion scripts.
`tools/extract_all.ps1` is Windows-only, so client extraction on Linux is not run (use
`extract.enabled=false` or `data_source` with pre-extracted data). Linux `Unix Makefiles`
build outputs live under `<build_dir>`, not `<source>/bin/Release`. It must never include
secrets in logs and must not run destructive commands outside the configured paths/prefix.

## Raid script names

The rows package files `53_raid_script_name_shadow.sql` and `54_raid_script_name_shadow_module_scripts.sql` clear the script names that
`49`-`52` set on raid creatures, so that a rows-only world (selection `rows`) runs the rows and no name points to a script nobody registered.
With selection `all` the raid modules are built and register those names: both installers skip 53 and 54 and the names stay set. A raid module
listed in `modules.off` of selection `all` leaves its names without a script; `tools/testlab_pipeline/module_script_names.py` clears them.

### Names of modules that are not built

The world data names the script of every Tortoise module. Step 05a (`unbuilt_script_names.py`) clears, in the tables the core reads, the names that
only a module not built into this install registers (names the legacy tree under `src/` or a built module registers stay). Selection `all` builds
every module, so there it clears only what `modules.off` removes. The legacy tree itself is always compiled (`USE_SCRIPTS=OFF` does not link).
