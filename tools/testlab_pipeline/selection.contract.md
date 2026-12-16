# MCM testlab selection contract (authoritative)

This file is the source of truth for `Install-Testlab.ps1`, `setup-testlab.sh`, and
`testlab.config.example.json`. The installer reads one JSON config file, derives the
CMake arguments from `selection` and `bots`, and writes the resolved non-secret values to
`<server_dir>/etc/testlab.resolved.json`.

No lab path, world port, or database is hard-coded by the installer. Every path comes
from the config file or an explicit script parameter. The installer must not touch the
lab worlds, ports, or databases.

## Selections

`selection` is required and must be exactly one of `mcm`, `rows`, `cpp`, `both`.
Anything else is a clear error before any write.

| selection | CMake configure flags | what is built |
|---|---|---|
| `mcm` | `-DMODULES=disabled` | core only (`mangosd`, `realmd`), no content module |
| `rows` | `-DMODULES=disabled -DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic` | core + rows DLL (`mod-tortoise-db-scripts`) |
| `cpp` | `-DMODULES=disabled -DMCM_CPP_COMPILES=ON` | core + only the C++ modules listed in `<source>/modules/COMPILES.txt` (currently empty, so core only) |
| `both` | `-DMODULES=disabled -DMCM_CPP_COMPILES=ON -DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic` | rows DLL + the C++ list |

The rows module target is `mod_mod_tortoise_db_scripts`; its Windows output is
`<source>/bin/modules/Release/mod-tortoise-db-scripts.dll`. When `modules/COMPILES.txt`
is empty, `cpp` and `both` do not require a C++ module target. A module listed in
`COMPILES.txt` is a module directory name under `modules/` (for example `mod-foo`) and
its dynamic DLL is selected from `<source>/bin/modules/Release`.

## Bots flag

`bots` is `off` (default), `static`, or `dynamic`. Any other value is an error.

- `off`: no bots flag, no bots link.
- `static` / `dynamic`: requires non-empty `bots_dir` pointing at a TortoiseBots checkout
  containing `src/`. Adds `-DMODULE_TORTOISEBOTS=<static|dynamic>`.
- The checkout is linked into `<source>/modules/TortoiseBots` without modifying the
  external repository: a directory junction on Windows (fallback `mklink /J`) and a
  symlink on Linux.
- If `bots` is on and `bots_dir` is empty or missing `src/`, stop with a clear error.
- For `dynamic`, the bots DLL is staged into the server module directory; for `static`
  the bots code is linked into `mangosd`.

## Derived CMake arguments and build targets

Always derived:

- `-DCMAKE_BUILD_TYPE=Release`
- The selection flags above.
- If `bots` is not `off`: `-DMODULE_TORTOISEBOTS=<static|dynamic>`.
- If `extract.enabled` is true: `-DBUILD_EXTRACTORS=ON`.

Default generator on Windows is `Visual Studio 18 2026` with `-A x64` when CMake
reports it available, otherwise `Visual Studio 17 2022` with `-A x64`. Optional
`cmake_generator` / `cmake_arch` config keys override these. The Linux twin defaults to
`Unix Makefiles` unless `cmake_generator` is set.

The build uses `ALL_BUILD` in the selected CMake configuration (Release), or the
explicit core/rows/selected-module targets, and never requires a C++ module target when
the C++ list is empty. The installer passes multiple targets to `cmake --build --target`,
so CMake 3.15 or newer is required. When extraction is enabled the extractor targets are
`MapExtractor`, `VMapExtractor`, `VMapAssembler`, `MoveMapGenerator`. Core outputs on
Windows are `<source>/bin/Release/mangosd.exe`, `<source>/bin/Release/realmd.exe`, and
module DLLs under `<source>/bin/modules/Release/`.

## Config schema

`testlab.config.json` (valid JSON):

```json
{
  "testlab_root": "C:/WOW/testlab",
  "source": { "dir": "C:/WOW/testlab/core", "repo_url": "", "ref": "main" },
  "db_repo": { "dir": "C:/WOW/testlab/db", "repo_url": "", "ref": "main" },
  "client_dir": "C:/path/to/client",
  "data_dir": "C:/WOW/testlab/server/data",
  "build_dir": "C:/WOW/testlab/build",
  "server_dir": "C:/WOW/testlab/server",
  "selection": "rows",
  "bots": "off",
  "bots_dir": "",
  "extract": { "enabled": true, "threads": 14, "flags": "-f 1 -h 1", "extractor_dir": "" },
  "database": {
    "host": "127.0.0.1", "port": 3306, "user": "root", "password": "",
    "prefix": "vmtest", "mysql": "C:/path/to/mysql.exe", "mysqldump": "C:/path/to/mysqldump.exe"
  },
  "backup": { "enabled": true, "dir": "C:/WOW/testlab/backups" },
  "ports": { "world": 8090, "realm": 3724, "soap": 7878 },
  "realm_name": "vmtest",
  "first_account": { "username": "ADMIN", "password": "", "gmlevel": 6 },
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
  `tools/extract_all.ps1`. Verify the database repo has `sql/setup_databases.ps1`.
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
- Rows SQL import is required only for `selection` = `rows` or `both`:
  1. Import `<source>/modules/mod-tortoise-db-scripts/sql/module_tables.sql` into
     `<prefix>`.
  2. Run `python <source>/modules/mod-tortoise-db-scripts/sql/import/apply.py --db
     <prefix> --host ... --port ... --user ... --mysql <mysql>` (no `--password`
     argument; pass the password in the child `TW_DB_PASSWORD` environment).
  3. Require `PACKAGE PASS` and counts 6704 (`conditions`), 99588
     (`generic_scripts`), and 267 (`mcm_condition_map`).
  `mcm` and `cpp` do not import the rows package.

### Runtime DLL rules

`runtime_dll_dir` is a Windows option. If empty, search `<source>/dep/windows/lib/x64_release`,
the MariaDB/MySQL `bin` folder next to `database.mysql`, and `PATH` for both
`libeay32.dll` and `libmySQL.dll`. If either is not found, stop with a clear error naming
both files (CMake does not package them). Both DLLs are copied next to the server
executables. The Linux twin notes that these Windows DLLs are not staged on Linux.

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
   connectivity (`SELECT 1`). Print the selected mode, bots linkage, and derived CMake
   flags. Stop before any write when an input is missing (except deferred runtime DLL
   lookup). `-CheckOnly` performs validation and prints resolved flags without writing.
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
   command-line password (child `MYSQL_PASSWORD`), verify `migrations`, and for
   `rows`/`both` import the rows tables/package and verify `PACKAGE PASS` plus
   6704/99588/267 (password via child `TW_DB_PASSWORD`).
6. **Server layout/templates:** create
   `<server_dir>/{bin,etc,etc/modules,logs,bin/modules}`; copy `mangosd.exe`,
   `realmd.exe`, the rows DLL (`rows`/`both`), selected C++ DLLs, bots DLL when dynamic,
   and the runtime DLLs next to the executables. Copy selected modules'
   `conf/*.conf.dist` to `<server_dir>/etc/modules/<basename>.conf` (the core config
   loader reads `etc/modules/` relative to `mangosd.conf`). Copy
   `<build_dir>/src/mangosd/mangosd.conf.dist` and
   `<source>/src/realmd/realmd.conf.dist.in` to `etc/mangosd.conf` and
   `etc/realmd.conf`, replacing DB connection lines, `DataDir`, `LogsDir`,
   `WorldServerPort`, `BindIP = "0.0.0.0"`, `SkipCinematics = 1`,
   `SOAP.Enabled = 0`, `SOAP.Port`, `RealmServerPort`, and adding
   `VanillaLayoutMaxBuild = 7272` to `realmd.conf`. Keep all other defaults.
   Write `<server_dir>/etc/testlab.resolved.json` with resolved non-secret values.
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
   `<server_dir>/logs/Server.log` and for the world/realm TCP ports to accept. For
   `rows`/`both`, verify `Loaded dynamic module mod-tortoise-db-scripts` and
   `MCM ABI ... api=1.8`. For `bots=dynamic`, verify `Loaded dynamic module
   TortoiseBots`. For `cpp`/`both` with entries in `modules/COMPILES.txt`, verify
   `Loaded dynamic module <module>` for each selected C++ module. Print a PASS/FAIL
   summary (ports, DB names, account username, generated password only if generated)
   and next steps. On failure stop only the processes this installer started and exit
   non-zero.

## Linux twin status

`setup-testlab.sh` implements the same selection contract and config schema in Bash,
reading the JSON config through one `python3` helper. **It is written for parity and has
NOT been run; Windows is the tested path.** It requires `pwsh` for the Windows PowerShell
companion scripts. `tools/extract_all.ps1` is Windows-only, so client extraction on Linux
is NOT RUN/blocked (use `extract.enabled=false` with pre-extracted data). Linux
`Unix Makefiles` build outputs live under `<build_dir>`, not `<source>/bin/Release`. It
must never include secrets in logs and must not run destructive commands outside the
configured paths/prefix.
