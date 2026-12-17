#!/usr/bin/env bash
#
# setup-testlab.sh - Linux twin of Install-Testlab.ps1 for the MCM testlab.
#
# STATUS: first real run PASS on lab-dev (Ubuntu 26.04) 2026-12-16, mcm and rows.
# Windows (Install-Testlab.ps1) remains the primary path. It implements the same selection
# contract and config schema as tools/testlab_pipeline/selection.contract.md:
# the JSON config is read through one embedded python3 helper; all paths come
# from the config or explicit parameters; passwords are never written to logs
# or to testlab.resolved.json; destructive database actions are limited to the
# validated configured prefix and explicit --force-db.
#
# Usage:
#   ./setup-testlab.sh [--config PATH] [--check-only] [--no-extract]
#                      [--no-build] [--no-db] [--no-start] [--force-db]
#
# Linux notes:
#   - pwsh is required on Linux for the companion sql/setup_databases.ps1
#     step. The extractor driver tools/extract_all.ps1 is Windows-only
#     (hardcoded .exe names and cmd.exe mklink /J in its driver); extraction
#     on Linux is NOT RUN / blocked.
#   - Linux build outputs live under <build_dir>, not <source>/bin/Release.
#   - Requires CMake >= 3.15 for multi-target `cmake --build --target`.
#   - Windows runtime DLLs (libeay32.dll, libmySQL.dll) are NOT staged on
#     Linux. The Linux binaries are staged without .exe suffixes.
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

CONFIG_PATH="./testlab.config.json"
CHECK_ONLY=0
NO_EXTRACT=0
NO_BUILD=0
NO_DB=0
NO_START=0
FORCE_DB=0

die() {
    printf 'ERROR: %s\n' "$*" >&2
    exit 1
}

note() {
    printf '%s\n' "$*"
}

ok() {
    printf 'OK: %s\n' "$*"
}

usage() {
    cat <<'USAGE'
Usage: setup-testlab.sh [options]

Linux twin of Install-Testlab.ps1 (first real run PASS on lab-dev 2026-12-16);
Windows is the primary path.

Options:
  --config PATH       Config file (default: ./testlab.config.json)
  --check-only        Validate config/tools/paths, print resolved CMake flags,
                      and do not write files.
  --no-extract        Skip the client data extraction step.
  --no-build          Skip CMake configure/build.
  --no-db             Skip database prep, logon rows, and first account writes.
  --no-start          Do not start realmd/mangosd.
  --force-db          Allow dropping/rebuilding all four target databases when
                      any existing target database is non-empty.
  -h, --help          Show this help.

Windows-style switch names (-CheckOnly, -NoExtract, -NoBuild, -NoDb, -NoStart,
-ForceDb) are also accepted.
USAGE
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --config)
            if [[ $# -lt 2 ]]; then
                die "--config requires a path"
            fi
            CONFIG_PATH="$2"
            shift 2
            ;;
        --config=*)
            CONFIG_PATH="${1#--config=}"
            shift
            ;;
        -CheckOnly|--check-only|-checkonly)
            CHECK_ONLY=1
            shift
            ;;
        -NoExtract|--no-extract|-noextract)
            NO_EXTRACT=1
            shift
            ;;
        -NoBuild|--no-build|-nobuild)
            NO_BUILD=1
            shift
            ;;
        -NoDb|--no-db|-nodb)
            NO_DB=1
            shift
            ;;
        -NoStart|--no-start|-nostart)
            NO_START=1
            shift
            ;;
        -ForceDb|--force-db|-forcedb)
            FORCE_DB=1
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            die "Unknown argument: $1 (use --help)"
            ;;
    esac
done

# --- Config loading (one embedded python3 helper) ------------------------------

load_config() {
    local cfg_path="$1"
    local out
    if ! out="$("$PYTHON_BIN" - "$cfg_path" <<'PYCFG'
import json
import os
import shlex
import sys

path = sys.argv[1]
try:
    with open(path, "r", encoding="utf-8-sig") as fh:
        cfg = json.load(fh)
except Exception as exc:
    sys.stderr.write("ERROR: cannot read config %s: %s\n" % (path, exc))
    sys.exit(1)
if not isinstance(cfg, dict):
    sys.stderr.write("ERROR: config root must be a JSON object\n")
    sys.exit(1)


def obj(name):
    val = cfg.get(name)
    if val is None:
        return {}
    if not isinstance(val, dict):
        sys.stderr.write("ERROR: config.%s must be an object\n" % name)
        sys.exit(1)
    return val


def text(d, key, default=""):
    val = d.get(key, default)
    if val is None:
        return default
    if isinstance(val, str):
        return val
    return str(val)


def boolean(d, key, default=False):
    val = d.get(key, default)
    if val is None:
        return bool(default)
    if isinstance(val, bool):
        return val
    if isinstance(val, str):
        low = val.strip().lower()
        if low in ("true", "1", "yes", "on"):
            return True
        if low in ("false", "0", "no", "off", ""):
            return False
        sys.stderr.write("ERROR: config.%s must be a boolean\n" % key)
        sys.exit(1)
    if isinstance(val, (int, float)):
        return bool(val)
    sys.stderr.write("ERROR: config.%s must be a boolean\n" % key)
    sys.exit(1)


def integer(d, key, default):
    val = d.get(key, default)
    if val is None or val == "":
        return default
    if isinstance(val, bool):
        sys.stderr.write("ERROR: config.%s must be an integer\n" % key)
        sys.exit(1)
    try:
        return int(val)
    except Exception:
        sys.stderr.write("ERROR: config.%s must be an integer\n" % key)
        sys.exit(1)


config_abs = os.path.abspath(path)
config_dir = os.path.dirname(config_abs)
root_raw = text(cfg, "testlab_root", "")
if root_raw.strip() == "":
    root = config_dir
else:
    root = root_raw
    if not os.path.isabs(root):
        root = os.path.join(config_dir, root)
    root = os.path.abspath(root)


def resolve(p):
    p = (p or "").strip()
    if p == "":
        return ""
    p = os.path.expanduser(p)
    if not os.path.isabs(p):
        p = os.path.join(root, p)
    return os.path.abspath(p)


source = obj("source")
db_repo = obj("db_repo")
extract = obj("extract")
database = obj("database")
backup = obj("backup")
ports = obj("ports")
first_account = obj("first_account")

source_url = text(source, "repo_url", "")
source_dir_raw = text(source, "dir", "")
if source_dir_raw.strip() == "" and source_url.strip() != "":
    source_dir_raw = "core"
source_dir = resolve(source_dir_raw)
source_ref = text(source, "ref", "main").strip() or "main"

db_url = text(db_repo, "repo_url", "")
db_dir_raw = text(db_repo, "dir", "")
if db_dir_raw.strip() == "" and db_url.strip() != "":
    db_dir_raw = "db"
db_dir = resolve(db_dir_raw)
db_ref = text(db_repo, "ref", "main").strip() or "main"

client_dir = resolve(text(cfg, "client_dir", ""))
data_dir = resolve(text(cfg, "data_dir", ""))
build_dir = resolve(text(cfg, "build_dir", ""))
server_dir = resolve(text(cfg, "server_dir", ""))
backup_dir = resolve(text(backup, "dir", ""))
extractor_dir = resolve(text(extract, "extractor_dir", ""))
bots_dir = resolve(text(cfg, "bots_dir", ""))
runtime_dll_dir = resolve(text(cfg, "runtime_dll_dir", ""))

mysql_raw = text(database, "mysql", "")
mysqldump_raw = text(database, "mysqldump", "")
mysql = resolve(mysql_raw) if mysql_raw.strip() else ""
mysqldump = resolve(mysqldump_raw) if mysqldump_raw.strip() else ""

if "username" in first_account and first_account.get("username") is not None:
    acct_user = text(first_account, "username", "")
else:
    acct_user = "ADMIN"
acct_pass = text(first_account, "password", "")
acct_gmlevel = integer(first_account, "gmlevel", 0)

selection = text(cfg, "selection", "").strip()
# Installer v2 keys (docs/INSTALLER-V2.md) are implemented only by Install-Testlab.ps1. That includes the
# pipeline route's source step (database.world.pipeline.source_dump / tortoise_sql_dir: import the db repo's
# dumps/tw_world_src dump, or run its tools/db/build_repo_world.py); a Linux port would call the same db tools
# through dbtool_shim.py. Not written or run on Linux yet.
v2_keys = []
if not selection:
    v2_keys.append("selection omitted (v2 default 'all')")
elif selection == "all":
    v2_keys.append("selection all")
if isinstance(cfg.get("modules"), dict) and cfg["modules"].get("off"):
    v2_keys.append("modules.off")
if isinstance(database, dict) and isinstance(database.get("world"), dict):
    world_source = str(database["world"].get("source", "pipeline")).strip()
    if world_source != "stock":
        v2_keys.append("database.world.source=" + world_source)
if isinstance(cfg.get("gates"), dict) and cfg["gates"].get("enabled", True):
    v2_keys.append("gates")
bots = text(cfg, "bots", "off").strip() or "off"
extract_enabled = boolean(extract, "enabled", True)
backup_enabled = boolean(backup, "enabled", True)
start_cfg = boolean(cfg, "start", True)

values = {
    "CFG_CONFIG_ABS": config_abs,
    "CFG_TESTLAB_ROOT": root,
    "CFG_SOURCE_DIR": source_dir,
    "CFG_SOURCE_URL": source_url.strip(),
    "CFG_SOURCE_REF": source_ref,
    "CFG_DB_DIR": db_dir,
    "CFG_DB_URL": db_url.strip(),
    "CFG_DB_REF": db_ref,
    "CFG_CLIENT_DIR": client_dir,
    "CFG_DATA_DIR": data_dir,
    "CFG_BUILD_DIR": build_dir,
    "CFG_SERVER_DIR": server_dir,
    "CFG_SELECTION": selection,
    "CFG_V2_KEYS": ", ".join(v2_keys),
    "CFG_BOTS": bots,
    "CFG_BOTS_DIR": bots_dir,
    "CFG_EXTRACT_ENABLED": 1 if extract_enabled else 0,
    "CFG_EXTRACT_THREADS": integer(extract, "threads", 4),
    "CFG_EXTRACT_FLAGS": text(extract, "flags", "-f 1 -h 1"),
    "CFG_EXTRACT_EXTRACTOR_DIR": extractor_dir,
    "CFG_DB_HOST": text(database, "host", "127.0.0.1").strip() or "127.0.0.1",
    "CFG_DB_PORT": integer(database, "port", 3306),
    "CFG_DB_USER": text(database, "user", ""),
    "CFG_DB_PASSWORD": text(database, "password", ""),
    "CFG_DB_PREFIX": text(database, "prefix", "").strip(),
    "CFG_MYSQL": mysql,
    "CFG_MYSQLDUMP": mysqldump,
    "CFG_BACKUP_ENABLED": 1 if backup_enabled else 0,
    "CFG_BACKUP_DIR": backup_dir,
    "CFG_PORT_WORLD": integer(ports, "world", 8085),
    "CFG_PORT_REALM": integer(ports, "realm", 3724),
    "CFG_PORT_SOAP": integer(ports, "soap", 7878),
    "CFG_REALM_NAME": text(cfg, "realm_name", ""),
    "CFG_FIRST_ACCOUNT_USERNAME": acct_user,
    "CFG_FIRST_ACCOUNT_PASSWORD": acct_pass,
    "CFG_FIRST_ACCOUNT_GMLEVEL": acct_gmlevel,
    "CFG_RUNTIME_DLL_DIR": runtime_dll_dir,
    "CFG_START": 1 if start_cfg else 0,
    "CFG_CMAKE_GENERATOR": text(cfg, "cmake_generator", ""),
    "CFG_CMAKE_ARCH": text(cfg, "cmake_arch", ""),
}

for key, value in values.items():
    sys.stdout.write("%s=%s\n" % (key, shlex.quote(str(value))))
PYCFG
)"; then
        die "Failed to load config: $cfg_path"
    fi
    eval "$out"
}

# --- Small helpers --------------------------------------------------------------

require_cmd() {
    local cmd="$1"
    local why="$2"
    if ! command -v "$cmd" >/dev/null 2>&1; then
        die "Required tool '$cmd' not found ($why)"
    fi
}

validate_port() {
    local label="$1"
    local val="$2"
    if [[ ! "$val" =~ ^[0-9]+$ ]]; then
        die "$label must be an integer between 1 and 65535 (got '$val')"
    fi
    if (( 10#$val < 1 || 10#$val > 65535 )); then
        die "$label must be between 1 and 65535 (got '$val')"
    fi
}

trim() {
    local value="$1"
    value="${value%$'\r'}"
    value="$(printf '%s' "$value" | sed -e 's/^[[:space:]]*//' -e 's/[[:space:]]*$//')"
    printf '%s' "$value"
}

count_files() {
    local dir="$1"
    if [[ ! -d "$dir" ]]; then
        printf '0'
        return 0
    fi
    find "$dir" -type f 2>/dev/null | wc -l | tr -d '[:space:]'
}

redact_stream() {
    TESTLAB_REDACT_DB="${CFG_DB_PASSWORD:-}" \
    TESTLAB_REDACT_ACCT="${CFG_FIRST_ACCOUNT_PASSWORD:-}" \
    "$PYTHON_BIN" -c '
import os
import re
import sys
text = sys.stdin.read()
for key in ("TESTLAB_REDACT_DB", "TESTLAB_REDACT_ACCT"):
    secret = os.environ.get(key, "")
    if secret:
        # whole occurrences only: a password such as "mangos" must not turn "mangosd" into "***d"
        text = re.sub(r"(?<![A-Za-z0-9_])" + re.escape(secret) + r"(?![A-Za-z0-9_])", "***", text)
sys.stdout.write(text)
'
}

sql_escape() {
    local value="$1"
    TESTLAB_SQL_TEXT="$value" "$PYTHON_BIN" - <<'PYSQL'
import os
import sys
text = os.environ.get("TESTLAB_SQL_TEXT", "")
sys.stdout.write(text.replace("\\", "\\\\").replace("'", "''"))
PYSQL
}

normalize_ascii_username() {
    local value="$1"
    TESTLAB_U="$value" "$PYTHON_BIN" - <<'PYNORM'
import os
import sys
u = os.environ.get("TESTLAB_U", "")
sys.stdout.write("".join(chr(ord(c) - 32) if "a" <= c <= "z" else c for c in u))
PYNORM
}

mysql_run() {
    local db="$1"
    shift
    if [[ -n "$db" ]]; then
        MYSQL_PWD="$CFG_DB_PASSWORD" "$MYSQL_BIN" --protocol=TCP --skip-ssl-verify-server-cert \
            --host="$CFG_DB_HOST" --port="$CFG_DB_PORT" --user="$CFG_DB_USER" \
            "$db" "$@"
    else
        MYSQL_PWD="$CFG_DB_PASSWORD" "$MYSQL_BIN" --protocol=TCP --skip-ssl-verify-server-cert \
            --host="$CFG_DB_HOST" --port="$CFG_DB_PORT" --user="$CFG_DB_USER" \
            "$@"
    fi
}

db_exists() {
    local db="$1"
    local out
    if ! out="$(mysql_run "" -N -B -e "SELECT COUNT(*) FROM information_schema.SCHEMATA WHERE SCHEMA_NAME='$db'" 2>/dev/null)"; then
        die "Failed querying existence of database $db"
    fi
    out="$(printf '%s' "$out" | tr -d '[:space:]')"
    if [[ -n "$out" && "$out" != "0" ]]; then
        return 0
    fi
    return 1
}

table_count() {
    local db="$1"
    local out
    if ! out="$(mysql_run "" -N -B -e "SELECT COUNT(*) FROM information_schema.TABLES WHERE TABLE_SCHEMA='$db'" 2>/dev/null)"; then
        die "Failed counting tables in database $db"
    fi
    out="$(printf '%s' "$out" | tr -d '[:space:]')"
    printf '%s' "${out:-0}"
}

table_exists() {
    local db="$1"
    local table="$2"
    local out
    if ! out="$(mysql_run "" -N -B -e "SELECT COUNT(*) FROM information_schema.TABLES WHERE TABLE_SCHEMA='$db' AND TABLE_NAME='$table'" 2>/dev/null)"; then
        die "Failed querying table $table in database $db"
    fi
    out="$(printf '%s' "$out" | tr -d '[:space:]')"
    if [[ -n "$out" && "$out" != "0" ]]; then
        return 0
    fi
    return 1
}

resolve_tool_path() {
    local configured="$1"
    local name="$2"
    local label="$3"
    if [[ -n "$configured" ]]; then
        if [[ ! -f "$configured" || ! -x "$configured" ]]; then
            die "$label configured path not found or not executable: $configured"
        fi
        printf '%s' "$configured"
        return 0
    fi
    local found
    found="$(command -v "$name" 2>/dev/null || true)"
    if [[ -z "$found" ]]; then
        die "$name not found on PATH and $label is not configured"
    fi
    printf '%s' "$found"
}

# --- Validation and derived plan ------------------------------------------------

CMAKE_FLAGS=()
BUILD_TARGETS=()
CPP_MODULES=()
ROWS_SELECTED=0
NORMALIZED_USERNAME=""
MYSQL_BIN=""
MYSQLDUMP_BIN=""
GENERATED_PASSWORD=""
ACCOUNT_STATUS="not processed"
START_STATUS="skipped"
START_ERROR=""
STARTED_PIDS=()
REALMD_PID=""
MANGOSD_PID=""
DB_WORLD=""
DB_CHARACTERS=""
DB_LOGON=""
DB_LOGS=""

validate_config() {
    if [[ -n "$CFG_V2_KEYS" ]]; then
        die "Installer v2 config not supported by the Linux twin yet ($CFG_V2_KEYS). Use Install-Testlab.ps1, or set selection to mcm|rows|cpp|both, database.world.source to stock, gates.enabled to false and empty modules.off."
    fi
    case "$CFG_SELECTION" in
        mcm|rows|cpp|both)
            ;;
        *)
            die "Invalid selection '$CFG_SELECTION' (expected one of: mcm, rows, cpp, both)"
            ;;
    esac
    if [[ "$CFG_SELECTION" == "rows" || "$CFG_SELECTION" == "both" ]]; then
        ROWS_SELECTED=1
    fi

    case "$CFG_BOTS" in
        off|static|dynamic)
            ;;
        *)
            die "Invalid bots value '$CFG_BOTS' (expected off, static, or dynamic)"
            ;;
    esac

    validate_port "ports.world" "$CFG_PORT_WORLD"
    validate_port "ports.realm" "$CFG_PORT_REALM"
    validate_port "ports.soap" "$CFG_PORT_SOAP"
    validate_port "database.port" "$CFG_DB_PORT"

    if [[ ! "$CFG_DB_PREFIX" =~ ^[A-Za-z0-9_]+$ ]]; then
        die "database.prefix must match ^[A-Za-z0-9_]+$ (got '$CFG_DB_PREFIX')"
    fi
    if [[ -z "$CFG_DB_HOST" ]]; then
        die "database.host must not be empty"
    fi
    if [[ -z "$CFG_DB_USER" ]]; then
        die "database.user must not be empty"
    fi
    # written into the "host;port;user;password;db" value of the server confs, which has no escaping
    if [[ "$CFG_DB_PASSWORD" == *";"* || "$CFG_DB_PASSWORD" == *'"'* ]]; then
        die "database.password must not contain ; or a double quote (the server conf cannot hold them)"
    fi

    if [[ ! "$CFG_EXTRACT_THREADS" =~ ^[0-9]+$ ]]; then
        die "extract.threads must be an integer >= 1 (got '$CFG_EXTRACT_THREADS')"
    fi
    if (( 10#$CFG_EXTRACT_THREADS < 1 )); then
        die "extract.threads must be >= 1 (got '$CFG_EXTRACT_THREADS')"
    fi

    if [[ ! "$CFG_FIRST_ACCOUNT_GMLEVEL" =~ ^[0-9]+$ ]]; then
        die "first_account.gmlevel must be a non-negative integer (got '$CFG_FIRST_ACCOUNT_GMLEVEL')"
    fi
    if (( 10#$CFG_FIRST_ACCOUNT_GMLEVEL > 255 )); then
        die "first_account.gmlevel must be <= 255 (got '$CFG_FIRST_ACCOUNT_GMLEVEL')"
    fi

    if [[ -z "$CFG_SOURCE_DIR" ]]; then
        die "source.dir is required (or set source.repo_url to clone into <testlab_root>/core)"
    fi
    if [[ -z "$CFG_DB_DIR" ]]; then
        die "db_repo.dir is required (or set db_repo.repo_url to clone into <testlab_root>/db)"
    fi
    if [[ -z "$CFG_BUILD_DIR" ]]; then
        die "build_dir must not be empty"
    fi
    if [[ -z "$CFG_SERVER_DIR" ]]; then
        die "server_dir must not be empty"
    fi
    if [[ -z "$CFG_DATA_DIR" ]]; then
        die "data_dir must not be empty"
    fi
    if [[ -z "$CFG_REALM_NAME" ]]; then
        die "realm_name must not be empty"
    fi

    if [[ "$CFG_BOTS" != "off" ]]; then
        if [[ -z "$CFG_BOTS_DIR" ]]; then
            die "bots=$CFG_BOTS requires a non-empty bots_dir"
        fi
        if [[ ! -d "$CFG_BOTS_DIR" ]]; then
            die "bots_dir not found: $CFG_BOTS_DIR"
        fi
        if [[ ! -d "$CFG_BOTS_DIR/src" ]]; then
            die "bots_dir does not contain src/: $CFG_BOTS_DIR"
        fi
    fi

    if [[ "$CFG_BACKUP_ENABLED" == "1" && -z "$CFG_BACKUP_DIR" ]]; then
        die "backup.enabled is true but backup.dir is empty"
    fi

    if [[ -n "$CFG_FIRST_ACCOUNT_USERNAME" ]]; then
        if ! NORMALIZED_USERNAME="$(normalize_ascii_username "$CFG_FIRST_ACCOUNT_USERNAME")"; then
            die "Failed to normalize first_account.username"
        fi
    else
        NORMALIZED_USERNAME=""
    fi

    DB_WORLD="$CFG_DB_PREFIX"
    DB_CHARACTERS="${CFG_DB_PREFIX}_characters"
    DB_LOGON="${CFG_DB_PREFIX}_logon"
    DB_LOGS="${CFG_DB_PREFIX}_logs"
}

derive_cmake_flags() {
    CMAKE_FLAGS=("-DCMAKE_BUILD_TYPE=Release")
    case "$CFG_SELECTION" in
        mcm)
            CMAKE_FLAGS+=("-DMODULES=disabled")
            ;;
        rows)
            CMAKE_FLAGS+=("-DMODULES=disabled" "-DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic")
            ;;
        cpp)
            CMAKE_FLAGS+=("-DMODULES=disabled" "-DMCM_CPP_COMPILES=ON")
            ;;
        both)
            CMAKE_FLAGS+=("-DMODULES=disabled" "-DMCM_CPP_COMPILES=ON" "-DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic")
            ;;
    esac
    if [[ "$CFG_BOTS" != "off" ]]; then
        CMAKE_FLAGS+=("-DMODULE_TORTOISEBOTS=$CFG_BOTS")
    fi
    if [[ "$CFG_EXTRACT_ENABLED" == "1" ]]; then
        CMAKE_FLAGS+=("-DBUILD_EXTRACTORS=ON")
    fi
}

print_plan() {
    printf 'Testlab plan:\n'
    printf '  config: %s\n' "$CFG_CONFIG_ABS"
    printf '  selection: %s\n' "$CFG_SELECTION"
    if [[ "$CFG_BOTS" == "off" ]]; then
        printf '  bots: off (no link)\n'
    else
        printf '  bots: %s (link %s/modules/TortoiseBots -> %s)\n' \
            "$CFG_BOTS" "$CFG_SOURCE_DIR" "$CFG_BOTS_DIR"
    fi
    if [[ "$ROWS_SELECTED" == "1" ]]; then
        printf '  rows SQL import: required\n'
    else
        printf '  rows SQL import: not required\n'
    fi
    printf '  CMake flags: %s\n' "${CMAKE_FLAGS[*]}"
}

verify_core_tree() {
    if [[ ! -f "$CFG_SOURCE_DIR/CMakeLists.txt" ]]; then
        die "Core source is missing CMakeLists.txt: $CFG_SOURCE_DIR"
    fi
    if [[ ! -d "$CFG_SOURCE_DIR/modules/mod-tortoise-db-scripts" ]]; then
        die "Core source is missing modules/mod-tortoise-db-scripts: $CFG_SOURCE_DIR"
    fi
    if [[ ! -f "$CFG_SOURCE_DIR/tools/extract_all.ps1" ]]; then
        die "Core source is missing tools/extract_all.ps1: $CFG_SOURCE_DIR"
    fi
}

verify_db_tree() {
    if [[ ! -f "$CFG_DB_DIR/sql/setup_databases.ps1" ]]; then
        die "Database repo is missing sql/setup_databases.ps1: $CFG_DB_DIR"
    fi
}

preflight() {
    if [[ -n "$CFG_SOURCE_URL" || -n "$CFG_DB_URL" ]]; then
        require_cmd git "repository operations are configured"
    fi

    if [[ "$NO_BUILD" == "0" ]]; then
        require_cmd cmake "CMake configure/build is enabled"
    fi

    if [[ "$NO_DB" == "0" ]]; then
        require_cmd pwsh "pwsh is needed to run the companion setup_databases.ps1 on Linux"
        MYSQL_BIN="$(resolve_tool_path "$CFG_MYSQL" mysql "database.mysql")"
        MYSQLDUMP_BIN="$(resolve_tool_path "$CFG_MYSQLDUMP" mysqldump "database.mysqldump")"
    fi

    # Source repository path/inputs
    if [[ -e "$CFG_SOURCE_DIR" && ! -d "$CFG_SOURCE_DIR" ]]; then
        die "source.dir exists but is not a directory: $CFG_SOURCE_DIR"
    fi
    if [[ ! -d "$CFG_SOURCE_DIR" ]]; then
        if [[ -z "$CFG_SOURCE_URL" ]]; then
            die "source.dir not found and source.repo_url is empty: $CFG_SOURCE_DIR"
        fi
        note "Source repository will be cloned into $CFG_SOURCE_DIR"
    elif [[ -z "$CFG_SOURCE_URL" || "$CHECK_ONLY" == "1" ]]; then
        verify_core_tree
    fi

    # Database repo path/inputs
    if [[ -e "$CFG_DB_DIR" && ! -d "$CFG_DB_DIR" ]]; then
        die "db_repo.dir exists but is not a directory: $CFG_DB_DIR"
    fi
    if [[ ! -d "$CFG_DB_DIR" ]]; then
        if [[ -z "$CFG_DB_URL" ]]; then
            die "db_repo.dir not found and db_repo.repo_url is empty: $CFG_DB_DIR"
        fi
        note "Database repository will be cloned into $CFG_DB_DIR"
    elif [[ -z "$CFG_DB_URL" || "$CHECK_ONLY" == "1" ]]; then
        verify_db_tree
    fi

    # Extraction/client data checks
    if [[ "$CFG_EXTRACT_ENABLED" == "1" ]]; then
        if [[ "$NO_EXTRACT" == "1" ]]; then
            note "Extraction skipped by --no-extract; client Data/ check skipped."
        else
            if [[ -z "$CFG_CLIENT_DIR" ]]; then
                die "client_dir must not be empty when extract.enabled is true"
            fi
            if [[ ! -d "$CFG_CLIENT_DIR/Data" ]]; then
                die "Client Data directory not found: $CFG_CLIENT_DIR/Data"
            fi
            require_cmd pwsh "pwsh is needed to run tools/extract_all.ps1 on Linux"
        fi
    else
        local sub subdir cnt
        for sub in dbc maps vmaps mmaps; do
            subdir="$CFG_DATA_DIR/$sub"
            if [[ ! -d "$subdir" ]]; then
                die "Expected data directory missing (extract.enabled is false): $subdir"
            fi
            cnt="$(count_files "$subdir")"
            if [[ "$cnt" == "0" ]]; then
                die "Expected data directory is empty (extract.enabled is false): $subdir"
            fi
            if [[ ! -d "$CFG_DATA_DIR/5875/$sub" ]]; then
                die "Expected 5875 layout directory missing (extract.enabled is false): $CFG_DATA_DIR/5875/$sub"
            fi
        done
    fi

    # Windows-only runtime DLLs are intentionally not staged on Linux.
    if [[ -n "$CFG_RUNTIME_DLL_DIR" ]]; then
        note "Note: runtime_dll_dir is a Windows option; Windows runtime DLLs are not staged on Linux."
    else
        note "Note: libeay32.dll and libmySQL.dll are Windows runtime DLLs and are not staged on Linux."
    fi

    if [[ "$NO_DB" == "0" ]]; then
        local conn_out conn_clean
        if ! conn_out="$(mysql_run "" -N -B -e "SELECT 1" 2>&1)"; then
            printf '%s\n' "$conn_out" | redact_stream >&2
            die "Database connectivity check failed (SELECT 1) for $CFG_DB_HOST:$CFG_DB_PORT"
        fi
        conn_clean="$(printf '%s' "$conn_out" | tr -d '[:space:]')"
        if [[ "$conn_clean" != "1" ]]; then
            printf '%s\n' "$conn_out" | redact_stream >&2
            die "Database connectivity check did not return 1"
        fi
    fi

    if [[ "$NO_START" == "0" && "$CFG_START" == "1" ]]; then
        require_cmd timeout "server port readiness wait uses timeout"
    fi
}

# --- Repository handling (clone/fetch, fast-forward only, no force/reset) --------

ensure_repo() {
    local dir="$1"
    local url="$2"
    local ref="$3"
    local label="$4"

    if [[ ! -e "$dir" ]]; then
        if [[ -z "$url" ]]; then
            die "$label directory not found ($dir) and repo_url is empty"
        fi
        note "Cloning $label into $dir"
        if ! git clone "$url" "$dir"; then
            die "git clone failed for $label"
        fi
        if [[ -n "$ref" ]]; then
            if ! git -C "$dir" checkout "$ref"; then
                if ! git -C "$dir" checkout -b "$ref" --track "origin/$ref"; then
                    die "git checkout '$ref' failed for $label"
                fi
            fi
        fi
        return 0
    fi

    if [[ ! -d "$dir" ]]; then
        die "$label path exists but is not a directory: $dir"
    fi

    if [[ -z "$url" ]]; then
        return 0
    fi
    if [[ ! -e "$dir/.git" ]]; then
        die "$label directory exists but is not a git repository: $dir"
    fi

    note "Fetching $label updates in $dir"
    local used_origin=0
    if git -C "$dir" remote get-url origin >/dev/null 2>&1; then
        if ! git -C "$dir" fetch origin; then
            die "git fetch failed for $label"
        fi
        used_origin=1
    else
        if ! git -C "$dir" fetch "$url"; then
            die "git fetch failed for $label"
        fi
    fi
    if [[ -n "$ref" ]]; then
        if ! git -C "$dir" checkout "$ref"; then
            if ! git -C "$dir" checkout -b "$ref" --track "origin/$ref"; then
                if ! git -C "$dir" checkout -b "$ref" FETCH_HEAD; then
                    die "git checkout '$ref' failed for $label"
                fi
            fi
        fi
        if git -C "$dir" rev-parse --verify --quiet "refs/remotes/origin/$ref" >/dev/null 2>&1; then
            if ! git -C "$dir" merge --ff-only "origin/$ref"; then
                die "Refusing non-fast-forward update for $label; checkout '$ref' was left untouched"
            fi
        elif [[ "$used_origin" == "0" ]]; then
            local head_sha fetch_sha
            head_sha="$(git -C "$dir" rev-parse HEAD 2>/dev/null || true)"
            fetch_sha="$(git -C "$dir" rev-parse FETCH_HEAD 2>/dev/null || true)"
            if [[ -n "$fetch_sha" && "$head_sha" != "$fetch_sha" ]]; then
                if ! git -C "$dir" merge --ff-only FETCH_HEAD; then
                    die "Refusing non-fast-forward update for $label; checkout '$ref' was left untouched"
                fi
            fi
        fi
    fi
}

ensure_repos() {
    ensure_repo "$CFG_SOURCE_DIR" "$CFG_SOURCE_URL" "$CFG_SOURCE_REF" "source"
    ensure_repo "$CFG_DB_DIR" "$CFG_DB_URL" "$CFG_DB_REF" "db_repo"
    verify_core_tree
    verify_db_tree
}

# --- Build ----------------------------------------------------------------------

load_cpp_modules() {
    CPP_MODULES=()
    if [[ "$CFG_SELECTION" != "cpp" && "$CFG_SELECTION" != "both" ]]; then
        return 0
    fi
    local compiles="$CFG_SOURCE_DIR/modules/COMPILES.txt"
    if [[ ! -f "$compiles" ]]; then
        note "modules/COMPILES.txt not found; treating C++ module list as empty."
        return 0
    fi
    local raw line
    while IFS= read -r raw || [[ -n "$raw" ]]; do
        line="$(trim "$raw")"
        if [[ -z "$line" ]]; then
            continue
        fi
        if [[ "$line" == \#* ]]; then
            continue
        fi
        CPP_MODULES+=("$line")
    done < "$compiles"
}

module_target_for() {
    local name="$1"
    printf 'mod_%s' "$name" | tr '[:upper:]' '[:lower:]' | sed 's/[^a-z0-9_]/_/g'
}

compute_build_targets() {
    BUILD_TARGETS=(mangosd realmd)
    if [[ "$ROWS_SELECTED" == "1" ]]; then
        BUILD_TARGETS+=(mod_mod_tortoise_db_scripts)
    fi
    if [[ ${#CPP_MODULES[@]} -gt 0 ]]; then
        local entry
        for entry in "${CPP_MODULES[@]}"; do
            BUILD_TARGETS+=("$(module_target_for "$entry")")
        done
    fi
    if [[ "$CFG_BOTS" == "dynamic" ]]; then
        BUILD_TARGETS+=(mod_tortoisebots)
    fi
    if [[ "$CFG_EXTRACT_ENABLED" == "1" ]]; then
        BUILD_TARGETS+=(MapExtractor VMapExtractor VMapAssembler MoveMapGenerator)
    fi
}

stage_bots_link() {
    local link="$CFG_SOURCE_DIR/modules/TortoiseBots"
    if [[ "$CFG_BOTS" == "off" ]]; then
        if [[ -L "$link" ]]; then
            if ! rm -f "$link"; then
                die "Failed to remove stale bots symlink: $link"
            fi
            note "Removed stale bots symlink (bots=off): $link"
        fi
        return 0
    fi
    local target="$CFG_BOTS_DIR"
    if [[ -L "$link" ]]; then
        local existing wanted
        existing="$(readlink -f "$link" 2>/dev/null || true)"
        wanted="$(readlink -f "$target" 2>/dev/null || true)"
        if [[ -n "$existing" && "$existing" == "$wanted" ]]; then
            note "Bots checkout already linked: $link -> $target"
            return 0
        fi
        die "Bots path exists as a symlink to a different location: $link (expected $target)"
    fi
    if [[ -e "$link" ]]; then
        die "Bots path already exists and is not a symlink: $link; refusing to replace it"
    fi
    if ! mkdir -p "$CFG_SOURCE_DIR/modules"; then
        die "Failed to create modules directory: $CFG_SOURCE_DIR/modules"
    fi
    if ! ln -s "$target" "$link"; then
        die "Failed to create bots symlink: $link -> $target"
    fi
    note "Staged bots checkout by symlink: $link -> $target"
}

find_binary() {
    local name="$1"
    local candidate
    for candidate in \
        "$CFG_SOURCE_DIR/bin/Release/$name" \
        "$CFG_SOURCE_DIR/bin/$name" \
        "$CFG_BUILD_DIR/bin/Release/$name" \
        "$CFG_BUILD_DIR/src/$name/Release/$name" \
        "$CFG_BUILD_DIR/src/$name/$name" \
        "$CFG_BUILD_DIR/$name"; do
        if [[ -f "$candidate" && -x "$candidate" ]]; then
            printf '%s' "$candidate"
            return 0
        fi
    done
    return 1
}

run_build() {
    if [[ "$NO_BUILD" == "1" ]]; then
        if [[ "$CFG_BOTS" == "off" ]]; then
            stage_bots_link
        fi
        note "Build skipped (--no-build)."
        return 0
    fi
    stage_bots_link
    local generator="$CFG_CMAKE_GENERATOR"
    if [[ -z "$generator" ]]; then
        generator="Unix Makefiles"
    fi
    if [[ -n "$CFG_CMAKE_ARCH" ]]; then
        note "Note: cmake_arch is ignored on Linux (Windows generator option)."
    fi
    if ! mkdir -p "$CFG_BUILD_DIR"; then
        die "Failed to create build directory: $CFG_BUILD_DIR"
    fi
    note "Configuring CMake in $CFG_BUILD_DIR..."
    if ! cmake -S "$CFG_SOURCE_DIR" -B "$CFG_BUILD_DIR" -G "$generator" "${CMAKE_FLAGS[@]}"; then
        die "CMake configure failed"
    fi
    compute_build_targets
    note "Building targets: ${BUILD_TARGETS[*]}"
    if ! cmake --build "$CFG_BUILD_DIR" --config Release --parallel --target "${BUILD_TARGETS[@]}"; then
        die "CMake build failed"
    fi
    local path
    if ! path="$(find_binary mangosd)"; then
        die "Build completed but mangosd binary was not found under $CFG_SOURCE_DIR/bin or $CFG_BUILD_DIR"
    fi
    if ! path="$(find_binary realmd)"; then
        die "Build completed but realmd binary was not found under $CFG_SOURCE_DIR/bin or $CFG_BUILD_DIR"
    fi
    ok "Build outputs verified: mangosd and realmd"
}

# --- Extraction -----------------------------------------------------------------

data_counts_exact() {
    local dbc maps vmaps mmaps
    dbc="$(count_files "$CFG_DATA_DIR/dbc")"
    maps="$(count_files "$CFG_DATA_DIR/maps")"
    vmaps="$(count_files "$CFG_DATA_DIR/vmaps")"
    mmaps="$(count_files "$CFG_DATA_DIR/mmaps")"
    if [[ "$dbc" == "158" && "$maps" == "2805" && "$vmaps" == "6940" && "$mmaps" == "2029" ]]; then
        return 0
    fi
    return 1
}

ensure_data_link() {
    local target="$1"
    local link="$2"
    local label="$3"
    if [[ ! -d "$target" ]]; then
        die "Data directory missing while creating 5875 layout: $target"
    fi
    if [[ -L "$link" ]]; then
        local existing wanted
        existing="$(readlink -f "$link" 2>/dev/null || true)"
        wanted="$(readlink -f "$target" 2>/dev/null || true)"
        if [[ -n "$existing" && "$existing" == "$wanted" ]]; then
            return 0
        fi
        die "5875 layout link points elsewhere: $link (expected $target)"
    fi
    if [[ -e "$link" ]]; then
        die "5875 layout path exists and is not a symlink ($label): $link; refusing to replace it"
    fi
    if ! ln -s "$target" "$link"; then
        die "Failed to create 5875 layout symlink: $link -> $target"
    fi
}

ensure_data_layout() {
    if ! mkdir -p "$CFG_DATA_DIR/5875"; then
        die "Failed to create 5875 data directory: $CFG_DATA_DIR/5875"
    fi
    local sub
    for sub in dbc maps vmaps mmaps; do
        ensure_data_link "$CFG_DATA_DIR/$sub" "$CFG_DATA_DIR/5875/$sub" "$sub"
    done
}

run_extraction() {
    if [[ "$CFG_EXTRACT_ENABLED" != "1" ]]; then
        note "Extraction disabled in config (extract.enabled=false); using existing data layout."
        return 0
    fi
    if [[ "$NO_EXTRACT" == "1" ]]; then
        note "Extraction skipped (--no-extract)."
        if [[ -d "$CFG_DATA_DIR" ]]; then
            ensure_data_layout
            note "Verified 5875 data layout under $CFG_DATA_DIR."
        fi
        return 0
    fi
    if data_counts_exact; then
        note "Extraction already complete (dbc 158, maps 2805, vmaps 6940, mmaps 2029); skipping."
    else
        local extractor_dir="$CFG_EXTRACT_EXTRACTOR_DIR"
        if [[ -z "$extractor_dir" ]]; then
            extractor_dir="$CFG_SOURCE_DIR/bin/Release"
        fi
        if [[ ! -d "$extractor_dir" ]]; then
            die "Extractor directory not found: $extractor_dir"
        fi
        note "Running extraction via tools/extract_all.ps1..."
        if ! pwsh -NoLogo -NoProfile -NonInteractive \
            -File "$CFG_SOURCE_DIR/tools/extract_all.ps1" \
            -ClientDir "$CFG_CLIENT_DIR" \
            -OutputDir "$CFG_DATA_DIR" \
            -Flags "$CFG_EXTRACT_FLAGS" \
            -Threads "$CFG_EXTRACT_THREADS" \
            -ExtractorDir "$extractor_dir"; then
            die "Extraction failed"
        fi
    fi
    ensure_data_layout
    local dbc maps vmaps mmaps
    dbc="$(count_files "$CFG_DATA_DIR/dbc")"
    maps="$(count_files "$CFG_DATA_DIR/maps")"
    vmaps="$(count_files "$CFG_DATA_DIR/vmaps")"
    mmaps="$(count_files "$CFG_DATA_DIR/mmaps")"
    note "Extraction counts: dbc=$dbc maps=$maps vmaps=$vmaps mmaps=$mmaps"
}

# --- Database prep --------------------------------------------------------------

import_rows_package() {
    local module_tables="$CFG_SOURCE_DIR/modules/mod-tortoise-db-scripts/sql/module_tables.sql"
    local apply_py="$CFG_SOURCE_DIR/modules/mod-tortoise-db-scripts/sql/import/apply.py"
    if [[ ! -f "$module_tables" ]]; then
        die "Rows module tables SQL not found: $module_tables"
    fi
    if [[ ! -f "$apply_py" ]]; then
        die "Rows package apply.py not found: $apply_py"
    fi
    note "Importing rows module tables into $DB_WORLD..."
    if ! mysql_run "$DB_WORLD" < "$module_tables"; then
        die "Failed importing module_tables.sql into $DB_WORLD"
    fi
    note "Applying rows import package..."
    local apply_out=""
    if ! apply_out="$(TW_DB_PASSWORD="$CFG_DB_PASSWORD" "$PYTHON_BIN" "$apply_py" \
        --db "$DB_WORLD" \
        --host "$CFG_DB_HOST" \
        --port "$CFG_DB_PORT" \
        --user "$CFG_DB_USER" \
        --mysql "$MYSQL_BIN" 2>&1)"; then
        printf '%s\n' "$apply_out" | redact_stream >&2
        die "Rows package apply.py failed"
    fi
    printf '%s\n' "$apply_out" | redact_stream
    if ! grep -q 'PACKAGE PASS' <<<"$apply_out"; then
        die "Rows package did not report PACKAGE PASS"
    fi
    local spec name expected actual specs expected_file
    # The expected counts are the package's own EXPECTED.txt (they change with the package).
    expected_file="$(dirname "$apply_py")/EXPECTED.txt"
    specs="$(sed -n -E 's/^[[:space:]]*(conditions|generic_scripts|mcm_condition_map)[[:space:]]*=[[:space:]]*([0-9]+)[[:space:]]*$/\1:\2/p' "$expected_file" | tr -d '\r')"
    [[ -n "$specs" ]] || die "No expected counts found in $expected_file"
    for spec in $specs; do
        name="${spec%%:*}"
        expected="${spec##*:}"
        if ! grep -Eq "${name}[[:space:]]+${expected}([[:space:]]|$)" <<<"$apply_out"; then
            die "Rows package count check failed for $name (expected $expected)"
        fi
        if ! actual="$(mysql_run "$DB_WORLD" -N -B -e "SELECT COUNT(*) FROM $name" 2>&1)"; then
            printf '%s\n' "$actual" | redact_stream >&2
            die "Rows import count query failed for $name"
        fi
        actual="$(printf '%s' "$actual" | tr -d '[:space:]')"
        if [[ "$actual" != "$expected" ]]; then
            die "Rows import count mismatch for $name: got '$actual' expected '$expected'"
        fi
    done
    ok "Rows package verified (PACKAGE PASS; $(printf '%s ' $specs))"
}

sync_core_migrations() {
    local dir="$CFG_SOURCE_DIR/sql/migrations"
    if [[ ! -d "$dir" ]]; then
        return 0
    fi
    local applied_ids f base ts
    if ! applied_ids="$(mysql_run "$DB_WORLD" -N -B -e "SELECT id FROM \`migrations\`" 2>/dev/null)"; then
        die "Failed checking core migrations in $DB_WORLD"
    fi
    for f in "$dir"/*_world.sql; do
        [[ -f "$f" ]] || continue
        base="$(basename "$f")"
        ts="${base%%_*}"
        [[ "$ts" =~ ^[0-9]{14}$ ]] || continue
        if printf '%s\n' "$applied_ids" | grep -qx "$ts"; then
            continue
        fi
        note "Applying core migration $base..."
        if ! mysql_run "$DB_WORLD" < "$f"; then
            die "Failed applying core migration $base to $DB_WORLD"
        fi
        applied_ids="$applied_ids"$'\n'"$ts"
    done
}

prep_database() {
    if [[ "$NO_DB" == "1" ]]; then
        note "Database prep skipped (--no-db)."
        return 0
    fi
    local all_dbs=("$DB_WORLD" "$DB_CHARACTERS" "$DB_LOGON" "$DB_LOGS")
    local existing=()
    local db
    for db in "${all_dbs[@]}"; do
        if db_exists "$db"; then
            existing+=("$db")
        fi
    done

    # Guard: any target database that holds at least one table is protected (a hand-made or
    # half-imported database has no migrations table), same rule as Install-Testlab.ps1.
    local has_tables=0 tables_db=""
    for db in "${all_dbs[@]}"; do
        if db_exists "$db"; then
            if [[ "$(table_count "$db")" != "0" ]]; then
                has_tables=1
                tables_db="$db"
            fi
        fi
    done
    if [[ "$has_tables" == "1" && "$FORCE_DB" != "1" ]]; then
        die "Database $tables_db already contains tables; refusing to overwrite (nothing was changed or backed up). Re-run with --force-db to drop and rebuild all four databases."
    fi

    local backup_sub=""
    # backed up only when the drop below will happen (a refused run writes nothing)
    if [[ ${#existing[@]} -gt 0 && "$FORCE_DB" == "1" && "$CFG_BACKUP_ENABLED" == "1" ]]; then
        local stamp out
        stamp="$(date +%Y%m%d-%H%M%S)"
        backup_sub="$CFG_BACKUP_DIR/$stamp"
        if ! mkdir -p "$backup_sub"; then
            die "Failed to create backup directory: $backup_sub"
        fi
        for db in "${existing[@]}"; do
            out="$backup_sub/$db.sql"
            note "Backing up database $db to $out"
            if ! MYSQL_PWD="$CFG_DB_PASSWORD" "$MYSQLDUMP_BIN" \
                --host="$CFG_DB_HOST" \
                --port="$CFG_DB_PORT" \
                --user="$CFG_DB_USER" \
                --single-transaction \
                --routines \
                --events \
                --databases "$db" \
                --result-file="$out"; then
                die "Backup failed for database $db (requested backup dir: $backup_sub)"
            fi
        done
    elif [[ ${#existing[@]} -gt 0 && "$FORCE_DB" == "1" ]]; then
        note "Existing target databases found; backup.enabled is false, no backup will be created."
    fi

    if [[ "$FORCE_DB" == "1" ]]; then
        note "Dropping all four target databases for rebuild (--force-db)."
        for db in "${all_dbs[@]}"; do
            if ! mysql_run "" -e "DROP DATABASE IF EXISTS \`$db\`"; then
                die "Failed to drop database $db"
            fi
        done
    fi

    note "Running companion sql/setup_databases.ps1..."
    local setup_out=""
    if ! setup_out="$(MYSQL_PASSWORD="$CFG_DB_PASSWORD" pwsh -NoLogo -NoProfile -NonInteractive \
        -File "$CFG_DB_DIR/sql/setup_databases.ps1" \
        -DbHost "$CFG_DB_HOST" \
        -Port "$CFG_DB_PORT" \
        -User "$CFG_DB_USER" \
        -Prefix "$CFG_DB_PREFIX" \
        -MySQL "$MYSQL_BIN" 2>&1)"; then
        printf '%s\n' "$setup_out" | redact_stream >&2
        die "setup_databases.ps1 failed"
    fi
    printf '%s\n' "$setup_out" | redact_stream
    if ! table_exists "$DB_WORLD" "migrations"; then
        die "setup_databases.ps1 completed but the migrations table is missing from $DB_WORLD"
    fi
    ok "Database setup verified (migrations table present in $DB_WORLD)"
    sync_core_migrations

    if [[ "$ROWS_SELECTED" == "1" ]]; then
        import_rows_package
    else
        note "Rows SQL import not required for selection $CFG_SELECTION."
    fi
}

# --- Server layout, templates, resolved JSON ------------------------------------

find_module_library() {
    local name="$1"
    local dir candidate found
    for dir in \
        "$CFG_SOURCE_DIR/bin/modules/Release" \
        "$CFG_SOURCE_DIR/bin/modules" \
        "$CFG_BUILD_DIR/bin/Release/modules" \
        "$CFG_BUILD_DIR/bin/modules" \
        "$CFG_BUILD_DIR/modules/Release" \
        "$CFG_BUILD_DIR/modules" \
        "$CFG_BUILD_DIR/lib/modules"; do
        for candidate in \
            "$dir/lib${name}.so" \
            "$dir/${name}.so" \
            "$dir/lib${name}.dll" \
            "$dir/${name}.dll"; do
            if [[ -f "$candidate" ]]; then
                printf '%s' "$candidate"
                return 0
            fi
        done
    done
    found="$({ find "$CFG_BUILD_DIR" "$CFG_SOURCE_DIR/bin" -type f \
        \( -name "lib${name}.so" -o -name "${name}.so" -o -name "${name}.dll" \) \
        2>/dev/null || true; } | head -n 1)"
    if [[ -n "$found" ]]; then
        printf '%s' "$found"
        return 0
    fi
    return 1
}

stage_module() {
    local name="$1"
    local lib
    if ! lib="$(find_module_library "$name")"; then
        die "Dynamic module library for '$name' not found (looked for ${name}.so / lib${name}.so in build/source bin)"
    fi
    if ! cp -f "$lib" "$CFG_SERVER_DIR/bin/modules/$(basename "$lib")"; then
        die "Failed to copy module library: $lib"
    fi
    note "Staged module $(basename "$lib") into bin/modules/"
}

stage_module_configs() {
    local label="$1"
    local module_root="$2"
    local conf_dir="$module_root/conf"
    if [[ ! -d "$conf_dir" ]]; then
        return 0
    fi
    if ! mkdir -p "$CFG_SERVER_DIR/etc/modules"; then
        die "Failed to create module config directory: $CFG_SERVER_DIR/etc/modules"
    fi
    local dist base dest
    for dist in "$conf_dir"/*.conf.dist; do
        if [[ ! -e "$dist" ]]; then
            continue
        fi
        base="$(basename "$dist")"
        dest="$CFG_SERVER_DIR/etc/modules/${base%.dist}"
        if ! cp -f "$dist" "$dest"; then
            die "Failed to stage module config from $dist"
        fi
        note "Staged $label module config: etc/modules/${base%.dist}"
    done
}

stage_bots_dynamic_module() {
    local lib=""
    if ! lib="$(find_module_library "TortoiseBots")"; then
        lib="$({ find "$CFG_BUILD_DIR" "$CFG_SOURCE_DIR/bin" -type f \
            \( -iname 'lib*tortoisebots*.so' -o -iname '*tortoisebots*.dll' \) \
            2>/dev/null || true; } | head -n 1)"
    fi
    if [[ -z "$lib" ]]; then
        die "Bots is dynamic, but no TortoiseBots shared library was found under build/source bin"
    fi
    if ! cp -f "$lib" "$CFG_SERVER_DIR/bin/modules/libTortoiseBots.so"; then
        die "Failed to copy bots module library: $lib"
    fi
    note "Staged bots module $(basename "$lib") as bin/modules/libTortoiseBots.so"
}

render_conf() {
    local mode="$1"
    local template="$2"
    local output="$3"
    if [[ ! -f "$template" ]]; then
        die "Config template not found: $template"
    fi
    local render_out
    if ! render_out="$(TESTLAB_CONF_MODE="$mode" \
        TESTLAB_DB_HOST="$CFG_DB_HOST" \
        TESTLAB_DB_PORT="$CFG_DB_PORT" \
        TESTLAB_DB_USER="$CFG_DB_USER" \
        TESTLAB_DB_PASSWORD="$CFG_DB_PASSWORD" \
        TESTLAB_DB_PREFIX="$CFG_DB_PREFIX" \
        TESTLAB_DATA_DIR="$CFG_DATA_DIR" \
        TESTLAB_LOGS_DIR="$CFG_SERVER_DIR/logs" \
        TESTLAB_WORLD_PORT="$CFG_PORT_WORLD" \
        TESTLAB_REALM_PORT="$CFG_PORT_REALM" \
        TESTLAB_SOAP_PORT="$CFG_PORT_SOAP" \
        "$PYTHON_BIN" - "$template" "$output" <<'PYCONF'
import os
import re
import sys

template = sys.argv[1]
output = sys.argv[2]
mode = os.environ["TESTLAB_CONF_MODE"]

with open(template, "r", encoding="utf-8") as fh:
    lines = fh.read().splitlines()


def q(value):
    return '"' + str(value).replace("\\", "\\\\").replace('"', '\\"') + '"'


def set_key(lines, key, rendered):
    pattern = re.compile(r"^\s*" + re.escape(key) + r"\s*=")
    found = False
    out = []
    for line in lines:
        if pattern.match(line):
            out.append(rendered)
            found = True
        else:
            out.append(line)
    if not found:
        out.append(rendered)
    return out


host = os.environ.get("TESTLAB_DB_HOST", "")
port = os.environ.get("TESTLAB_DB_PORT", "")
user = os.environ.get("TESTLAB_DB_USER", "")
password = os.environ.get("TESTLAB_DB_PASSWORD", "")
prefix = os.environ.get("TESTLAB_DB_PREFIX", "")
data_dir = os.environ.get("TESTLAB_DATA_DIR", "")
logs_dir = os.environ.get("TESTLAB_LOGS_DIR", "")
world_port = os.environ.get("TESTLAB_WORLD_PORT", "")
realm_port = os.environ.get("TESTLAB_REALM_PORT", "")
soap_port = os.environ.get("TESTLAB_SOAP_PORT", "")


def db_info(db):
    return q(";".join([host, port, user, password, db]))


if mode == "world":
    lines = set_key(lines, "DataDir", "DataDir = " + q(data_dir))
    lines = set_key(lines, "LogsDir", "LogsDir = " + q(logs_dir))
    lines = set_key(lines, "LoginDatabase.Info", "LoginDatabase.Info = " + db_info(prefix + "_logon"))
    lines = set_key(lines, "WorldDatabase.Info", "WorldDatabase.Info = " + db_info(prefix))
    lines = set_key(lines, "CharacterDatabase.Info", "CharacterDatabase.Info = " + db_info(prefix + "_characters"))
    lines = set_key(lines, "LogsDatabase.Info", "LogsDatabase.Info = " + db_info(prefix + "_logs"))
    lines = set_key(lines, "WorldServerPort", "WorldServerPort = " + world_port)
    lines = set_key(lines, "BindIP", "BindIP = " + q("0.0.0.0"))
    lines = set_key(lines, "SkipCinematics", "SkipCinematics = 1")
    lines = set_key(lines, "SOAP.Enabled", "SOAP.Enabled = 0")
    lines = set_key(lines, "SOAP.Port", "SOAP.Port = " + soap_port)
elif mode == "realm":
    lines = set_key(lines, "LoginDatabaseInfo", "LoginDatabaseInfo = " + db_info(prefix + "_logon"))
    lines = set_key(lines, "LogsDir", "LogsDir = " + q(logs_dir))
    lines = set_key(lines, "RealmServerPort", "RealmServerPort = " + realm_port)
    lines = set_key(lines, "BindIP", "BindIP = " + q("0.0.0.0"))
    lines = set_key(lines, "VanillaLayoutMaxBuild", "VanillaLayoutMaxBuild = 7272")
else:
    raise SystemExit("unknown config mode: " + mode)

with open(output, "w", encoding="utf-8", newline="\n") as fh:
    fh.write("\n".join(lines) + "\n")
PYCONF
)"; then
        die "Failed to render config: $output"
    fi
}

write_resolved_json() {
    local out="$CFG_SERVER_DIR/etc/testlab.resolved.json"
    local flags_nl targets_nl generator bots_link rows_import
    flags_nl="$(printf '%s\n' "${CMAKE_FLAGS[@]}")"
    targets_nl="$(printf '%s\n' "${BUILD_TARGETS[@]}")"
    generator="$CFG_CMAKE_GENERATOR"
    if [[ -z "$generator" ]]; then
        generator="Unix Makefiles"
    fi
    if [[ "$CFG_BOTS" == "off" ]]; then
        bots_link=""
    else
        bots_link="$CFG_SOURCE_DIR/modules/TortoiseBots"
    fi
    rows_import="false"
    if [[ "$ROWS_SELECTED" == "1" ]]; then
        rows_import="true"
    fi
    local extract_true="false" backup_true="false" start_true="false"
    if [[ "$CFG_EXTRACT_ENABLED" == "1" ]]; then extract_true="true"; fi
    if [[ "$CFG_BACKUP_ENABLED" == "1" ]]; then backup_true="true"; fi
    if [[ "$CFG_START" == "1" ]]; then start_true="true"; fi
    local json_out
    if ! json_out="$(R_SELECTION="$CFG_SELECTION" \
        R_BOTS="$CFG_BOTS" \
        R_BOTS_DIR="$CFG_BOTS_DIR" \
        R_BOTS_LINK="$bots_link" \
        R_CMAKE_GENERATOR="$generator" \
        R_CMAKE_ARCH="$CFG_CMAKE_ARCH" \
        R_CMAKE_FLAGS="$flags_nl" \
        R_BUILD_TARGETS="$targets_nl" \
        R_BUILD_TYPE="Release" \
        R_ROWS_IMPORT="$rows_import" \
        R_EXTRACT_ENABLED="$extract_true" \
        R_EXTRACT_THREADS="$CFG_EXTRACT_THREADS" \
        R_EXTRACT_FLAGS="$CFG_EXTRACT_FLAGS" \
        R_EXTRACTOR_DIR="$CFG_EXTRACT_EXTRACTOR_DIR" \
        R_TESTLAB_ROOT="$CFG_TESTLAB_ROOT" \
        R_SOURCE_DIR="$CFG_SOURCE_DIR" \
        R_DB_REPO_DIR="$CFG_DB_DIR" \
        R_CLIENT_DIR="$CFG_CLIENT_DIR" \
        R_DATA_DIR="$CFG_DATA_DIR" \
        R_BUILD_DIR="$CFG_BUILD_DIR" \
        R_SERVER_DIR="$CFG_SERVER_DIR" \
        R_DB_HOST="$CFG_DB_HOST" \
        R_DB_PORT="$CFG_DB_PORT" \
        R_DB_USER="$CFG_DB_USER" \
        R_DB_PREFIX="$CFG_DB_PREFIX" \
        R_DB_WORLD="$DB_WORLD" \
        R_DB_CHARACTERS="$DB_CHARACTERS" \
        R_DB_LOGON="$DB_LOGON" \
        R_DB_LOGS="$DB_LOGS" \
        R_BACKUP_ENABLED="$backup_true" \
        R_BACKUP_DIR="$CFG_BACKUP_DIR" \
        R_PORT_WORLD="$CFG_PORT_WORLD" \
        R_PORT_REALM="$CFG_PORT_REALM" \
        R_PORT_SOAP="$CFG_PORT_SOAP" \
        R_REALM_NAME="$CFG_REALM_NAME" \
        R_ACCOUNT_USERNAME="$NORMALIZED_USERNAME" \
        R_ACCOUNT_GMLEVEL="$CFG_FIRST_ACCOUNT_GMLEVEL" \
        R_START="$start_true" \
        R_RUNTIME_DLL_DIR="$CFG_RUNTIME_DLL_DIR" \
        "$PYTHON_BIN" - "$out" <<'PYJSON'
import json
import os
import sys


def boolean(name):
    return os.environ.get(name, "false") == "true"


def lines(name):
    return [x for x in os.environ.get(name, "").splitlines() if x]


resolved = {
    "selection": os.environ.get("R_SELECTION", ""),
    "bots": os.environ.get("R_BOTS", ""),
    "bots_dir": os.environ.get("R_BOTS_DIR", ""),
    "bots_link": os.environ.get("R_BOTS_LINK", ""),
    "cmake_generator": os.environ.get("R_CMAKE_GENERATOR", ""),
    "cmake_arch": os.environ.get("R_CMAKE_ARCH", ""),
    "cmake_flags": lines("R_CMAKE_FLAGS"),
    "build_targets": lines("R_BUILD_TARGETS"),
    "build_type": os.environ.get("R_BUILD_TYPE", "Release"),
    "rows_sql_import": boolean("R_ROWS_IMPORT"),
    "extract_enabled": boolean("R_EXTRACT_ENABLED"),
    "extract_threads": int(os.environ.get("R_EXTRACT_THREADS", "0") or "0"),
    "extract_flags": os.environ.get("R_EXTRACT_FLAGS", ""),
    "extractor_dir": os.environ.get("R_EXTRACTOR_DIR", ""),
    "testlab_root": os.environ.get("R_TESTLAB_ROOT", ""),
    "source_dir": os.environ.get("R_SOURCE_DIR", ""),
    "db_repo_dir": os.environ.get("R_DB_REPO_DIR", ""),
    "client_dir": os.environ.get("R_CLIENT_DIR", ""),
    "data_dir": os.environ.get("R_DATA_DIR", ""),
    "build_dir": os.environ.get("R_BUILD_DIR", ""),
    "server_dir": os.environ.get("R_SERVER_DIR", ""),
    "database": {
        "host": os.environ.get("R_DB_HOST", ""),
        "port": int(os.environ.get("R_DB_PORT", "0") or "0"),
        "user": os.environ.get("R_DB_USER", ""),
        "prefix": os.environ.get("R_DB_PREFIX", ""),
        "databases": {
            "world": os.environ.get("R_DB_WORLD", ""),
            "characters": os.environ.get("R_DB_CHARACTERS", ""),
            "logon": os.environ.get("R_DB_LOGON", ""),
            "logs": os.environ.get("R_DB_LOGS", ""),
        },
    },
    "backup": {
        "enabled": boolean("R_BACKUP_ENABLED"),
        "dir": os.environ.get("R_BACKUP_DIR", ""),
    },
    "ports": {
        "world": int(os.environ.get("R_PORT_WORLD", "0") or "0"),
        "realm": int(os.environ.get("R_PORT_REALM", "0") or "0"),
        "soap": int(os.environ.get("R_PORT_SOAP", "0") or "0"),
    },
    "realm_name": os.environ.get("R_REALM_NAME", ""),
    "first_account": {
        "username": os.environ.get("R_ACCOUNT_USERNAME", ""),
        "gmlevel": int(os.environ.get("R_ACCOUNT_GMLEVEL", "0") or "0"),
    },
    "start": boolean("R_START"),
    "runtime_dll_dir": os.environ.get("R_RUNTIME_DLL_DIR", ""),
}

with open(sys.argv[1], "w", encoding="utf-8", newline="\n") as fh:
    json.dump(resolved, fh, indent=2, sort_keys=True)
    fh.write("\n")
PYJSON
)"; then
        die "Failed to write resolved config: $out"
    fi
}

layout_server() {
    if ! mkdir -p \
        "$CFG_SERVER_DIR/bin" \
        "$CFG_SERVER_DIR/etc" \
        "$CFG_SERVER_DIR/logs" \
        "$CFG_SERVER_DIR/bin/modules"; then
        die "Failed to create server directory layout under $CFG_SERVER_DIR"
    fi

    local mangosd_path realmd_path
    if ! mangosd_path="$(find_binary mangosd)"; then
        die "mangosd binary not found under $CFG_SOURCE_DIR/bin or $CFG_BUILD_DIR"
    fi
    if ! realmd_path="$(find_binary realmd)"; then
        die "realmd binary not found under $CFG_SOURCE_DIR/bin or $CFG_BUILD_DIR"
    fi
    if ! cp -f "$mangosd_path" "$CFG_SERVER_DIR/bin/mangosd"; then
        die "Failed to copy mangosd into $CFG_SERVER_DIR/bin"
    fi
    if ! cp -f "$realmd_path" "$CFG_SERVER_DIR/bin/realmd"; then
        die "Failed to copy realmd into $CFG_SERVER_DIR/bin"
    fi
    chmod +x "$CFG_SERVER_DIR/bin/mangosd" "$CFG_SERVER_DIR/bin/realmd" 2>/dev/null || die "Failed to mark server binaries executable"
    note "Staged executables into bin/"

    if [[ "$ROWS_SELECTED" == "1" ]]; then
        stage_module "mod-tortoise-db-scripts"
        stage_module_configs "mod-tortoise-db-scripts" "$CFG_SOURCE_DIR/modules/mod-tortoise-db-scripts"
    fi
    if [[ "$CFG_SELECTION" == "cpp" || "$CFG_SELECTION" == "both" ]]; then
        if [[ ${#CPP_MODULES[@]} -gt 0 ]]; then
            local entry
            for entry in "${CPP_MODULES[@]}"; do
                stage_module "$entry"
                stage_module_configs "$entry" "$CFG_SOURCE_DIR/modules/$entry"
            done
        fi
    fi
    if [[ "$CFG_BOTS" == "dynamic" ]]; then
        stage_bots_dynamic_module
    fi
    if [[ "$CFG_BOTS" != "off" ]]; then
        stage_module_configs "TortoiseBots" "$CFG_BOTS_DIR"
    fi

    note "Note: Windows runtime DLLs (libeay32.dll, libmySQL.dll) are not staged on Linux."

    local mangosd_template="$CFG_BUILD_DIR/src/mangosd/mangosd.conf.dist"
    local realmd_template="$CFG_SOURCE_DIR/src/realmd/realmd.conf.dist.in"
    if [[ ! -f "$mangosd_template" ]]; then
        die "mangosd config template not found in build tree: $mangosd_template (run CMake configure without --no-build)."
    fi
    if [[ ! -f "$realmd_template" ]]; then
        die "realmd config template not found: $realmd_template"
    fi

    render_conf "world" "$mangosd_template" "$CFG_SERVER_DIR/etc/mangosd.conf"
    render_conf "realm" "$realmd_template" "$CFG_SERVER_DIR/etc/realmd.conf"
    ok "Rendered etc/mangosd.conf and etc/realmd.conf"

    write_resolved_json
    ok "Wrote etc/testlab.resolved.json (no secrets)"
}

# --- Logon rows and first account -----------------------------------------------

apply_logon_rows() {
    if [[ "$NO_DB" == "1" ]]; then
        note "Logon rows skipped (--no-db)."
        return 0
    fi
    local logon_sql
    if ! logon_sql="$(TESTLAB_REALM_NAME="$CFG_REALM_NAME" \
        TESTLAB_WORLD_PORT="$CFG_PORT_WORLD" \
        "$PYTHON_BIN" - <<'PYROWS'
import os
import sys

realm = os.environ["TESTLAB_REALM_NAME"].replace("\\", "\\\\").replace("'", "''")
port = int(os.environ["TESTLAB_WORLD_PORT"])
digest = "95EDB27C7823B363CBDDAB56A392E7CB73FCCA20"

sql = f"""
UPDATE `allowed_clients`
SET `integrity_hash`='{digest}'
WHERE `major_version`=1 AND `minor_version`=18 AND `bugfix_version`=1
  AND `hotfix_version`='' AND `build`=7272 AND `os`='Win' AND `platform`='x86';

INSERT INTO `allowed_clients`
  (`major_version`, `minor_version`, `bugfix_version`, `hotfix_version`, `build`, `os`, `platform`, `integrity_hash`)
SELECT 1, 18, 1, '', 7272, 'Win', 'x86', '{digest}' FROM DUAL
WHERE NOT EXISTS (
  SELECT 1 FROM `allowed_clients`
  WHERE `major_version`=1 AND `minor_version`=18 AND `bugfix_version`=1
    AND `hotfix_version`='' AND `build`=7272 AND `os`='Win' AND `platform`='x86'
);

REPLACE INTO `realmlist`
  (`id`, `name`, `address`, `localAddress`, `localSubnetMask`, `port`, `icon`,
   `realmflags`, `timezone`, `allowedSecurityLevel`, `population`,
   `gamebuild_min`, `gamebuild_max`, `flag`, `realmbuilds`)
VALUES
  (1, '{realm}', '127.0.0.1', '127.0.0.1', '255.255.255.0', {port}, 1,
   0, 1, 0, 0, 0, 0, 2, '5875 6005 6141  7272');
"""
sys.stdout.write(sql)
PYROWS
)"; then
        die "Failed to build logon rows SQL"
    fi
    if ! printf '%s\n' "$logon_sql" | mysql_run "$DB_LOGON"; then
        die "Failed applying logon rows to $DB_LOGON"
    fi
    ok "Applied realmlist id 1 and allowed_clients 1.18.1/7272 Win x86"
}

create_first_account() {
    if [[ "$NO_DB" == "1" ]]; then
        note "First account skipped (--no-db)."
        ACCOUNT_STATUS="skipped (--no-db)"
        return 0
    fi
    if [[ -z "$CFG_FIRST_ACCOUNT_USERNAME" ]]; then
        note "First account skipped (first_account.username is empty)."
        ACCOUNT_STATUS="skipped (empty username)"
        return 0
    fi

    local esc_user
    if ! esc_user="$(sql_escape "$NORMALIZED_USERNAME")"; then
        die "Failed to SQL-escape account username"
    fi

    local id_out exists_id
    if ! id_out="$(mysql_run "$DB_LOGON" -N -B -e "SELECT id FROM account WHERE username='$esc_user' LIMIT 1" 2>&1)"; then
        printf '%s\n' "$id_out" | redact_stream >&2
        die "Failed checking existing account in $DB_LOGON"
    fi
    exists_id="$(printf '%s' "$id_out" | tr -d '[:space:]')"

    local access_gm="$CFG_FIRST_ACCOUNT_GMLEVEL"
    if (( 10#$access_gm >= 6 )); then
        access_gm=6
    fi

    if [[ -n "$exists_id" ]]; then
        if ! [[ "$exists_id" =~ ^[0-9]+$ ]]; then
            die "Unexpected account id returned for $NORMALIZED_USERNAME"
        fi
        note "Account $NORMALIZED_USERNAME already exists (id $exists_id); leaving account row and password unchanged."
        if ! mysql_run "$DB_LOGON" -e "REPLACE INTO account_access (id, gmlevel, RealmID) VALUES ($exists_id, $access_gm, 1)" >/dev/null; then
            die "Failed to ensure account_access row for existing account"
        fi
        ACCOUNT_STATUS="exists (unchanged)"
        return 0
    fi

    local acc_password="" generated=0
    if [[ -n "$CFG_FIRST_ACCOUNT_PASSWORD" ]]; then
        acc_password="$CFG_FIRST_ACCOUNT_PASSWORD"
    else
        generated=1
        if ! acc_password="$("$PYTHON_BIN" - <<'PYGEN'
import secrets
import string
import sys
alphabet = string.ascii_letters + string.digits
sys.stdout.write("".join(secrets.choice(alphabet) for _ in range(16)))
PYGEN
)"; then
            die "Failed to generate first account password"
        fi
        GENERATED_PASSWORD="$acc_password"
        if ! mkdir -p "$CFG_SERVER_DIR"; then
            die "Failed to create server directory for account file"
        fi
        if ! printf 'username=%s\npassword=%s\n' "$NORMALIZED_USERNAME" "$acc_password" > "$CFG_SERVER_DIR/testlab.account.txt"; then
            die "Failed to write $CFG_SERVER_DIR/testlab.account.txt"
        fi
    fi

    local srp_json
    if ! srp_json="$(TESTLAB_ACCOUNT_PASSWORD="$acc_password" \
        "$PYTHON_BIN" "$SCRIPT_DIR/account_srp6.py" \
        --username "$NORMALIZED_USERNAME" 2>/dev/null)"; then
        die "account_srp6.py failed while computing the SRP6 verifier"
    fi
    local -a fields=()
    mapfile -t fields < <(printf '%s' "$srp_json" | "$PYTHON_BIN" -c 'import json,sys; d=json.load(sys.stdin); sys.stdout.write(d["username"]+"\n"+d["salt"]+"\n"+d["verifier"]+"\n")')
    if [[ ${#fields[@]} -ne 3 ]]; then
        die "Failed to parse account_srp6.py output"
    fi
    local srp_user="${fields[0]}"
    local srp_salt="${fields[1]}"
    local srp_verifier="${fields[2]}"
    if [[ "$srp_user" != "$NORMALIZED_USERNAME" ]]; then
        die "Normalized username mismatch between installer and account_srp6.py"
    fi

    local insert_sql
    if ! insert_sql="$(TESTLAB_ACC_USER="$srp_user" \
        TESTLAB_ACC_GM="$CFG_FIRST_ACCOUNT_GMLEVEL" \
        TESTLAB_ACC_V="$srp_verifier" \
        TESTLAB_ACC_S="$srp_salt" \
        "$PYTHON_BIN" - <<'PYINS'
import os
import sys


def esc(value):
    return value.replace("\\", "\\\\").replace("'", "''")


user = esc(os.environ["TESTLAB_ACC_USER"])
gm = int(os.environ["TESTLAB_ACC_GM"])
verifier = os.environ["TESTLAB_ACC_V"]
salt = os.environ["TESTLAB_ACC_S"]
sql = (
    "INSERT INTO `account` (`username`, `gmlevel`, `v`, `s`, `joindate`) "
    "VALUES ('%s', %d, '%s', '%s', NOW());" % (user, gm, verifier, salt)
)
sys.stdout.write(sql)
PYINS
)"; then
        die "Failed to build account insert SQL"
    fi
    if ! printf '%s\n' "$insert_sql" | mysql_run "$DB_LOGON"; then
        die "Failed inserting first account $NORMALIZED_USERNAME"
    fi

    local new_id_out new_id
    if ! new_id_out="$(mysql_run "$DB_LOGON" -N -B -e "SELECT id FROM account WHERE username='$esc_user' LIMIT 1" 2>&1)"; then
        printf '%s\n' "$new_id_out" | redact_stream >&2
        die "Failed reading new account id for $NORMALIZED_USERNAME"
    fi
    new_id="$(printf '%s' "$new_id_out" | tr -d '[:space:]')"
    if ! [[ "$new_id" =~ ^[0-9]+$ ]]; then
        die "Unexpected account id for new account $NORMALIZED_USERNAME"
    fi
    if ! mysql_run "$DB_LOGON" -e "REPLACE INTO account_access (id, gmlevel, RealmID) VALUES ($new_id, $access_gm, 1)" >/dev/null; then
        die "Failed to insert account_access row for new account"
    fi
    ACCOUNT_STATUS="created"
    if [[ "$generated" == "1" ]]; then
        note "Generated first account password stored in $CFG_SERVER_DIR/testlab.account.txt"
    else
        note "Created first account $NORMALIZED_USERNAME using configured password (not printed)."
    fi
    ok "First account ready: $NORMALIZED_USERNAME (account_access gmlevel $access_gm, RealmID 1)"
}

# --- Start and summary ----------------------------------------------------------

tcp_ready() {
    local port="$1"
    timeout 1 bash -c "exec 3<>/dev/tcp/127.0.0.1/${port}" >/dev/null 2>&1
}

stop_started() {
    local pid
    if [[ ${#STARTED_PIDS[@]} -eq 0 ]]; then
        return 0
    fi
    for pid in "${STARTED_PIDS[@]}"; do
        if [[ -n "$pid" ]] && kill -0 "$pid" 2>/dev/null; then
            kill "$pid" 2>/dev/null || true
        fi
    done
    sleep 1
    for pid in "${STARTED_PIDS[@]}"; do
        if [[ -n "$pid" ]] && kill -0 "$pid" 2>/dev/null; then
            kill -9 "$pid" 2>/dev/null || true
        fi
    done
    for pid in "${STARTED_PIDS[@]}"; do
        if [[ -n "$pid" ]]; then
            wait "$pid" 2>/dev/null || true
        fi
    done
    STARTED_PIDS=()
}

start_servers() {
    local realmd_bin="$CFG_SERVER_DIR/bin/realmd"
    local mangosd_bin="$CFG_SERVER_DIR/bin/mangosd"
    if [[ ! -x "$realmd_bin" || ! -x "$mangosd_bin" ]]; then
        START_ERROR="server executables missing or not executable under $CFG_SERVER_DIR/bin"
        return 1
    fi
    if ! mkdir -p "$CFG_SERVER_DIR/logs"; then
        START_ERROR="failed to create logs directory $CFG_SERVER_DIR/logs"
        return 1
    fi
    if tcp_ready "$CFG_PORT_WORLD"; then
        START_ERROR="World TCP port $CFG_PORT_WORLD is already in use; refusing to start"
        return 1
    fi
    if tcp_ready "$CFG_PORT_REALM"; then
        START_ERROR="Realm TCP port $CFG_PORT_REALM is already in use; refusing to start"
        return 1
    fi

    ( cd "$CFG_SERVER_DIR/bin" && exec ./realmd -c ../etc/realmd.conf ) \
        > "$CFG_SERVER_DIR/logs/installer-realmd.log" 2>&1 &
    REALMD_PID=$!
    STARTED_PIDS+=("$REALMD_PID")

    local console_fifo="$CFG_SERVER_DIR/logs/.mangosd.stdin"
    rm -f "$console_fifo"
    if ! mkfifo "$console_fifo"; then
        START_ERROR="failed to create console fifo $console_fifo"
        return 1
    fi
    ( cd "$CFG_SERVER_DIR/bin" && exec 3<> "$console_fifo" && exec ./mangosd -c ../etc/mangosd.conf <&3 ) \
        > "$CFG_SERVER_DIR/logs/installer-mangosd.log" 2>&1 &
    MANGOSD_PID=$!
    STARTED_PIDS+=("$MANGOSD_PID")

    local server_log="$CFG_SERVER_DIR/logs/Server.log"
    local world_initialized=0
    local world_port_ready=0
    local realm_port_ready=0
    local deadline=$((SECONDS + 120))
    while (( SECONDS < deadline )); do
        if ! kill -0 "$REALMD_PID" 2>/dev/null; then
            START_ERROR="realmd exited early (see $CFG_SERVER_DIR/logs/installer-realmd.log)"
            return 1
        fi
        if ! kill -0 "$MANGOSD_PID" 2>/dev/null; then
            START_ERROR="mangosd exited early (see $CFG_SERVER_DIR/logs/installer-mangosd.log)"
            return 1
        fi
        if [[ "$world_initialized" == "0" ]] && grep -qF "World initialized." "$server_log" 2>/dev/null; then
            world_initialized=1
        fi
        if [[ "$world_port_ready" == "0" ]] && tcp_ready "$CFG_PORT_WORLD"; then
            world_port_ready=1
        fi
        if [[ "$realm_port_ready" == "0" ]] && tcp_ready "$CFG_PORT_REALM"; then
            realm_port_ready=1
        fi
        if [[ "$world_initialized" == "1" && "$world_port_ready" == "1" && "$realm_port_ready" == "1" ]]; then
            break
        fi
        sleep 1
    done

    if [[ "$world_initialized" != "1" ]]; then
        START_ERROR="timed out waiting for 'World initialized.' in $server_log"
        return 1
    fi
    if [[ "$world_port_ready" != "1" || "$realm_port_ready" != "1" ]]; then
        START_ERROR="timed out waiting for TCP ports world=$CFG_PORT_WORLD realm=$CFG_PORT_REALM"
        return 1
    fi

    if [[ "$ROWS_SELECTED" == "1" ]]; then
        if ! grep -qF "Loaded dynamic module mod-tortoise-db-scripts" \
            "$server_log" "$CFG_SERVER_DIR/logs/installer-mangosd.log" 2>/dev/null; then
            START_ERROR="rows module load line 'Loaded dynamic module mod-tortoise-db-scripts' not found in boot logs"
            return 1
        fi
        if ! grep -Eq 'MCM ABI.*api=[0-9]+\.[0-9]+' \
            "$server_log" "$CFG_SERVER_DIR/logs/installer-mangosd.log" 2>/dev/null; then
            START_ERROR="MCM ABI line not found in boot logs"
            return 1
        fi
    fi
    if [[ "$CFG_BOTS" == "dynamic" ]]; then
        if ! grep -qF "Loaded dynamic module TortoiseBots from" \
            "$server_log" "$CFG_SERVER_DIR/logs/installer-mangosd.log" 2>/dev/null; then
            START_ERROR="bots module load line 'Loaded dynamic module TortoiseBots from' not found in boot logs"
            return 1
        fi
    fi
    if [[ "$CFG_SELECTION" == "cpp" || "$CFG_SELECTION" == "both" ]] && [[ ${#CPP_MODULES[@]} -gt 0 ]]; then
        local entry
        for entry in "${CPP_MODULES[@]}"; do
            if [[ -z "$entry" ]]; then
                continue
            fi
            if ! grep -qF "Loaded dynamic module $entry from" \
                "$server_log" "$CFG_SERVER_DIR/logs/installer-mangosd.log" 2>/dev/null; then
                START_ERROR="module load line 'Loaded dynamic module $entry from' not found in boot logs"
                return 1
            fi
        done
    fi

    START_STATUS="started (realmd pid $REALMD_PID, mangosd pid $MANGOSD_PID)"
    return 0
}

print_summary() {
    local result="$1"
    printf '\n=== Testlab summary (%s) ===\n' "$result"
    printf 'Selection: %s; bots: %s\n' "$CFG_SELECTION" "$CFG_BOTS"
    printf 'World port: %s; Realm port: %s; SOAP port: %s\n' \
        "$CFG_PORT_WORLD" "$CFG_PORT_REALM" "$CFG_PORT_SOAP"
    printf 'Databases (%s@%s:%s): %s, %s, %s, %s\n' \
        "$CFG_DB_USER" "$CFG_DB_HOST" "$CFG_DB_PORT" \
        "$DB_WORLD" "$DB_CHARACTERS" "$DB_LOGON" "$DB_LOGS"
    if [[ -n "$CFG_FIRST_ACCOUNT_USERNAME" ]]; then
        printf 'Account username: %s (%s)\n' "$NORMALIZED_USERNAME" "$ACCOUNT_STATUS"
        if [[ -n "$GENERATED_PASSWORD" ]]; then
            printf 'Generated password: %s\n' "$GENERATED_PASSWORD"
            printf 'Password file: %s/testlab.account.txt\n' "$CFG_SERVER_DIR"
        fi
    else
        printf 'Account: skipped (first_account.username empty)\n'
    fi
    printf 'Server dir: %s\n' "$CFG_SERVER_DIR"
    printf 'Resolved config: %s/etc/testlab.resolved.json\n' "$CFG_SERVER_DIR"
    if [[ "$CFG_START" == "1" && "$NO_START" == "0" ]]; then
        if [[ "$result" == "PASS" ]]; then
            printf 'Start: %s\n' "$START_STATUS"
        else
            printf 'Start: failed (%s)\n' "${START_ERROR:-unknown error}"
        fi
    else
        printf 'Start: skipped\n'
    fi
    printf 'Next steps:\n'
    if [[ "$CFG_START" == "1" && "$NO_START" == "0" && "$result" == "PASS" ]]; then
        printf '  Servers are running from %s/bin; logs are in %s/logs.\n' \
            "$CFG_SERVER_DIR" "$CFG_SERVER_DIR"
    else
        printf '  cd "%s/bin" && ./realmd -c ../etc/realmd.conf & ./mangosd -c ../etc/mangosd.conf &\n' \
            "$CFG_SERVER_DIR"
    fi
    printf '  Logs: %s/logs (installer logs: installer-realmd.log, installer-mangosd.log)\n' \
        "$CFG_SERVER_DIR"
    printf '  Reconnect with the configured realm %s on port %s.\n' \
        "$CFG_REALM_NAME" "$CFG_PORT_WORLD"
}

# --- Main -----------------------------------------------------------------------

if [[ ! -f "$CONFIG_PATH" ]]; then
    die "Config file not found: $CONFIG_PATH"
fi
if ! command -v python3 >/dev/null 2>&1; then
    die "python3 is required to read the JSON config and run helper steps"
fi
PYTHON_BIN="$(command -v python3)"

load_config "$CONFIG_PATH"
validate_config
derive_cmake_flags
print_plan

preflight

if [[ "$CHECK_ONLY" == "1" ]]; then
    if [[ -d "$CFG_SOURCE_DIR" ]]; then
        load_cpp_modules
    fi
    compute_build_targets
    note "CheckOnly: validation passed; no files were written."
    note "Resolved CMake flags: ${CMAKE_FLAGS[*]}"
    note "Would build targets: ${BUILD_TARGETS[*]}"
    exit 0
fi

ensure_repos
load_cpp_modules
compute_build_targets

run_build
run_extraction
prep_database
layout_server
apply_logon_rows
create_first_account

if [[ "$CFG_START" == "1" && "$NO_START" == "0" ]]; then
    note "Starting realmd and mangosd..."
    if start_servers; then
        ok "Servers started"
    else
        stop_started
        print_summary "FAIL"
        exit 1
    fi
else
    START_STATUS="skipped"
    if [[ "$CFG_START" != "1" ]]; then
        note "Start skipped (config start=false)."
    else
        note "Start skipped (--no-start)."
    fi
fi

print_summary "PASS"
