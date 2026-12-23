# vmangos core with the MCM module system and Tortoise modules

This repository is a fork of [vmangos/core](https://github.com/vmangos/core) (Progressive Vanilla, a World of Warcraft 1.12 server emulator, derived from MaNGOS). It adds:

- **MCM**, a module system: optional C++ modules live under `modules/`, are built statically into `mangosd` or as dynamic libraries, and are checked against the core at load time (API version, ABI and toolchain fingerprint). The contract between core and modules is described in `MCM-ADAPTER.md`; how to write a module is in `modules/README.md`.
- **Modules ported from Tortoise WoW**: dungeon, raid, zone and event scripts, spell scripts, battlegrounds and game rules. Every module can be switched off; with a module off the core keeps its vmangos behaviour or the database rows take over.
- **A rows engine**, `modules/mod-tortoise-db-scripts`, which runs Tortoise-style script rows and conditions on the vmangos core.
- Tools in `tools/`: client-data extraction orchestration, a test-world installer (`tools/testlab_pipeline`), and checks for module drift.

The core itself carries no Tortoise-specific content; that lives in the modules. Where the core was changed, the changes are hooks and registries that modules use, documented in `MCM-ADAPTER.md`.

> **Client data must be regenerated.** The extracted client data (`dbc`, `maps`, `vmaps`, `mmaps`) has to be made with the extractors of this core (data version 7.0, as vmangos now requires). Data from older extractors or other vmangos versions does not work. Details: [Installing](#installing), step 1.

## Quick install (installer)

The fastest way to a running test server is the installer script: `tools/testlab_pipeline/Install-Testlab.ps1` (Windows) or `tools/testlab_pipeline/setup-testlab.sh` (Linux). It builds the core and its modules, prepares the databases from the database repository, boots the server and runs the self-check gates. Steps, prerequisites and the choice of world (`all`, `rows`, `both`) are in [Installing](#installing), variant A; see also [AGENTS.md](AGENTS.md), [REVIEW.md](REVIEW.md) and [docs/INSTALLER-V2.md](docs/INSTALLER-V2.md).

## Building

Requirements are those of vmangos/core: a 64-bit toolchain (Visual Studio on Windows, GCC or Clang on Linux), CMake, and the usual dependencies (Boost, OpenSSL, MySQL or MariaDB client). The bundled third-party code is in `dep/` (see `NOTICE`).

### Building on Windows

The Windows dependencies are not in the repository; install them with [vcpkg](https://github.com/microsoft/vcpkg) (triplet `x64-windows`):

```
vcpkg install ace boost openssl libmariadb zlib --triplet x64-windows
vcpkg install curl --triplet x64-windows        # only for -DENABLE_MAILSENDER=1
```

Then configure with the vcpkg prefix, from a build folder outside the source tree:

```
cmake -S <source> -B <build> -A x64 ^
  -DCMAKE_PREFIX_PATH=<vcpkg>/installed/x64-windows ^
  -DACE_ROOT=<vcpkg>/installed/x64-windows ^
  -DBOOST_ROOT=<vcpkg>/installed/x64-windows
cmake --build <build> --config Release
```

`-DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake` can be used instead of the prefix lines. `cmake --install` copies `libmariadb`, `libcrypto`, `libssl` and `zlib` DLLs from `<vcpkg>/installed/x64-windows/bin` next to the binaries (override the folder with `-DWINDOWS_RUNTIME_DLL_DIR=...`). `tools/testlab_pipeline/` does the same through its `vcpkg_dir` / `vcpkg_triplet` options.

The database client uses TLS when the server offers it and does not require it, as the older client libraries did (MariaDB Connector/C 3.4 requires TLS by default). Set `Database.RequireTls = 1` in `mangosd.conf` and `realmd.conf` to refuse unencrypted connections.

### Building on Linux

The dependencies come from the system packages. On Debian or Ubuntu:

```sh
sudo apt install build-essential cmake git libace-dev libboost-all-dev libssl-dev libmariadb-dev zlib1g-dev
# optional, only when a build option needs it: libcurl4-openssl-dev
```

`libmysqlclient-dev` works in place of `libmariadb-dev`. No `CMAKE_PREFIX_PATH` is needed; the cmake modules in `cmake/find` look in the usual system locations. The test-lab script `tools/testlab_pipeline/setup-testlab.sh` needs the same packages; the database content it applies is read from `<db_repo.dir>/sql/rows_package`, as the Windows installer does.

Out-of-source build. The default builds the core with no modules (`MODULES=disabled`). `MODULES=disabled|static|dynamic` sets the mode for every module found under `modules/`; `-DMODULE_<UPPER_NAME>=disabled|static|dynamic` overrides one module (for example `-DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic`).

```sh
# core only
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DMODULES=disabled
cmake --build build --config Release --target mangosd realmd

# core and the rows engine as a dynamic module
cmake -S . -B build-rows -DCMAKE_BUILD_TYPE=Release -DMODULES=disabled -DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic
cmake --build build-rows --config Release --target mangosd realmd mod_mod_tortoise_db_scripts

# core and every module
cmake -S . -B build-all -DCMAKE_BUILD_TYPE=Release -DMODULES=dynamic
cmake --build build-all --config Release
```

`-DMCM_CPP_COMPILES=ON` enables only the C++ modules named in `modules/COMPILES.txt` (one module directory per line). Dynamic modules are written to a `modules` folder next to the server binaries. A module built against a different core API major version or toolchain is refused when the server starts.

`modules/mod-lab`, `modules/mod-probe` and `modules/mod-real` are development and test modules; they are not needed for a normal server.

## Installing

Two variants: A uses the installer script (recommended), B lists the manual steps.

### Variant A: installer script (recommended), Windows and Linux

The installer in `tools/testlab_pipeline/` builds the core and its modules, extracts the client data, creates the four databases from the database repository, loads the world content, applies the module SQL, boots the server and runs the self-check gates (boot gate: every dynamic module loaded, no unexplained error line). It ends with `RESULT: PASS` and a first account, or it stops and names the failing step.

Prerequisites:
- this repository and the [database repository](https://github.com/kalistoking/mcm-tortoise-vmangos-db) checked out as siblings (`<root>/core`, `<root>/db`), or give both paths to `make_config.py`;
- the game client folder (the one that contains `Data/`) or an already extracted data set made with this core's extractors (data version 7.0; older data does not work, see Manual steps, step 1);
- a running MariaDB/MySQL server and its `mysql` / `mysqldump` clients; the password goes in the environment variable `MCM_DB_PASSWORD`, never in a file;
- Windows: Visual Studio 2022 or 2026 Build Tools (C++ workload), CMake, Python 3, PowerShell 5.1+, and [vcpkg](https://github.com/microsoft/vcpkg) (`vcpkg install ace boost openssl libmariadb zlib --triplet x64-windows`); Linux: GCC or Clang, CMake, Python 3, `pwsh`, and the development packages for ACE, Boost, OpenSSL, MariaDB client and zlib.

Steps (from the core root):

```
python tools/testlab_pipeline/make_config.py --os windows --root <install-root> --client-dir <client-dir> --vcpkg-dir <vcpkg-dir> --db-user <user> --out testlab.config.json
powershell -NoProfile -ExecutionPolicy Bypass -File tools/testlab_pipeline/Install-Testlab.ps1 -ConfigPath testlab.config.json -CheckOnly   # dry run, writes nothing
powershell -NoProfile -ExecutionPolicy Bypass -File tools/testlab_pipeline/Install-Testlab.ps1 -ConfigPath testlab.config.json            # the real run
```

On Linux use `--os linux` (no `--vcpkg-dir`) and `bash tools/testlab_pipeline/setup-testlab.sh --config testlab.config.json --check-only`, then without `--check-only`.

Which world (`--selection`):
- `all` (default): every module, the full Tortoise-style world. Pick this unless you have a reason not to.
- `rows`: the core and the rows engine only; the smallest build that still runs the rows package. Without the dungeon and raid modules the upstream C++ instance scripts bind on 23 maps (script_name in map_template) and the rows gated on them stay silent; use `all` (the default) to play that content.
- `both`: the rows engine plus the C++ compatibility list of the scripts (Windows).

Where the data comes from: the database repository carries the complete converted world as plain SQL files (`sql/base/world`, one file per table; derived from Tortoise WoW data converted for vmangos) together with the vmangos base of the other three databases. The default install (`--world-source repo`) only loads SQL: nothing is downloaded and nothing is converted on your machine. Later data fixes are ordinary SQL updates in `sql/database_updates`. `--world-source dump --world-dump <file>` loads a converted world dump of your own. The installer never creates the database server and asks before touching a database that already holds tables.

More: [AGENTS.md](AGENTS.md) (every question the installer needs answered, step by step, for people and for AI agents), [REVIEW.md](REVIEW.md) (what to look at), [docs/INSTALLER-V2.md](docs/INSTALLER-V2.md) (routes, gates, design).

### Variant B: manual steps

1. **Client data.** Regenerate it with this core's extractors; do not reuse data from older extractors or other vmangos versions. This core reads map files with the version tag `z1.4`, vmap files with the magic `VMAP_7.0` (raw extraction `VMAP006`) and mmap tiles built by generator version 6. Files made by older extractors or by another vmangos version carry other tags and are refused: the log shows `Map file '...' is non-compatible version (outdated?)` for maps and `MMAP:loadMap: ... was built with generator v<N>, expected v6` for mmaps, vmap files with another magic are silently not loaded, and the affected maps are not loaded, so terrain height, line of sight or pathfinding is missing there. The extractors are in `contrib/` (`-DBUILD_EXTRACTORS=ON`): `MapExtractor`, `VMapExtractor`, `VMapAssembler`, `MoveMapGenerator`. `tools/extract_all.ps1` runs all stages on Windows:
   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File tools\extract_all.ps1 `
     -ClientDir <client dir> -OutputDir <output dir> -ExtractorDir <repo root>\bin\Release
   ```
   Expose the result as `<DataDir>/<client build>/{dbc,maps,vmaps,mmaps}`; the server appends the client build folder to `DataDir`. `tools/vmangos_data_check.py --new <output dir> --old <reference data>` compares an extraction with a reference set.
2. **Databases.** Create the world, characters, logon and logs databases as described for vmangos/core, then apply the world migrations in `sql/migrations/` that are not yet recorded in the `migrations` table (the core refuses to start when one is missing). Module SQL under `modules/<module>/data/sql/` is applied by the database auto-updater when the module is allowed with `Database.AutoUpdate.AllowedModules`.
3. **Rows engine (optional).** Apply `modules/mod-tortoise-db-scripts/sql/module_tables.sql`, then the import package with `python modules/mod-tortoise-db-scripts/sql/import/apply.py --db <database> --package-dir <database repository>/sql/rows_package --host <host> --port <port> --user <user> --password <password> --mysql <path to mysql client>`. The package content lives in the database repository (`sql/rows_package`), the module keeps only its mechanism files; see `modules/mod-tortoise-db-scripts/sql/import/README.md`.
4. **Server folder.** Copy `mangosd` and `realmd` (and the dynamic modules under `modules/`), copy `mangosd.conf.dist` and `realmd.conf.dist` to `mangosd.conf` and `realmd.conf`, and set `DataDir`, `LogsDir`, the database connection strings and the ports. Module configuration templates are `conf/<module>.conf.dist` in each module; copy one to the same name without `.dist` to use it. Add the realm to the `realmlist` table and an account, then start `realmd` and `mangosd`.

## Modules

Modules are built together with the core: since API 1.80 the loader refuses a module built against older headers (the ABI hash covers the loot structs), so after pulling a core change rebuild every module and the TortoiseBots module against the same headers.

All module sources are under `modules/`; a directory with a `src/` folder is discovered by CMake. Each module has its own README (what it contains and what happens when it is switched off). Where each module comes from is listed in `modules/ORIGINS.md`. Most modules have a `modules/<name>/conf/<name>.conf.dist` with an `Enable` switch.

## License

This project is licensed under the **GNU General Public License, version 2** (`LICENSE`). It is derived from [vmangos/core](https://github.com/vmangos/core) and, through it, from MaNGOS; the upstream copyright notices stay in the files. The module sources that were copied from Tortoise WoW are distributed under GPL-2.0 as part of this derived work. New files written for this project carry `Copyright (C) 2026 the MCM contributors` and the same license.

Third-party libraries in `dep/` keep their own licenses; `NOTICE` lists them, together with the origin of each module. Some source files carry a header from the project they came from; those headers are kept as they are.
