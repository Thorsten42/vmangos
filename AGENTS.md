# AGENTS.md - installing the MCM core test environment

For AI coding agents. Read it completely before running anything.

## What this is

MCM core is a fork of the VMaNGOS 1.12.x server. It adds a module layer (`modules/`, each
module a folder `mod-*`, built as a dynamic library), a rows layer (creature and instance
scripts stored as database rows, loaded by `mod-tortoise-db-scripts`) and an installer that
builds the server, prepares the databases and boots it. The installer lives in
`tools/testlab_pipeline/`: `Install-Testlab.ps1` (Windows, the tested path) and
`setup-testlab.sh` (Linux twin; run to PASS on a Linux host with the same selection, 150 modules and all gates). The database content comes from the companion
database repository, which must be checked out too.

## Ask the human first (do not guess any of these)

1. OS: Windows or Linux.
2. Variant: `all` (every module, the default), `rows` (core + the rows module only) or `both` (only `all` plays the dungeon and raid content of the converted world, see README)
   (rows module + the C++ compatibility list; proven on Windows). These are the supported
   worlds (`cpp` and `mcm` stay rejected with the pipeline); all include `mod-tortoise-db-scripts`. A Tortoise world
   (`pipeline`/`dump`) cannot run without it, so never put it in `--modules-off`: the
   installer refuses that in preflight. A world on stock data with C++ modules (data source
   stock) is unsupported: the raid modules depend on the Tortoise data.
3. Bots: `off` (default), `static` or `dynamic`; for the last two the path of a bots checkout
   with `src/` (`--bots-dir`).
4. Install root folder (everything is created below it); the core and database repo checkouts.
5. Game client folder (contains `Data/`) OR an already extracted data set (`--data-source`,
   folders `dbc`, `maps`, `vmaps`, `mmaps`). An extracted data set MUST come from this core's extractors (data version 7.0: map tag `z1.4`, vmap `VMAP_7.0`, mmap generator 6); data from older extractors or other vmangos versions does not work. The installer checks the file counts (158/2805/6940/2029) and the version (`tools/testlab_pipeline/data_version_check.py` reads the headers of a sample of files per kind) and stops with `FAIL client data version: <file> ... Regenerate the client data ... with this core's extractors` on old data.
6. World content: `dump` (default; the converted world dump, downloaded from the database repository's release asset and
   verified by SHA-256, or a local file with `--world-dump`), `stock` (VMaNGOS base + the rows package), `pipeline` (own-source
   mode: needs your own Tortoise source database or dump; the public repositories do not carry it).
7. Windows: the vcpkg folder (`--vcpkg-dir`; else the `VCPKG_ROOT` variable is used).
8. Database: the full paths of `mysql` and `mysqldump` if they are not on PATH (`--mysql`, `--mysqldump`), host, port, user, database prefix. The password is not written to any file: the
   human exports it as `MCM_DB_PASSWORD` in the shell that runs the installer. Never ask for
   or print it.

## Preflight (what the installer itself checks)

- Git (only when a repo URL is configured), CMake 3.15 or newer, Python 3 (`python`), the
  `mysql` and `mysqldump` clients (on PATH or `--mysql` / `--mysqldump`).
- Windows: PowerShell 5.1+, Visual Studio 2022 (or 2026) Build Tools with the C++ workload, so
  CMake lists the generator `Visual Studio 17 2022` or `Visual Studio 18 2026`.
  Dependencies via vcpkg: `vcpkg install ace boost openssl libmariadb zlib --triplet x64-windows`.
- Linux: GCC or Clang, CMake, `pwsh` (PowerShell, used by the database repo's setup script),
  development packages for ACE, Boost, OpenSSL, MariaDB client and zlib.
- A running MariaDB/MySQL server that accepts the configured user (the installer runs
  `SELECT 1`). It never creates the server itself.
- Free ports: world 8085, realm 3724, SOAP 7878 (configurable); the boot gate needs the world port free.
- Disk: several GB for build, data set and databases.

## Steps

1. Check out the core and the database repository (siblings or below the install root).
2. Write the config. Run from the core root (Python 3, no packages needed):
   `python tools/testlab_pipeline/make_config.py --os windows --root <install-root> --client-dir <client-dir> --vcpkg-dir <vcpkg-dir> --db-user <user> --out testlab.config.json`
   Other flags: `--selection all|rows|cpp|mcm|both`, `--modules-off a,b`, `--bots`, `--bots-dir`,
   `--data-source`, `--data-source-mode copy|link`, `--source-dir <core-checkout>` and `--db-repo-dir <db-checkout>` (required when a checkout is not
   at `<install-root>/core` / `<install-root>/db`; the preflight error is `source.dir does not exist
   and source.repo_url is empty`), `--db-host`, `--db-port`, `--mysql`, `--mysqldump`,
   `--world-source dump|stock|pipeline`, `--world-dump`, `--world-dump-url` (+ `--world-dump-sha256`), `--db-prefix`, `--no-start`, `--force`.
   It refuses to overwrite an existing file without `--force` and never writes a password.
   On Linux the same flags apply (`--os linux`, no `--vcpkg-dir`).
3. Password: both installers use `database.password` from the file if it is non-empty, else the
   environment variable `MCM_DB_PASSWORD`. The config from step 2 leaves it empty, so set the
   variable in the same shell, no file edit: `export MCM_DB_PASSWORD='...'` (PowerShell:
   `$env:MCM_DB_PASSWORD='...'`). Get the value from the human; never print or store it. It may
   not contain `;` or `"`. An empty password is allowed if the database user has none.
4. Dry run, writes nothing, prints the plan and CMake flags:
   Windows: `powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/testlab_pipeline/Install-Testlab.ps1 -ConfigPath testlab.config.json -CheckOnly`
   Linux: `bash tools/testlab_pipeline/setup-testlab.sh --config testlab.config.json --check-only`
   Success ends with `CheckOnly: validation passed; no files were written.` Fix every error first.
5. Real run, same command without `-CheckOnly` / `--check-only`. It takes a long time (build,
   extraction, world conversion). It keeps a transcript in `<install-root>/install_console.log`.
   If the target databases already hold tables it stops; only with the human's explicit
   approval repeat with `-ForceDb` / `--force-db` (existing databases are dumped first).
   Other switches: `-NoExtract -NoBuild -NoDb -NoStart -NoGates` (Linux: `--no-extract` etc.).
6. Completion check. Windows summary: `RESULT: PASS`, lines like `  gate boot_gate PASS booted=True in
   4.0s, 150/150 dynamic modules loaded, ERROR lines N (unexplained 0, allow-listed N)`, no
   `FAIL` (`SKIP` names a module that is not selected); last line `[OK] Pipeline execution fully
   completed! ...`. Linux summary: `=== Testlab summary (PASS) ===`, a `Self-check gates:` table
   (same names; the boot_gate detail has no `unexplained` part, it is in `gate-boot.md` in the
   run folder), and the same final `[OK]` line. A run with `-NoGates` / `--no-gates` is
   unchecked, do not call it done.
   Linux differs from Windows: client extraction is not run (give `--data-source`, usually
   with `--data-source-mode link`), the build uses system packages instead of vcpkg, the
   runtime check is `ldd` (gate `runtime_imports_resolve`), and `pwsh` is required.
7. The servers are already started by step 16 (the summary prints their PIDs and ports). Do
   not start them a second time. First-account name and a generated password are printed once
   at the end of the summary: pass them to the human, do not store them anywhere.
   Stop later by PID: `Stop-Process -Id <pid>` (Linux `kill <pid>`). Linux prints the generated
   password to the terminal only (not the log) and keeps it in `<server_dir>/testlab.account.txt`.

## Safety rules

- One install at a time on a machine. Never start a second one, never edit the core checkout
  while the installer runs.
- The installer drops and rebuilds only the four databases `<prefix>`, `<prefix>_characters`,
  `<prefix>_logon` and `<prefix>_logs` (plus disposable work databases of the world
  conversion). Use a prefix
  that belongs to this install; never point it at a database someone else uses.
- Passwords only through `MCM_DB_PASSWORD` (or the config file if the human prefers); never
  print, log or commit them.
- Kill only processes you started, by PID, never by image name. Ctrl+C ends the installer and
  the processes it started; for a run whose window is gone use
  `Stop-Testlab.bat -ConfigPath <config>` or `-Root <install-root>` (Linux `stop-testlab.sh
  --config <config>` or `--root <install-root>`); it kills the PID in `install_running.lock`.
- No `git push`, no force-reset of a checkout; the installer only fast-forwards.
- A failed run: read the message, fix the cause, rerun. Do not remove folders to "clean up".

## Errors seen in real installs

| Message or symptom | Cause and fix |
|---|---|
| `MySQL client (database.mysql) ('mysql') was not found on PATH and no path was configured.` (same for the mysqldump client) | The clients are not on PATH. Ask the human for their full paths and pass `--mysql` / `--mysqldump` (config `database.mysql`, `database.mysqldump`). |
| Preflight data check complains about the client folder although a data set is given | With `--data-source` the extraction is off and the client archives are not checked; give `--data-source` and no `--client-dir`. |
| `Another install is already in progress on this machine` (or `Another install already holds ...`) | A mutex and `<install-root>/install_running.lock` allow one run. Wait for it; if the first run is gone, stop its PID named in the lock with `Stop-Testlab`. A message that the session may not open the mutex means the other run is elevated or another user's: start the same way. |
| `Required runtime DLLs not found: ... libmariadb.dll` / gate `runtime_imports_resolve` FAIL `mangosd.exe imports z.dll` | The dependency DLLs are not in the vcpkg prefix. Run the vcpkg install line above for the triplet, set `vcpkg_dir` (or `runtime_dll_dir` to a folder with `libcrypto-3*.dll`, `libssl-3*.dll`, `libmariadb.dll`, `z.dll` or `zlib1.dll`, and OpenSSL's `legacy.dll`), rerun. |
| Server or installer cannot connect after the MariaDB client is 3.4 or newer (TLS refused by a server without TLS) | Connector 3.4+ demands TLS. The core sets TLS optional unless `Database.RequireTls = 1`; keep `Database.RequireTls = 0` in `mangosd.conf` and `realmd.conf`, and use a core build that contains that option. |
| `FAIL client data version: <file>: ...` | The data was made by older extractors or another vmangos version. Regenerate it with this core's extractors (give `--client-dir` without `--data-source`, or extract by hand, step 1 of the manual install). |
| `data_source not found` / `missing dbc under data_source` / `data_source is not a complete data set (expected dbc=158 maps=2805 vmaps=6940 mmaps=2029)` | `--data-source` must be a finished extraction with those four folders and counts. Without it give `--client-dir` so the installer extracts (`Client Data folder not found` = wrong `client_dir`). |
| `vcpkg_dir has no installed packages for triplet 'x64-windows'` | `vcpkg_dir` must be the vcpkg root that contains `installed/x64-windows`. |
| `Database connectivity check failed (SELECT 1)` | Server not running, wrong host/port/user, or the password is not set: export `MCM_DB_PASSWORD`. |
| `Target database(s) already contain tables ... without -ForceDb` | Expected guard. Get the human's approval, then `-ForceDb`. |
| `Pipeline world source: source database ... does not exist` | Use the default `--world-source dump` (or `stock`); the pipeline route needs your own source (`--world-source-dump`). |
| `The rows package needs mod-tortoise-db-scripts ...` | A `pipeline`/`dump` world was asked for with the rows module off (`modules.off`, or selection `cpp`/`mcm`). Use selection `all` or `rows` without turning the module off. |
| `gates.boot_max_errors must be 0 or more` | A negative value (report only) is refused for an install; remove it (default 0). |
| gate `boot_gate` FAIL with `(unexplained N, ...)`, N above 0 | The core logged ERROR lines the allow-list does not explain. Read `gate-boot.md` in the run folder and root-cause each class; never raise `boot_max_errors`. |
| `modules.off names module(s) that do not exist under modules/` / `modules.off is used only by selection 'all'` | Module folder names are case-sensitive; use selection `all`. |
| `Invalid selection` / `Invalid bots value` / `bots_dir does not contain a src/ folder` | Use the listed values; give a bots checkout with `src/`. |
| gate `boot_gate` FAIL `world port 8085 is in use` | Another server holds the port; change `ports` or let the human stop it. |
| `No supported Visual Studio generator found` | Install the VS Build Tools C++ workload or set `cmake_generator` in the config. |

## Maintainer checks (not part of an install)

- Installer tests, no database or build needed: `python tools/testlab_pipeline/installer_parity_test.py` (the Windows and Linux
  installers agree on config keys and steps), `installer_look_test.py` (look of the summary), `make_config_test.py`; run them
  after changing either installer.
- Interface acceptance (what the interface repository's `spec/G-stability.md` names): `tools/mcm/abi_diff.py`,
  `abi_vtable_check.py`, `enum_compare.py` and `module_drift.py` with their `*_test.py`; see the docstring of each script. Run
  them before changing the module API.
