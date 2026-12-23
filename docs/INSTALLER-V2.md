# Testlab installer v2

Installer: `tools/testlab_pipeline/Install-Testlab.ps1` (Windows, the tested path).
Contract: `tools/testlab_pipeline/selection.contract.md`. Example config:
`tools/testlab_pipeline/testlab.config.example.json`.

v1 built the core plus at most one rows DLL on a stock vmangos world. v2 installs what the
reference server runs: every module, a converted Tortoise world, the module SQL, and a
self-check that decides PASS or FAIL before the server starts.

## 1. Module selection: all modules, with an off list

- `selection: "all"` is the default (also when the key is missing). A module is every
  folder under `modules/` that has a `src/` folder (the CMake discovery rule). `TortoiseBots`
  is excluded; the `bots` key controls it.
- `modules.off` lists the folder names to switch off. Names are case-sensitive. An unknown
  name is an error, so a typo cannot leave a module on.
- CMake: `-DMODULES=dynamic -DMCM_CPP_COMPILES=OFF` plus one
  `-DMODULE_<NAME>=dynamic|disabled` per discovered module. Each module gets an explicit
  value, so a reused build folder never keeps a stale cache entry. The build target is
  `ALL_BUILD`. Afterwards every selected module's DLL must exist.
- Server layout: the DLLs and `conf/*.conf.dist` of the selected modules only. A DLL in
  `bin/modules` that belongs to a module no longer selected is removed (mangosd loads every
  DLL there).
- Start: every selected module needs a `Loaded dynamic module <name>` boot line.
- **`modules/COMPILES.txt`** is the legacy allow-list, read only by `-DMCM_CPP_COMPILES=ON`
  (selections `cpp` and `both`). An empty `COMPILES.txt` means "no C++ module", never "all".
  Selection `all` ignores the file. Its header now says so.
- `mcm`, `rows`, `cpp` and `both` keep their v1 meaning; `modules.off` with them is an
  error.

On today's tree (core main 0b30b445d) `all` discovers 150 modules, the same 150 DLLs as
the reference build (`MODULES=dynamic`). Lab-only modules (`mod-lab`, `mod-probe`,
`mod-trttemplate`) are modules like any other. Put them in `modules.off` for a
player-facing install.

## 2. World database

Every route starts from the stock vmangos base: the db repo's `setup_databases.ps1` creates
the four databases, then the core migrations are synced. `database.world.source` then picks
how the world gets its content.

### 2. Routes at a glance

- `dump` (default, the public route): `database.world.dump.url` + `sha256`, or the database repository's `sql/world-converted.source`
  (`asset_url`, `asset_sha256`), name the converted world dump, a release asset. The installer downloads it into `<root>/downloads`,
  verifies the SHA-256 (a download without a SHA-256 is refused) and imports it. `dump.file` replaces the download with a local file
  (offline machines, tests). A `<asset>.manifest.json` next to it is printed. Gates whose tool the database repository does not carry
  (the private conversion and audit tools: `carry_src`, `generic_spell_ai`, `flags_extra_remap`, `live_overlay`) report SKIP with the
  reason; they ran at the producer of the dump.
- `stock`: the vmangos base (downloaded and verified by the database repository's `setup_databases`) plus the rows package.
- `pipeline`: the own-source mode, below. It needs your own Tortoise source (`source_db`, `source_dump` or `tortoise_sql_dir`) and the
  private conversion tools in the database repository; the public database repository carries neither.

### 2a. `pipeline` (own-source mode): convert a Tortoise source

This is the db repo's `tools/db/regen_world_live.sh` chain. The stock world created above is
the base, so no separate `mcmwork_vmbase` is needed.

1. `live_overlay stage`: source DB + `sql/live_overlay/live_only_rows.sql` -> `<w>_srclive`
2. `convert_c0` -> `<w>_vm` (schema layer)
3. clone the stock world into `<w>_conv`, then `widen_to_source`
4. rows package `00_schema` (module), `10_conditions`, `20_generic_scripts`, `30_hook_tables` (database repository `sql/rows_package`)
5. `convert_run --groups C1,C3,C2,C4,C5,C7,C6 [--table-list]`
6. package overlays `40,45,46,47 (table, then rows),48,55,90,91`, then `sql/overlay/90_repo_newer_values.sql`,
   then the package's remaining files (`49-54`, `56`, `57-59`, `60`, `61`, `62`, in name order, so 53 and 56 run after the rows of 49-52 whose `ai_name` and condition ids they read, and 60 after 57-59, whose rows its condition repointing covers), which the reference setup also applies,
   then `sql/overlay/98_gnomeregan_upstream.sql` (the upstream Gnomeregan rework, in the position `regen_world_live.sh` uses: after
   `97_dangling_conditions.sql`, before `health_multiplier`; `database.world.pipeline.apply_overlay_98`, default `true`, set `false`
   only to isolate the CHECKSUM TABLE diff against an older pair).
   The package is two folders read in one name order: the module's mechanism files
   (`modules/mod-tortoise-db-scripts/sql/import`: `00`, `47_drop_legacy_script_table`, `55`, `90`) and the content of the
   database repository (`db_repo.dir`/`sql/rows_package`, required for every selection that applies the rows package;
   `tools/testlab_pipeline/package_order_check.py` proves the order equals the one before the content moved)
7. `carry_src apply`, the last write, then the conversion gates
8. move `<w>_conv` into `<prefix>` (`RENAME TABLE`), then drop the work DBs (unless
   `keep_work_dbs`)

`<w>` is `pipeline.work_prefix`, default `mcmwork_<prefix>`. `convert_run.py` only accepts
target names that start with a safe prefix (`pipeline.safe_db_prefixes`, default `["mcmwork_"]`, plus `<database.prefix>_`; the list reaches it as `MCM_SAFE_DB_PREFIXES`). Leftover work DBs are refused unless `-ForceDb` is given.

The db tools hard-code the lab server (`127.0.0.1:3317`, `mangos`); the mysql/mysqldump binaries come from `MCM_MYSQL` / `MCM_MYSQLDUMP`, which the installer sets.
The installer runs them through `tools/testlab_pipeline/dbtool_shim.py`. The shim rewrites
every mysql/mysqldump call to the configured client, host, port and user, and passes the
password only in `MYSQL_PWD`. The db repo is not changed.

**Source DB.** The Tortoise world the conversion starts from. The installer takes the first of:

1. `pipeline.source_db` (default `tw_world_src`) when it exists on the server: used as is (the lab).
2. `pipeline.tortoise_sql_dir`: an optional path to a local checkout of the Tortoise `sql/` files (the Tortoise development line). The db repository's `tools/db/build_repo_world.py` builds `<w>_src`:
   `base/tw_world_*.sql`, then the 93 client-DBC tables the Tortoise repo has no base file for
   (`sql/tortoise_source/client_dbc_tables.sql`, schema only), then `database_updates/world/*.sql` and
   `wip_updates/*.sql`, in name order. Any file with an error stops the install (log `source-build.log`).
3. `pipeline.source_dump`: a dump of your own source database, imported into `<w>_src`, then checked against the SHA-256
   (`source_dump_sha256`, else `<file>.sha256`) and, when `tw_world_src.counts.tsv` sits next to it, every table's row count.

Setting both `tortoise_sql_dir` and `source_dump` is an error. A built or imported `<w>_src` is a work database
(dropped at the end unless `keep_work_dbs`).

A fresh machine on the default route needs the core checkout, the db repository and a MySQL/MariaDB server: the stock base comes
from the db repository's `setup_databases.ps1` (downloaded and verified), the world from the dump asset.

**Built vs dumped source.** At Tortoise development line commit `4a5eafd08`, `build_repo_world.py` gives the same 300 tables
and 1,416,955 rows as the lab's `tw_world_src`. 282 tables are byte-equal (`CHECKSUM TABLE`). 18 tables differ only
in FLOAT values: the lab's `tw_world_src` and the published dump went through a mysqldump, which writes a FLOAT
with 6 significant digits, while the build keeps the digits of the Tortoise SQL. A mysqldump round trip of the
built database is `CHECKSUM TABLE`-equal to `tw_world_src` in all 300 tables. The dump is what the reference worlds
were converted from.

**Private inputs, and what replaces them on a fresh machine:**

| input | private? | used by | without it |
|---|---|---|---|
| `tw_world_src` | Tortoise data | the conversion | the db repo's `dumps/tw_world_src` (not part of this repository) or `tortoise_sql_dir` |
| `tw_world_cur` (live dump) | yes, lab only | `live_overlay build`/`diff` (making `sql/live_overlay/live_only_rows.sql`), `live_overlay check`, `generic_spell_ai` source | `live_overlay stage` needs only the committed `live_only_rows.sql`. `live_overlay check` runs with `--cur <w>_srclive` (the source plus the staged live rows): it proves every staged live-only row reached the converted world. `generic_spell_ai` compares with the source |
| a table list file (a TSV of table names) | no | `convert_run --table-list` | optional; leave `table_list` empty |

Only regenerating `live_only_rows.sql` after a new live dump needs `tw_world_cur`; that is a lab task, not an
install step.

**Work database names.** The pipeline tools refuse other target names, so every work database is `mcmwork_*`:
`convert_run.py` and `live_overlay.py stage` accept `mcmwork_*`, and `convert_c0.py` accepts a new `mcmwork_*`
database (an existing one only with `--drop-existing`). C0's `creature_template` override reads the vmangos
class-level stats from `--base` (the stock world), not from a fixed `mcmwork_vmbase`.

### 2b. `dump` (option): load a published converted world

- `dump.file` is a `.sql` or `.sql.gz` mysqldump of a pipeline result, for example the
  reference world.
- `dump.sha256` is checked when set. `<file>.manifest.json` (source SHAs, db repo SHA, gate
  results of the producer) is printed when present.
- `<prefix>` is dropped and re-created with `utf8mb4_general_ci`, then the dump is imported.
  The dump must contain a `migrations` table.
- Produce a dump with:
  `mysqldump --single-transaction --routines --triggers --events --hex-blob --skip-add-locks <world> | gzip -6`

Measured on `a work database` (348 tables): 166 MB plain, **36 MB gzip**, about 3 s each.

### 2c. `stock`

The plain vmangos world, the v1 behaviour. With `mod-tortoise-db-scripts` selected, the rows
package is imported (`apply.py --package-dir <db_repo.dir>/sql/rows_package`) and checked against the counts in the package's own `EXPECTED.txt` (v1 hard-coded
6704; the package says 6705).

**What a stock boot reports, and why.** The rows package was cut from a Tortoise world; on a plain vmangos base it
refers to content the base does not have (items, quests, creatures, loot of Tortoise-only content, maps 35/45/532/800-822
that stock `Map.dbc` lacks). The server still boots; the boot gate (`--stock`, set by the installer on this route
only) sorts every ERROR/warning line into a named class and fails on any line outside the classes:

- *base floor* (`base_floor_*`): lines a pristine vmangos base with no module and no package produces already
  (taxi/transport/gameobject/game_event/dbc/loot/eventai/spell/display/empty).
- *`tortoise_map_absent`*: rows keyed to a Tortoise map id that stock `Map.dbc` lacks (instance slots, map and
  instance hooks, aura events, type-33 conditions, creatures and EventAI rows on those maps).
- `package_*` (warnings only): rows of the package that name Tortoise content the base lacks, four documented causes:
  `package_script_without_caller` (scripts whose creature/quest/object is absent), `package_script_target_absent`,
  `package_content_absent` (quests, items, loot, displays), `package_condition_target_absent`. They are kept, not dropped:
  the same package serves the converted world, where every target exists.
- `module_*` (selection `all` on stock): the modules are built and boot, their Tortoise data is not there.
  `module_script_without_rows` (a registered C++ script whose `script_name` no row names), `module_data_item_absent`
  (shop rows naming absent items), plus `tortoise_map_absent` for the module form of the instance-slot refusal and the
  custom battleground maps 26/27. Counted by fixtures; a new kind of line fails the gate.
- `No script found for script_name X` does not appear: a carried row naming the C++ script of a module that is not
  selected is cleared by step 05a (`unbuilt_script_names.py`, the same selection logic as on the other routes).
- `Script registering but script_name X is not assigned`: an upstream raid script whose rows replaced it; its
  `script_name` is cleared by design (53/54). The script is simply not used.

The counts and the classes are fixed by `boot_gate_stock_test.py`; a new unclassified line fails the gate.

### 2d. Module SQL (every route)

The installer applies `modules/<m>/data/sql/<kind>/*.sql` of each selected module:

- `world` files first, into `<prefix>`;
- then `character` / `characters` files, into `<prefix>_characters`, and `auth` files, into
  `<prefix>_logon`.

Each pass runs in byte order of the full path, the same order the reference setup uses. Today
that is 37 files in 32 modules, about 305 KB. Then the bots SQL, when bots is on.

### Recommendation

**The default is `dump`; `pipeline` is the own-source mode.**

- The pipeline traces every row to a Tortoise repo SHA (the source dump's README names it),
  a db repo SHA and a core SHA, and it is the only route that shows the conversion still
  works. Its source comes from your own Tortoise database, dump or repo checkout; it takes tens
  of minutes.
- The dump takes minutes and gives exactly the world that passed the checks. Use it for a
  fresh machine or a CI box, from a dump produced by the pipeline.

**Legal and size.** Both routes put Tortoise world content on the machine; this repository does not contain it.

- The Tortoise source world is not part of this repository or of the public database repository. The pipeline route
  reads your own copy (`source_db`, `source_dump` or `tortoise_sql_dir`).
- The converted world dump (`dump` route, about 36 MB gz / 166 MB plain) is a build product of the pipeline: a release
  asset of the database repository, not committed.

## 3. Self-check gates

Each gate is PASS, FAIL or SKIP, and a SKIP gives its reason. Any FAIL stops the install
before the logon rows and the start. The table is printed in the summary and written to
`<server_dir>/etc/testlab.gates.json`; the logs go to the run dir.

| gate | tool | when |
|---|---|---|
| `generic_spell_ai` | `generic_spell_ai.py check` | pipeline: on the converted DB, against `live_db`/`source_db`; dump: on the world |
| `carry_src` | `carry_src.py check` + `origin` | pipeline; dump only with `gates.carry_source_db` |
| `live_overlay` | `live_overlay.py check --cur <live_db>`; without `live_db`, `--cur <w>_srclive` | pipeline |
| `bots_rows_excluded` | no `creature_template`/`creature` 95000-95067 | bots off (the recruiter NPCs stay excluded) |
| `bg_safe_locs` | `bg_safe_locs.py check --dbc <data_dir>/dbc/WorldSafeLocs.dbc` | pipeline and dump, after the module SQL (needs `mod-world-safe-locs`'s alias table) |
| `runtime_imports_resolve` | PE import tables (Windows) / `ldd` (Linux) of the staged executables and modules | after the server layout, before `boot_gate`. FAIL names the binary and the DLL/library it cannot resolve. The DLLs staged are the ones the binaries import, resolved transitively from the vcpkg bin directory; runtime-loaded companions that no import table lists (`legacy.dll`, the OpenSSL 3 legacy provider the core needs for RC4; Linux: `libssl3`'s `ossl-modules/legacy.so`) are checked by name beside it |
| `boot_gate` | `boot_gate.py` on the staged `mangosd.exe` with the generated `etc/mangosd.conf` and the world port | after the server layout. PASS needs `World initialized.` and one `Loaded dynamic module` line per selected module. `boot_max_errors` defaults to 0 and a negative value is refused: the gate FAILs on any ERROR line the allow-list does not explain. The detail also prints `unexplained warnings N` (not enforced yet) On the stock world route the gate runs with `--stock`: the lines of `stock_boot_allowlist.tsv` / `stock_warning_allowlist.tsv` (DB repo `tools/db`) are explained too, each class with one documented cause (the vmangos base against the DBC, or a Tortoise custom map the stock Map.dbc lacks); everything else stays unexplained. |

`gates.enabled=false` or `-NoGates` turns them off. The summary then says the install is
unchecked.

## 4. Bots

Unchanged and still optional: `bots` defaults to `off`. With bots off, no bots row is
imported, and the `bots_rows_excluded` gate proves that recruiter NPCs 95000-95067 (which
include 95002..95062) are not in the world.

## 5. Backup

Unchanged. Existing target databases are dumped to `<backup.dir>/<stamp>/<db>.sql` before
anything is dropped. A non-empty target needs `-ForceDb`. The pipeline work databases also
need `-ForceDb` before they are dropped.

## 6. Dry run

`-CheckOnly` validates everything and prints the plan: the modules on and off, the CMake
flags, the world steps with the work DB names, and the gates. It writes nothing. It also
catches a missing source DB, a missing dump file, a bad `work_prefix`, an unknown
`modules.off` name, and `modules.off` used with a legacy selection.

## 7. Linux twin

`setup-testlab.sh` carries the same v2 contract as `Install-Testlab.ps1`: the same config keys
(selection `all`, `modules.off`, `database.world.source` pipeline/dump/stock, the pipeline
`source_db` / `tortoise_sql_dir` / `source_dump`, `module_sql`, `gates`), the same step order, the
same `--check-only` plan text (switch aliases such as `-CheckOnly` still work), and the same
`tools/db/*.py` calls through `dbtool_shim.py` with Linux paths. Added switch: `--no-gates`.

Status: written, not run. Proven so far: `bash -n`, and `--check-only` printing the same
preflight and plan text as the PowerShell `-CheckOnly` for the pipeline (source DB present, dump
import, SQL build), dump and stock routes and for `modules.off`. Not proven: any real install on
Linux (build, DB steps, gates, boot gate). Differences on purpose: no `-A x64` generator
platform, `runtime_dll_dir` is ignored with a note (`vcpkg_dir` and `vcpkg_triplet`, the Windows dependency prefix, are ignored too), libraries are `lib<name>.so`.

## Client data version

The client data (`dbc`, `maps`, `vmaps`, `mmaps`) must be extracted with this core's extractors (data version 7.0; map tag `z1.4`, vmap `VMAP_7.0`, mmap generator 6). When the installer extracts, it builds and uses them. Every data set (a `data_source`, the extraction output, an existing data folder) is checked for the file counts (158/2805/6940/2029) and for the version by `data_version_check.py`, which reads the first bytes of a sample of 24 files per kind (first, last and evenly spaced; not every mmap). A wrong header stops the installer with `FAIL client data version: <file>: ... Regenerate the client data ... with this core's extractors`; `-CheckOnly` runs the check for a `data_source` too. Without it, data from older extractors would fail later in the server log (non-compatible map version, mmap generator mismatch) with missing terrain and pathfinding.
