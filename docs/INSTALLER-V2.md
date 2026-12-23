# Testlab installer v2

Installer: `tools/testlab_pipeline/Install-Testlab.ps1` (Windows, the tested path).
Contract: `tools/testlab_pipeline/selection.contract.md`. Example config:
`tools/testlab_pipeline/testlab.config.example.json`.

v1 built the core plus at most one rows DLL on a stock vmangos world. v2 installs what the
reference server runs: every module, the converted world, the module SQL, and a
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

- `repo` (default, the public route): `setup_databases` of the database repository loads the complete converted world from its
  `sql/base/world` folder (converted once with selection `all`; other rows selections get the two package files that clear the raid
  script names). Only SQL is loaded. Gates whose tool the database repository does not carry report SKIP with the reason.
- `stock` (a database repository that carries the vmangos world base instead): vmangos base plus the rows package.
- `dump` (option, your own file): `database.world.dump.file` names a `.sql` or `.sql.gz` converted world dump you made yourself
  (`dump.sha256` is checked when set); no dump is published and there is no download route. The same SKIP rule applies.

### 2b. `dump` (option): load a converted world dump of your own

- `dump.file` is a `.sql` or `.sql.gz` mysqldump of a converted world.
- `dump.sha256` is checked when set. `<file>.manifest.json` (source SHAs, db repo SHA, gate
  results of the producer) is printed when present.
- `<prefix>` is dropped and re-created with `utf8mb4_general_ci`, then the dump is imported.
  The dump must contain a `migrations` table.
- Produce a dump with:
  `mysqldump --single-transaction --routines --triggers --events --hex-blob --skip-add-locks <world> | gzip -6`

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

**Legal and size.** The database repository carries the converted world, derived in part from Tortoise WoW data; see its `NOTICE`.

## 3. Self-check gates

Each gate is PASS, FAIL or SKIP, and a SKIP gives its reason. Any FAIL stops the install
before the logon rows and the start. The table is printed in the summary and written to
`<server_dir>/etc/testlab.gates.json`; the logs go to the run dir.

| gate | tool | when |
|---|---|---|
| `generic_spell_ai` | `generic_spell_ai.py check` | dump: on the world |
| `carry_src` | `carry_src.py check` + `origin` | dump with `gates.carry_source_db` |
| `bots_rows_excluded` | no `creature_template`/`creature` 95000-95067 | bots off (the recruiter NPCs stay excluded) |
| `bg_safe_locs` | `bg_safe_locs.py check --dbc <data_dir>/dbc/WorldSafeLocs.dbc` | after the module SQL (needs `mod-world-safe-locs`'s alias table) |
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
anything is dropped. A non-empty target needs `-ForceDb`.

## 6. Dry run

`-CheckOnly` validates everything and prints the plan: the modules on and off, the CMake
flags, the world steps and the gates. It writes nothing. It also
catches a missing dump file, the removed `pipeline` source, an unknown
`modules.off` name, and `modules.off` used with a legacy selection.

## 7. Linux twin

`setup-testlab.sh` carries the same v2 contract as `Install-Testlab.ps1`: the same config keys
(selection `all`, `modules.off`, `database.world.source` repo/dump/stock, `module_sql`, `gates`), the same step order, the
same `--check-only` plan text (switch aliases such as `-CheckOnly` still work), and the same
`tools/db/*.py` calls through `dbtool_shim.py` with Linux paths. Added switch: `--no-gates`.

Status: written, not run. Proven so far: `bash -n`, and `--check-only` printing the same
preflight and plan text as the PowerShell `-CheckOnly` for the dump and stock routes and for `modules.off`. Not proven: any real install on
Linux (build, DB steps, gates, boot gate). Differences on purpose: no `-A x64` generator
platform, `runtime_dll_dir` is ignored with a note (`vcpkg_dir` and `vcpkg_triplet`, the Windows dependency prefix, are ignored too), libraries are `lib<name>.so`.

## Client data version

The client data (`dbc`, `maps`, `vmaps`, `mmaps`) must be extracted with this core's extractors (data version 7.0; map tag `z1.4`, vmap `VMAP_7.0`, mmap generator 6). When the installer extracts, it builds and uses them. Every data set (a `data_source`, the extraction output, an existing data folder) is checked for the file counts (158/2805/6940/2029) and for the version by `data_version_check.py`, which reads the first bytes of a sample of 24 files per kind (first, last and evenly spaced; not every mmap). A wrong header stops the installer with `FAIL client data version: <file>: ... Regenerate the client data ... with this core's extractors`; `-CheckOnly` runs the check for a `data_source` too. Without it, data from older extractors would fail later in the server log (non-compatible map version, mmap generator mismatch) with missing terrain and pathfinding.
