#!/usr/bin/env bash
#
# setup-testlab.sh - Linux twin of Install-Testlab.ps1 for the MCM testlab.
#
# STATUS: run to PASS on a Linux lab host (Ubuntu): selections mcm and rows (v1 contract), and selection all
# with the pipeline/dump world routes, module SQL and the self-check gates (150 modules, 13 gates, boot gate
# without unexplained errors).
# Windows (Install-Testlab.ps1) remains the primary path. It implements the same selection
# contract and config schema as tools/testlab_pipeline/selection.contract.md:
# the JSON config is read through one embedded python3 helper; all paths come
# from the config or explicit parameters; passwords are never written to logs
# or to testlab.resolved.json; destructive database actions are limited to the
# validated configured prefix and explicit --force-db.
#
# Usage:
#   ./setup-testlab.sh [--config PATH] [--check-only] [--no-extract]
#                      [--no-build] [--no-db] [--no-start] [--no-gates] [--force-db]
#
# Linux notes:
#   - pwsh is required on Linux for the companion sql/setup_databases.ps1
#     step. The extractor driver tools/extract_all.ps1 is Windows-only
#     (hardcoded .exe names and cmd.exe mklink /J in its driver); extraction
#     on Linux is NOT RUN / blocked.
#   - Linux build outputs live under <build_dir>, not <source>/bin/Release.
#   - Requires CMake >= 3.15 for multi-target `cmake --build --target`.
#   - Windows runtime DLLs are NOT staged on Linux (gate runtime_imports_resolve runs ldd instead).
#     The Linux binaries are staged without .exe suffixes.
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

CONFIG_PATH="./testlab.config.json"
CHECK_ONLY=0
NO_EXTRACT=0
NO_BUILD=0
NO_DB=0
NO_START=0
NO_GATES=0
FORCE_DB=0

die() {
    if [[ -n "$CURRENT_STEP_NAME" ]]; then
        printf "%sStep '%s' ran for %s before this failure.%s\n" "$C_GRAY" "$CURRENT_STEP_NAME" \
            "$(format_duration $(( $(date +%s%N) - CURRENT_STEP_NS )))" "$C_OFF"
    fi
    printf 'ERROR: %s\n' "$*" >&2
    exit 1
}

# Console look: the same banners, step numbering and [OK] / [SKIP] / [cmd] / " -> " lines as Install-Testlab.ps1 and the
# original Instalation_pipeline.ps1. Colours (Cyan, Yellow, DarkGray, Green) are ANSI only on a terminal; piped or logged
# output is plain text with the same words.
if [[ -t 1 ]]; then
    C_CYAN=$'\033[36m'; C_YELLOW=$'\033[33m'; C_GRAY=$'\033[90m'; C_GREEN=$'\033[32m'; C_RED=$'\033[31m'; C_OFF=$'\033[0m'
else
    C_CYAN=''; C_YELLOW=''; C_GRAY=''; C_GREEN=''; C_RED=''; C_OFF=''
fi
PIPELINE_START_NS="$(date +%s%N)"
CURRENT_STEP_NAME=""
CURRENT_STEP_NS=0
LOCK_FILE=""
LOCK_OWNED=0
LOCK_FD=""

format_duration() {
    # $1 = nanoseconds; "N.Ns" under a minute, "Xm Ys" from a minute on (same as Format-Duration)
    local ns="$1" secs
    secs=$(( ns / 1000000000 ))
    if (( secs >= 60 )); then
        printf '%dm %ds' $(( secs / 60 )) $(( secs % 60 ))
    else
        printf '%d.%ds' "$secs" $(( (ns % 1000000000) / 100000000 ))
    fi
}

# ---- Progress -----------------------------------------------------------------------------------------------------
# A long external command shows one refreshing status line (elapsed time, a progress text when the step has one, the last
# output line). A console that cannot refresh gets a new line every 15 s; the log keeps one line per 60 s. Nothing here
# changes an exit code, and a line that may carry a secret is never shown.
TIMING_FILE=""
declare -A STEP_ESTIMATE=( [03]="1 minute" [05]="1 minute" [05a]="3 minutes" [05b]="1 minute" [08]="40 minutes" [08a]="45 minutes" [13b]="1 minute" )
CHILD_PIDS=()
PROBE_TEXT=""

step_key() {
    if [[ "$1" =~ ^([0-9]+[a-z]?): ]]; then printf '%s' "${BASH_REMATCH[1]}"; fi
}

step_last_seconds() {
    [[ -n "$TIMING_FILE" && -f "$TIMING_FILE" ]] || return 1
    awk -F'\t' -v k="$1" '$1 == k { print $2; found = 1 } END { exit !found }' "$TIMING_FILE"
}

save_step_seconds() {
    local key="$1" secs="$2" tmp
    [[ -n "$TIMING_FILE" && -n "$key" && -n "${STEP_ESTIMATE[$key]:-}" ]] || return 0
    (( secs >= 5 )) || return 0
    tmp="$(mktemp)"
    { [[ -f "$TIMING_FILE" ]] && awk -F'\t' -v k="$key" '$1 != k' "$TIMING_FILE"; printf '%s\t%s\n' "$key" "$secs"; } > "$tmp" || true
    mv -f "$tmp" "$TIMING_FILE" 2>/dev/null || rm -f "$tmp"
}

rough_duration() {
    local secs="$1" minutes
    if (( secs < 90 )); then
        printf 'about %d seconds' $(( secs < 1 ? 1 : secs ))
    else
        minutes=$(( (secs + 30) / 60 ))
        if (( minutes == 1 )); then printf 'about 1 minute'; else printf 'about %d minutes' "$minutes"; fi
    fi
}

# The hint line before a long step: what it took on this machine last time, else a rough estimate.
write_step_hint() {
    local key last
    key="$(step_key "$1")"
    [[ -n "$key" && -n "${STEP_ESTIMATE[$key]:-}" ]] || return 0
    if last="$(step_last_seconds "$key")" && [[ -n "$last" ]]; then
        sub "this step takes $(rough_duration "$last") on this machine (last run: $(format_duration $(( last * 1000000000 ))))"
    else
        sub "this step takes about ${STEP_ESTIMATE[$key]} on a typical machine (an estimate; no earlier run is recorded here)"
    fi
}

hb_last_line() {
    # the last non-empty output line, shortened; a line that may hold a secret is replaced
    local line
    line="$(tail -n 40 "$1" 2>/dev/null | tr -d '\r' | grep -v '^[[:space:]]*$' | tail -n 1 | cut -c1-120)"
    if [[ "$line" =~ ([Pp]assword|[Pp]asswd|[Pp]wd|[Ss]ecret|[Tt]oken)[[:space:]]*[=:] ]] \
        || { [[ ${#CFG_DB_PASSWORD} -ge 8 ]] && [[ "$line" == *"$CFG_DB_PASSWORD"* ]]; }; then
        line="(line hidden: it may hold a secret)"
    fi
    (( ${#line} > 60 )) && line="${line:0:57}..."
    printf '%s' "$line"
}

# hb_run OUTFILE ACTIVITY PROBE_FUNCTION CMD...: runs CMD in the background (output into OUTFILE, stdin from $HB_STDIN),
# shows the status line while it runs, returns its exit code. The pid is kept in CHILD_PIDS so Ctrl+C can end the tree.
hb_run() {
    local out="$1" activity="$2" probe="$3" pid rc=0 t0 t next_probe=0 next_con=15 next_log=60 can_refresh=0 drawn=0 last text width=100
    shift 3
    "$@" < "${HB_STDIN:-/dev/null}" > "$out" 2>&1 &
    pid=$!
    CHILD_PIDS+=("$pid")
    HB_PID="$pid"
    t0=$SECONDS
    if [[ -t 0 ]] && { : > /dev/tty; } 2>/dev/null; then can_refresh=1; fi
    while kill -0 "$pid" 2>/dev/null; do
        sleep 1
        t=$(( SECONDS - t0 ))
        (( t >= 10 )) || continue
        if [[ -n "$probe" ]] && (( t >= next_probe )); then
            next_probe=$(( t + 5 ))
            PROBE_TEXT=""
            "$probe" "$out" "$t" 2>/dev/null || PROBE_TEXT=""
        fi
        last="$(hb_last_line "$out")"
        text="  ... $activity: $(format_duration $(( t * 1000000000 ))) elapsed${PROBE_TEXT:+ | $PROBE_TEXT}${last:+ | last: $last}"
        if (( t >= next_log )); then
            next_log=$(( t + 60 )); next_con=$(( t + 15 ))
            if (( drawn )); then printf '\r%*s\r' "$width" '' > /dev/tty; drawn=0; fi
            printf '%s%s%s\n' "$C_GRAY" "$text" "$C_OFF"
        elif (( can_refresh )); then
            printf '\r%-*s' "$width" "${text:0:$width}" > /dev/tty
            drawn=1
        elif (( t >= next_con )); then
            next_con=$(( t + 15 ))
            printf '%s\n' "$text" >&3
        fi
    done
    wait "$pid" || rc=$?
    if (( drawn )); then printf '\r%*s\r' "$width" '' > /dev/tty; fi
    CHILD_PIDS=("${CHILD_PIDS[@]/$pid}")
    PROBE_TEXT=""
    return "$rc"
}

# extract_all fills dbc, maps, vmaps, mmaps; the phase shown is the first one still short of its known total.
EX_PHASE=""; EX_T0=0; EX_N0=0
probe_extract() {
    local phase total n pct dt dn eta
    local -A totals=( [dbc]=158 [maps]=2805 [vmaps]=6940 [mmaps]=2029 )
    for phase in dbc maps vmaps mmaps; do
        total="${totals[$phase]}"
        n="$(count_files "$CFG_DATA_DIR/$phase")"
        if (( n < total )) || [[ "$phase" == "mmaps" ]]; then
            if [[ "$EX_PHASE" != "$phase" ]]; then EX_PHASE="$phase"; EX_T0="$2"; EX_N0="$n"; fi
            pct=$(( total > 0 ? (100 * n / total) : 0 )); (( pct > 100 )) && pct=100
            PROBE_TEXT="$phase $n/$total $pct%"
            dt=$(( $2 - EX_T0 )); dn=$(( n - EX_N0 ))
            if (( dt >= 10 && dn > 0 && n < total )); then
                eta=$(( (total - n) * dt / dn ))
                PROBE_TEXT+=" ETA $(format_duration $(( eta * 1000000000 )))"
            fi
            return 0
        fi
    done
}

# Build output: ninja "[N/M]", make "[ NN%]"; the file being compiled comes from the last .cpp named.
probe_build() {
    local f="$1" line n m cur
    line="$(grep -E '^[[:space:]]*\[[[:space:]]*[0-9]+/[0-9]+\]' "$f" 2>/dev/null | tail -n 1)"
    if [[ "$line" =~ \[[[:space:]]*([0-9]+)/([0-9]+)\] ]]; then
        n="${BASH_REMATCH[1]}"; m="${BASH_REMATCH[2]}"
        PROBE_TEXT="compiling $n of $m ($(( 100 * n / (m > 0 ? m : 1) ))%)"
    else
        line="$(grep -E '^\[[[:space:]]*[0-9]+%\]' "$f" 2>/dev/null | tail -n 1)"
        [[ "$line" =~ \[[[:space:]]*([0-9]+)% ]] && PROBE_TEXT="build ${BASH_REMATCH[1]}%"
    fi
    cur="$(grep -oE '[A-Za-z0-9_./+-]+\.(cpp|cc|c)\b' "$f" 2>/dev/null | tail -n 1)"
    [[ -n "$cur" ]] && PROBE_TEXT="${PROBE_TEXT:+$PROBE_TEXT }current: $(basename "$cur")"
    return 0
}

# A SQL file fed to mysql through stdin: bytes read so far from the file position of the process.
probe_stdin() {
    local pos size
    [[ -n "${HB_STDIN:-}" && -n "${HB_PID:-}" ]] || return 0
    pos="$(awk '/^pos:/ { print $2 }' "/proc/$HB_PID/fdinfo/0" 2>/dev/null | head -n 1)"
    size="$(stat -c %s "$HB_STDIN" 2>/dev/null || echo 0)"
    [[ -n "$pos" ]] && PROBE_TEXT="sending $(( pos / 1048576 )) of $(( size / 1048576 )) MB"
    return 0
}

# Ctrl+C / SIGTERM / hangup: end every child this run started (the process trees below them, by pid), drop the lock,
# say where it stopped, exit 130.
kill_tree() {
    local pid="$1" child
    for child in $(pgrep -P "$pid" 2>/dev/null); do
        kill_tree "$child"
    done
    if kill -0 "$pid" 2>/dev/null; then
        kill -TERM "$pid" 2>/dev/null || true
        KILLED=$(( KILLED + 1 ))
    fi
}

on_interrupt() {
    trap '' INT TERM HUP
    KILLED=0
    local pid step="00"
    for pid in ${CHILD_PIDS[@]+"${CHILD_PIDS[@]}"}; do
        [[ -n "$pid" ]] && kill_tree "$pid"
    done
    sleep 1
    for pid in ${CHILD_PIDS[@]+"${CHILD_PIDS[@]}"}; do
        [[ -n "$pid" ]] && kill -KILL "$pid" 2>/dev/null || true
    done
    if [[ -n "$CURRENT_STEP_NAME" ]]; then step="$(step_key "$CURRENT_STEP_NAME")"; fi
    printf '\n%sInterrupted by user at step %s, cleaned up %d processes%s\n' "$C_YELLOW" "$step" "$KILLED" "$C_OFF"
    exit 130
}
KILLED=0

close_step() {
    if [[ -n "$CURRENT_STEP_NAME" ]]; then
        save_step_seconds "$(step_key "$CURRENT_STEP_NAME")" $(( ( $(date +%s%N) - CURRENT_STEP_NS ) / 1000000000 ))
        printf "%s[OK] Step '%s' completed in %s.%s\n" "$C_GRAY" "$CURRENT_STEP_NAME" \
            "$(format_duration $(( $(date +%s%N) - CURRENT_STEP_NS )))" "$C_OFF"
        CURRENT_STEP_NAME=""
    fi
}

step_header() {
    local name="$1" line upper
    close_step
    line="$(printf '%80s' '' | tr ' ' '=')"
    upper="$(printf '%s' "$name" | tr '[:lower:]' '[:upper:]')"
    printf '\n%s%s%s\n' "$C_CYAN" "$line" "$C_OFF"
    printf '%s>>> PIPELINE STEP %s - %s%s\n' "$C_YELLOW" "$upper" "$(date +%H:%M:%S)" "$C_OFF"
    printf '%s%s%s\n\n' "$C_CYAN" "$line" "$C_OFF"
    CURRENT_STEP_NAME="$name"
    CURRENT_STEP_NS="$(date +%s%N)"
    write_step_hint "$name"
}

step_skipped() {
    # $1 = step name, $2 = reason; no banner, as in the original
    close_step
    printf '%s%s - skipped (%s).%s\n' "$C_GRAY" "$1" "$2" "$C_OFF"
}

# A long comma list as lines wrapped at 100 characters, each indented by 2 spaces (the caller prints the header line).
wrap_list() {
    local pad="  " line="" piece i n=$#
    local -a items=("$@")
    for (( i = 0; i < n; i++ )); do
        piece="${items[$i]}"
        (( i < n - 1 )) && piece+=","
        if [[ -z "$line" ]]; then
            line="$piece"
        elif (( ${#pad} + ${#line} + 1 + ${#piece} > 100 )); then
            printf '%s%s\n' "$pad" "$line"
            line="$piece"
        else
            line+=" $piece"
        fi
    done
    [[ -n "$line" ]] && printf '%s%s\n' "$pad" "$line"
    return 0
}

note() {
    printf '%s\n' "$*"
}

sub() {
    printf ' -> %s\n' "$*"
}

ok() {
    printf '%s[OK] %s%s\n' "$C_GREEN" "$*" "$C_OFF"
}

skip_line() {
    printf '%s[SKIP] %s%s\n' "$C_GRAY" "$*" "$C_OFF"
}

# [cmd] <exe> - HH:mm:ss ... [cmd] <exe> finished in <duration>. around an external command; arguments are never printed.
cmd_logged() {
    # CMD_PROBE names a probe function; CMD_SHOW_OUTPUT=1 prints the output after the run (else only on failure).
    local exe_name started rc=0 out
    exe_name="$(basename "$1")"
    started="$(date +%s%N)"
    printf '%s[cmd] %s - %s%s\n' "$C_GRAY" "$exe_name" "$(date +%H:%M:%S)" "$C_OFF"
    out="$(mktemp)"
    hb_run "$out" "$exe_name" "${CMD_PROBE:-}" "$@" || rc=$?
    printf '%s[cmd] %s finished in %s.%s\n' "$C_GRAY" "$exe_name" "$(format_duration $(( $(date +%s%N) - started )))" "$C_OFF"
    if (( rc != 0 )); then
        tail -n 80 "$out" | redact_stream
    elif [[ "${CMD_SHOW_OUTPUT:-0}" == "1" ]]; then
        redact_stream < "$out"
    fi
    rm -f "$out"
    return "$rc"
}

# The CMake flags for the console: the non-module flags in full, the per-module -DMODULE_<NAME>=<mode> flags as one count.
cmake_flag_summary() {
    local flag other="" total=0 dynamic=0
    for flag in "${CMAKE_FLAGS[@]}"; do
        if [[ "$flag" == -DMODULE_* ]]; then
            total=$(( total + 1 ))
            [[ "$flag" == *=dynamic ]] && dynamic=$(( dynamic + 1 ))
        else
            other+="${other:+ }$flag"
        fi
    done
    if (( total > 0 )); then
        other+=" + $total -DMODULE_<NAME>=<mode> flags (dynamic: $dynamic, other: $(( total - dynamic )))"
    fi
    printf '%s' "$other"
}

# For commands whose output is captured: print the two [cmd] lines around them.
cmd_begin() {
    CMD_NAME="$(basename "$1")"
    CMD_NS="$(date +%s%N)"
    printf '%s[cmd] %s - %s%s\n' "$C_GRAY" "$CMD_NAME" "$(date +%H:%M:%S)" "$C_OFF"
}

cmd_end() {
    printf '%s[cmd] %s finished in %s.%s\n' "$C_GRAY" "$CMD_NAME" "$(format_duration $(( $(date +%s%N) - CMD_NS )))" "$C_OFF"
}

release_lock() {
    if [[ "$LOCK_OWNED" == "1" && -n "$LOCK_FILE" ]]; then
        rm -f "$LOCK_FILE"
    fi
    LOCK_OWNED=0
}

# One install per machine and testlab root: flock on the lock file (the kernel drops it when the process dies, so a
# killed run never leaves a stale lock) plus a lock file that says who runs and since when.
acquire_lock() {
    LOCK_FILE="$CFG_TESTLAB_ROOT/install_running.lock"
    if ! command -v flock >/dev/null 2>&1; then
        LOCK_FILE=""
        die "The 'flock' tool (util-linux) is needed for the single-install lock and was not found; install it and start again."
    fi
    exec {LOCK_FD}>>"$LOCK_FILE" || die "Could not open the run lock file $LOCK_FILE; the testlab root has to be writable."
    if ! flock -n "$LOCK_FD"; then
        LOCK_FILE=""
        # Nothing was started by this run: no step banner failure text, exit code 2 as the original.
        printf 'ERROR: Another install is already in progress on this machine (lock %s). Wait for it to finish, then start again.\n' "$CFG_TESTLAB_ROOT/install_running.lock" >&2
        exit 2
    fi
    : > "$LOCK_FILE"
    printf 'Pid=%s\nStarted=%s\nUser=%s\nMachine=%s\nConfigPath=%s\nScript=%s\n' \
        "$$" "$(date '+%Y-%m-%d %H:%M:%S')" "${USER:-unknown}" "$(hostname)" "$CONFIG_PATH" "${BASH_SOURCE[0]}" > "$LOCK_FILE"
    LOCK_OWNED=1
    echo "Single-instance lock acquired: $LOCK_FILE (PID $$)"
}

usage() {
    cat <<'USAGE'
Usage: setup-testlab.sh [options]

Linux twin of Install-Testlab.ps1 (run to PASS on a Linux lab host, selection all
included). Windows is the primary path.

Options:
  --config PATH       Config file (default: ./testlab.config.json)
  --check-only        Validate config/tools/paths, print resolved CMake flags,
                      and do not write files.
  --no-extract        Skip the client data extraction step.
  --no-build          Skip CMake configure/build.
  --no-db             Skip database prep, logon rows, and first account writes.
  --no-start          Do not start realmd/mangosd.
  --no-gates          Skip the self-check gates (the install is then unchecked).
  --force-db          Allow dropping/rebuilding all four target databases when
                      any existing target database is non-empty.
  -h, --help          Show this help.

Windows-style switch names (-CheckOnly, -NoExtract, -NoBuild, -NoDb, -NoStart,
-NoGates, -ForceDb) are also accepted.
USAGE
}

INVOKED_ARGS="$*"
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
        -NoGates|--no-gates|-nogates)
            NO_GATES=1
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
import re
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


def sub(d, name):
    val = d.get(name)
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
build_dir = resolve(text(cfg, "build_dir", ""))
server_dir = resolve(text(cfg, "server_dir", ""))
# data_dir defaults to <server_dir>/data (inside the server folder, as in the original pipeline); a configured value still wins
data_dir = resolve(text(cfg, "data_dir", ""))
if data_dir == "" and server_dir != "":
    data_dir = os.path.join(server_dir, "data")
# data_source: an existing complete data set copied into data_dir, or linked as data_dir (data_source_mode = link)
data_source = resolve(text(cfg, "data_source", ""))
data_source_mode = text(cfg, "data_source_mode", "copy").strip().lower() or "copy"
if data_source_mode not in ("copy", "link"):
    sys.stderr.write("data_source_mode must be 'copy' or 'link' (got '%s').\n" % data_source_mode)
    sys.exit(2)
if data_source != "":
    a = data_source.rstrip("/")
    b = data_dir.rstrip("/")
    if a == b or a.startswith(b + "/") or b.startswith(a + "/"):
        sys.stderr.write("data_source and data_dir must be different folders, neither inside the other: %s / %s\n" % (data_source, data_dir))
        sys.exit(2)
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

# selection is optional and defaults to "all" (the v2 contract)
selection = text(cfg, "selection", "all").strip()

modules_cfg = obj("modules")
off_raw = modules_cfg.get("off")
off_list = []
if off_raw is not None:
    if isinstance(off_raw, str):
        off_raw = [off_raw]
    if not isinstance(off_raw, list):
        sys.stderr.write("ERROR: config.modules.off must be a list of module folder names\n")
        sys.exit(1)
    for entry in off_raw:
        name = str(entry).strip()
        if name == "":
            continue
        if not re.match(r"^[A-Za-z0-9_.-]+$", name):
            sys.stderr.write("ERROR: modules.off entry is not a module folder name: '%s'\n" % name)
            sys.exit(1)
        if name not in off_list:
            off_list.append(name)

world = sub(database, "world")
pipeline = sub(world, "pipeline")
dump = sub(world, "dump")
gates = obj("gates")
db_name_default = text(database, "prefix", "").strip()
work_prefix = text(pipeline, "work_prefix", "").strip()
if work_prefix == "":
    work_prefix = "mcmwork_" + db_name_default
safe_raw = pipeline.get("safe_db_prefixes") if isinstance(pipeline, dict) else None
if safe_raw is None:
    safe_raw = ["mcmwork_"]
if not isinstance(safe_raw, list):
    sys.stderr.write("ERROR: database.world.pipeline.safe_db_prefixes must be an array of strings\n")
    sys.exit(1)
safe_prefixes = []
for item in safe_raw + [db_name_default + "_"]:
    item = str(item).strip()
    if not re.match(r"^[A-Za-z0-9_]+_$", item):
        sys.stderr.write("ERROR: database.world.pipeline.safe_db_prefixes entries must match ^[A-Za-z0-9_]+_$ (got '%s')\n" % item)
        sys.exit(1)
    if item not in safe_prefixes:
        safe_prefixes.append(item)
bots = text(cfg, "bots", "off").strip() or "off"
extract_enabled = boolean(extract, "enabled", True)
if data_source:
    # An extracted data set replaces the extraction: its client archives are neither needed nor checked.
    extract_enabled = False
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
    "CFG_DATA_SOURCE": data_source,
    "CFG_DATA_SOURCE_MODE": data_source_mode,
    "CFG_BUILD_DIR": build_dir,
    "CFG_SERVER_DIR": server_dir,
    "CFG_SELECTION": selection,
    "CFG_MODULES_OFF": "\n".join(off_list),
    "CFG_WORLD_SOURCE": text(world, "source", "dump").strip(),
    "CFG_MODULE_SQL": 1 if boolean(world, "module_sql", True) else 0,
    "CFG_PIPE_SOURCE_DB": text(pipeline, "source_db", "tw_world_src").strip(),
    "CFG_PIPE_LIVE_DB": text(pipeline, "live_db", "").strip(),
    "CFG_PIPE_SQL_DIR": resolve(text(pipeline, "tortoise_sql_dir", "")),
    "CFG_PIPE_SOURCE_DUMP": resolve(text(pipeline, "source_dump", "")),
    "CFG_PIPE_SOURCE_DUMP_SHA": text(pipeline, "source_dump_sha256", "").strip().upper(),
    "CFG_PIPE_TABLE_LIST": resolve(text(pipeline, "table_list", "")),
    "CFG_PIPE_WORK_PREFIX": work_prefix,
    "CFG_SAFE_DB_PREFIXES": ",".join(safe_prefixes),
    "CFG_PIPE_RUN_DIR": resolve(text(pipeline, "run_dir", "")),
    "CFG_PIPE_KEEP_WORK": 1 if boolean(pipeline, "keep_work_dbs", False) else 0,
    "CFG_PIPE_OVERLAY_98": 1 if boolean(pipeline, "apply_overlay_98", True) else 0,
    "CFG_DUMP_FILE": resolve(text(dump, "file", "")),
    "CFG_DUMP_SHA": text(dump, "sha256", "").strip().upper(),
    "CFG_DUMP_URL": text(dump, "url", "").strip(),
    "CFG_GATES_ENABLED": 1 if boolean(gates, "enabled", True) else 0,
    "CFG_GATE_BOOT": 1 if boolean(gates, "boot_gate", True) else 0,
    "CFG_GATE_CARRY": 1 if boolean(gates, "carry_src", True) else 0,
    "CFG_GATE_BG": 1 if boolean(gates, "bg_safe_locs", True) else 0,
    "CFG_GATE_AT": 1 if boolean(gates, "areatrigger_scripts_bound", True) else 0,
    "CFG_GATE_CONF": 1 if boolean(gates, "conf_lab_keys", True) else 0,
    "CFG_GATE_HEALTH": 1 if boolean(gates, "health_exact", True) else 0,
    "CFG_GATE_GSAI": 1 if boolean(gates, "generic_spell_ai", True) else 0,
    "CFG_GATE_FER": 1 if boolean(gates, "flags_extra_remap", True) else 0,
    "CFG_GATE_ANB": 1 if boolean(gates, "ai_name_blank", True) else 0,
    "CFG_GATE_LIVE": 1 if boolean(gates, "live_overlay", True) else 0,
    "CFG_GATE_BOOT_MAX_ERRORS": integer(gates, "boot_max_errors", 0),
    "CFG_GATE_BOOT_MAX_WARNINGS": integer(gates, "boot_max_warnings", 0),
    "CFG_GATE_BOOT_WAIT": integer(gates, "boot_wait", 300),
    "CFG_GATE_CARRY_SOURCE_DB": text(gates, "carry_source_db", "").strip(),
    "CFG_GATE_FER_SOURCE_DB": (text(gates, "flags_extra_source_db", "").strip() or text(gates, "carry_source_db", "").strip()),
    "CFG_BOTS": bots,
    "CFG_BOTS_DIR": bots_dir,
    "CFG_EXTRACT_ENABLED": 1 if extract_enabled else 0,
    "CFG_EXTRACT_THREADS": integer(extract, "threads", 4),
    "CFG_EXTRACT_FLAGS": text(extract, "flags", "-f 1 -h 1"),
    "CFG_EXTRACT_EXTRACTOR_DIR": extractor_dir,
    "CFG_DB_HOST": text(database, "host", "127.0.0.1").strip() or "127.0.0.1",
    "CFG_DB_PORT": integer(database, "port", 3306),
    "CFG_DB_USER": text(database, "user", ""),
    # the file value wins when it is non-empty, else the environment variable MCM_DB_PASSWORD (never printed)
    "CFG_DB_PASSWORD": text(database, "password", "") or os.environ.get("MCM_DB_PASSWORD", ""),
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
OFF_MODULES=()
DISCOVERED_MODULES=()
SELECTED_MODULES=()
MODULES_DEFERRED=0
ROWS_SELECTED=0
DB_NAMES=()
GATES_ON=0
PIPE_SOURCE_MODE="db"
PIPE_SOURCE_DB=""
PIPE_SOURCE_DUMP=""
PIPE_BUILD_SOURCE=0
RUN_DIR=""
GATE_NAMES=()
GATE_STATUSES=()
GATE_DETAILS=()
GATE_LOGS=()
DBTOOL_RC=0
DBTOOL_SKIPPED=0
DBTOOL_OUT=""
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
    case "$CFG_SELECTION" in
        all|mcm|rows|cpp|both)
            ;;
        *)
            die "Invalid selection '$CFG_SELECTION'. Expected one of exactly: all (default), mcm, rows, cpp, both."
            ;;
    esac
    OFF_MODULES=()
    if [[ -n "$CFG_MODULES_OFF" ]]; then
        mapfile -t OFF_MODULES <<<"$CFG_MODULES_OFF"
    fi
    if (( ${#OFF_MODULES[@]} > 0 )) && [[ "$CFG_SELECTION" != "all" ]]; then
        die "modules.off is used only by selection 'all' (selection is '$CFG_SELECTION'); empty it or use selection 'all'."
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
    DB_NAMES=("$DB_WORLD" "$DB_CHARACTERS" "$DB_LOGON" "$DB_LOGS")

    # database.world: where the world content comes from (docs/INSTALLER-V2.md)
    case "$CFG_WORLD_SOURCE" in
        pipeline|dump|stock)
            ;;
        *)
            die "database.world.source must be dump (default), stock or pipeline (got '$CFG_WORLD_SOURCE')."
            ;;
    esac
    local safe_ok=0 safe_p
    IFS=',' read -r -a safe_list <<< "$CFG_SAFE_DB_PREFIXES"
    for safe_p in "${safe_list[@]}"; do
        if [[ -n "$safe_p" && "$CFG_PIPE_WORK_PREFIX" == "$safe_p"* && ${#CFG_PIPE_WORK_PREFIX} -gt ${#safe_p} && "$CFG_PIPE_WORK_PREFIX" =~ ^[A-Za-z0-9_]+$ ]]; then
            safe_ok=1
        fi
    done
    if [[ $safe_ok -ne 1 ]]; then
        die "database.world.pipeline.work_prefix must start with one of the safe prefixes ($CFG_SAFE_DB_PREFIXES) and match ^[A-Za-z0-9_]+\$ (convert_run.py accepts only such target names); got '$CFG_PIPE_WORK_PREFIX'."
    fi
    local name_check target
    for name_check in "$CFG_PIPE_SOURCE_DB" "$CFG_PIPE_LIVE_DB"; do
        if [[ -n "$name_check" && ! "$name_check" =~ ^[A-Za-z0-9_]+$ ]]; then
            die "database.world.pipeline database names must match ^[A-Za-z0-9_]+\$ (got '$name_check')."
        fi
        # the target databases are dropped and rebuilt: a source read from one of them would be destroyed first
        for target in "${DB_NAMES[@]}"; do
            if [[ -n "$name_check" && "$name_check" == "$target" ]]; then
                die "database.world.pipeline source_db/live_db '$name_check' is one of the target databases ($(join_by ', ' "${DB_NAMES[@]}")); pick another database.prefix or source."
            fi
        done
    done
    if [[ "$CFG_GATE_BOOT_MAX_ERRORS" =~ ^-[0-9]+$ ]]; then
        die "gates.boot_max_errors must be 0 or more (got $CFG_GATE_BOOT_MAX_ERRORS); report-only (-1) is for boot_gate.py run by hand, an install must not pass a boot with unexplained errors."
    fi
    if [[ ! "$CFG_GATE_BOOT_MAX_ERRORS" =~ ^[0-9]+$ ]]; then
        die "gates.boot_max_errors must be an integer (got '$CFG_GATE_BOOT_MAX_ERRORS')"
    fi
    if [[ "$CFG_GATE_BOOT_MAX_WARNINGS" =~ ^-[0-9]+$ ]]; then
        die "gates.boot_max_warnings must be 0 or more (got $CFG_GATE_BOOT_MAX_WARNINGS); report-only (-1) is for boot_gate.py run by hand, an install must not pass a boot with unexplained warnings."
    fi
    if [[ ! "$CFG_GATE_BOOT_MAX_WARNINGS" =~ ^[0-9]+$ ]]; then
        die "gates.boot_max_warnings must be an integer (got '$CFG_GATE_BOOT_MAX_WARNINGS')"
    fi
    if [[ ! "$CFG_GATE_BOOT_WAIT" =~ ^[0-9]+$ ]]; then
        die "gates.boot_wait must be a non-negative integer (got '$CFG_GATE_BOOT_WAIT')"
    fi
    GATES_ON=0
    if [[ "$CFG_GATES_ENABLED" == "1" && "$NO_GATES" == "0" ]]; then
        GATES_ON=1
    fi
}

join_by() {
    local sep="$1"
    shift
    local out="" first=1 item
    for item in "$@"; do
        if (( first )); then
            out="$item"
            first=0
        else
            out="$out$sep$item"
        fi
    done
    printf '%s' "$out"
}

in_list() {
    # exact, case-sensitive membership: in_list needle item...
    local needle="$1" item
    shift
    for item in "$@"; do
        if [[ "$item" == "$needle" ]]; then
            return 0
        fi
    done
    return 1
}

# module_cache_var / module_target_for set a global (no subshell: 150 modules would fork 150 times)
MODULE_VAR=""
MODULE_TARGET=""
module_cache_var() {
    # same rule as ModuleNameToVariable in cmake/ConfigureModules.cmake: MODULE_ + upper case, non-alphanumerics -> _
    local name="MODULE_$1"
    name="${name^^}"
    MODULE_VAR="${name//[^A-Z0-9_]/_}"
}

discover_modules() {
    # Every folder under modules/ with a src/ folder is a module (the CMake discovery rule). The bots checkout
    # (modules/TortoiseBots) is driven by the bots setting, never by the module selection.
    DISCOVERED_MODULES=()
    local modules_dir="$CFG_SOURCE_DIR/modules"
    if [[ ! -d "$modules_dir" ]]; then
        return 0
    fi
    local dir name
    local found=()
    for dir in "$modules_dir"/*/; do
        [[ -d "$dir" ]] || continue
        name="${dir%/}"
        name="${name##*/}"
        if [[ "${name,,}" == "tortoisebots" ]]; then
            continue
        fi
        if [[ -d "${dir}src" ]]; then
            found+=("$name")
        fi
    done
    if (( ${#found[@]} > 0 )); then
        mapfile -t DISCOVERED_MODULES < <(printf '%s\n' "${found[@]}" | LC_ALL=C sort)
    fi
}

resolve_module_selection() {
    # Fills DISCOVERED_MODULES / SELECTED_MODULES / ROWS_SELECTED / MODULES_DEFERRED once the source tree exists.
    SELECTED_MODULES=()
    DISCOVERED_MODULES=()
    MODULES_DEFERRED=0
    local name
    case "$CFG_SELECTION" in
        all)
            if [[ ! -d "$CFG_SOURCE_DIR/modules" ]]; then
                if [[ -z "$CFG_SOURCE_URL" ]]; then
                    die "Selection 'all' needs the core source modules/ folder: $CFG_SOURCE_DIR/modules"
                fi
                MODULES_DEFERRED=1
            else
                discover_modules
                if (( ${#DISCOVERED_MODULES[@]} == 0 )); then
                    die "Selection 'all' found no module folder with src/ under $CFG_SOURCE_DIR/modules."
                fi
                local unknown=()
                if (( ${#OFF_MODULES[@]} > 0 )); then
                    for name in "${OFF_MODULES[@]}"; do
                        if ! in_list "$name" "${DISCOVERED_MODULES[@]}"; then
                            unknown+=("$name")
                        fi
                    done
                fi
                if (( ${#unknown[@]} > 0 )); then
                    die "modules.off names module(s) that do not exist under modules/ (case-sensitive): $(join_by ', ' "${unknown[@]}")"
                fi
                for name in "${DISCOVERED_MODULES[@]}"; do
                    if (( ${#OFF_MODULES[@]} > 0 )) && in_list "$name" "${OFF_MODULES[@]}"; then
                        continue
                    fi
                    SELECTED_MODULES+=("$name")
                done
            fi
            ;;
        rows)
            SELECTED_MODULES+=("mod-tortoise-db-scripts" "mod-world-safe-locs")
            ;;
        cpp)
            if (( ${#CPP_MODULES[@]} > 0 )); then
                SELECTED_MODULES+=("${CPP_MODULES[@]}")
            fi
            ;;
        both)
            SELECTED_MODULES+=("mod-tortoise-db-scripts")
            if (( ${#CPP_MODULES[@]} > 0 )); then
                for name in "${CPP_MODULES[@]}"; do
                    if ! in_list "$name" "${SELECTED_MODULES[@]}"; then
                        SELECTED_MODULES+=("$name")
                    fi
                done
            fi
            ;;
    esac
    ROWS_SELECTED=0
    if (( ${#SELECTED_MODULES[@]} > 0 )) && in_list "mod-tortoise-db-scripts" "${SELECTED_MODULES[@]}"; then
        ROWS_SELECTED=1
    fi
    derive_cmake_flags
}

module_selected() {
    (( ${#SELECTED_MODULES[@]} > 0 )) && in_list "$1" "${SELECTED_MODULES[@]}"
}

derive_cmake_flags() {
    CMAKE_FLAGS=("-DCMAKE_BUILD_TYPE=Release")
    local name mode
    case "$CFG_SELECTION" in
        all)
            # Every discovered module gets an explicit mode, so a reused build folder never keeps a stale
            # per-module cache value; MCM_CPP_COMPILES is switched off because it forces its own list.
            CMAKE_FLAGS+=("-DMODULES=dynamic" "-DMCM_CPP_COMPILES=OFF")
            if (( ${#DISCOVERED_MODULES[@]} > 0 )); then
                for name in "${DISCOVERED_MODULES[@]}"; do
                    mode="dynamic"
                    if (( ${#OFF_MODULES[@]} > 0 )) && in_list "$name" "${OFF_MODULES[@]}"; then
                        mode="disabled"
                    fi
                    module_cache_var "$name"
                    CMAKE_FLAGS+=("-D$MODULE_VAR=$mode")
                done
            fi
            ;;
        mcm)
            CMAKE_FLAGS+=("-DMODULES=disabled")
            ;;
        rows)
            CMAKE_FLAGS+=("-DMODULES=disabled" "-DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic" "-DMODULE_MOD_WORLD_SAFE_LOCS=dynamic")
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
        # A bots checkout that ships its own adapter for this core (compat/mcm) is built with it; the core's own overlay is then not applied.
        if [[ -d "$CFG_BOTS_DIR/compat/mcm" ]]; then
            CMAKE_FLAGS+=("-DTB_CORE=mcm")
        fi
    fi
    if [[ "$CFG_EXTRACT_ENABLED" == "1" ]]; then
        CMAKE_FLAGS+=("-DBUILD_EXTRACTORS=ON")
    fi
}

effective_extractor_dir() {
    if [[ -n "$CFG_EXTRACT_EXTRACTOR_DIR" ]]; then
        printf '%s' "$CFG_EXTRACT_EXTRACTOR_DIR"
    else
        printf '%s' "$CFG_SOURCE_DIR/bin/Release"
    fi
}

pipeline_work_dbs() {
    # sets WORK_SRCLIVE / WORK_VM / WORK_TARGET
    WORK_SRCLIVE="${CFG_PIPE_WORK_PREFIX}_srclive"
    WORK_VM="${CFG_PIPE_WORK_PREFIX}_vm"
    WORK_TARGET="${CFG_PIPE_WORK_PREFIX}_conv"
}

print_preflight_summary() {
    printf '\n'
    printf 'Config:           %s\n' "$CFG_CONFIG_ABS"
    printf 'Testlab root:     %s\n' "$CFG_TESTLAB_ROOT"
    printf 'Selection:        %s\n' "$CFG_SELECTION"
    printf 'Modules:          %d selected, %d off\n' "${#SELECTED_MODULES[@]}" "${#OFF_MODULES[@]}"
    printf 'World source:     %s\n' "$CFG_WORLD_SOURCE"
    if [[ "$CFG_BOTS" == "off" ]]; then
        printf 'Bots:             off\n'
    else
        printf 'Bots:             %s (%s/modules/TortoiseBots -> %s)\n' "$CFG_BOTS" "$CFG_SOURCE_DIR" "$CFG_BOTS_DIR"
    fi
    local generator="$CFG_CMAKE_GENERATOR"
    if [[ -z "$generator" ]]; then
        generator="Unix Makefiles"
    fi
    printf 'CMake generator:  %s\n' "$generator"
    printf 'CMake flags:      %s\n' "$(cmake_flag_summary)"
    printf 'Source dir:       %s\n' "$CFG_SOURCE_DIR"
    printf 'DB repo dir:      %s\n' "$CFG_DB_DIR"
    printf 'Build dir:        %s\n' "$CFG_BUILD_DIR"
    printf 'Data dir:         %s\n' "$CFG_DATA_DIR"
    if [[ -n "$CFG_DATA_SOURCE" ]]; then
        printf 'Data source:      %s (%s)\n' "$CFG_DATA_SOURCE" "$CFG_DATA_SOURCE_MODE"
    fi
    printf 'Server dir:       %s\n' "$CFG_SERVER_DIR"
    if [[ "$CFG_EXTRACT_ENABLED" == "1" ]]; then
        printf 'Client dir:       %s\n' "$CFG_CLIENT_DIR"
        printf 'Extractor dir:    %s\n' "$(effective_extractor_dir)"
    else
        printf 'Extraction:       disabled (existing data layout verified)\n'
    fi
    printf 'Database:         %s:%s user=%s prefix=%s\n' "$CFG_DB_HOST" "$CFG_DB_PORT" "$CFG_DB_USER" "$CFG_DB_PREFIX"
    printf 'Databases:        %s\n' "$(join_by ', ' "${DB_NAMES[@]}")"
    printf 'Ports:            world=%s realm=%s soap=%s\n' "$CFG_PORT_WORLD" "$CFG_PORT_REALM" "$CFG_PORT_SOAP"
    printf 'Realm name:       %s\n' "$CFG_REALM_NAME"
    if [[ -z "$CFG_FIRST_ACCOUNT_USERNAME" ]]; then
        printf 'First account:    skipped (username empty)\n'
    else
        printf 'First account:    %s gmlevel=%s\n' "$CFG_FIRST_ACCOUNT_USERNAME" "$CFG_FIRST_ACCOUNT_GMLEVEL"
    fi
    printf 'Runtime DLLs:     not used on Linux\n'
    print_install_plan
}

print_install_plan() {
    # The dry-run plan: what the install would build, load and write, in order.
    printf '\nInstall plan:\n'
    if [[ "$MODULES_DEFERRED" == "1" ]]; then
        printf 'Modules:          resolved after the clone (selection all, every module except modules.off)\n'
    else
        printf 'Modules on (%d):\n' "${#SELECTED_MODULES[@]}"
        wrap_list "${SELECTED_MODULES[@]}"
    fi
    if (( ${#OFF_MODULES[@]} > 0 )); then
        printf 'Modules off (%d):\n' "${#OFF_MODULES[@]}"
        wrap_list "${OFF_MODULES[@]}"
    fi
    local lines=()
    lines+=("repository: clone or verify $CFG_SOURCE_DIR")
    if [[ "$NO_BUILD" == "1" ]]; then
        lines+=("build: skipped (-NoBuild); existing binaries verified")
    else
        lines+=("build: CMake configure + Release build into $CFG_BUILD_DIR")
    fi
    if [[ "$CFG_EXTRACT_ENABLED" == "1" ]]; then
        lines+=("extraction: client data from $CFG_CLIENT_DIR")
    else
        lines+=("extraction: off; data dir verified")
    fi
    if [[ "$NO_DB" == "1" ]]; then
        lines+=("databases: skipped (-NoDb)")
    else
        if [[ "$CFG_BACKUP_ENABLED" == "1" ]]; then
            lines+=("databases: backup of those that exist of $(join_by ', ' "${DB_NAMES[@]}") into $CFG_BACKUP_DIR")
        fi
        lines+=("databases: stock vmangos base (setup_databases.ps1) + core migrations")
        case "$CFG_WORLD_SOURCE" in
            pipeline)
                pipeline_work_dbs
                if [[ "$PIPE_SOURCE_MODE" == "build" ]]; then
                    lines+=("world: build Tortoise source $PIPE_SOURCE_DB from $CFG_PIPE_SQL_DIR (build_repo_world.py)")
                elif [[ "$PIPE_SOURCE_MODE" == "dump" ]]; then
                    lines+=("world: import Tortoise source $PIPE_SOURCE_DB from $PIPE_SOURCE_DUMP")
                else
                    lines+=("world: Tortoise source database $PIPE_SOURCE_DB (exists)")
                fi
                lines+=("world: conversion pipeline $PIPE_SOURCE_DB -> work dbs $WORK_SRCLIVE, $WORK_VM, $WORK_TARGET -> ${DB_NAMES[0]}")
                if [[ -z "$CFG_PIPE_LIVE_DB" ]]; then
                    lines+=("world: no live_db; live_overlay check against the staged copy $WORK_SRCLIVE")
                else
                    lines+=("world: live db $CFG_PIPE_LIVE_DB")
                fi
                ;;
            dump)
                if [[ -n "$CFG_DUMP_FILE" ]]; then lines+=("world: import converted dump $CFG_DUMP_FILE"); else lines+=("world: download the converted world dump (dump.url or sql/world-converted.source of the db repository), verify its SHA-256, import it"); fi
                ;;
            stock)
                lines+=("world: stock vmangos world (rows package if mod-tortoise-db-scripts is on)")
                ;;
        esac
        if [[ "$CFG_MODULE_SQL" == "1" ]]; then
            lines+=("module SQL: data/sql of the selected modules")
        else
            lines+=("module SQL: off")
        fi
        if [[ "$CFG_BOTS" != "off" ]]; then
            lines+=("bots SQL: bots module world SQL")
        fi
    fi
    lines+=("server layout: binaries, selected module DLLs + configs, generated configs in $CFG_SERVER_DIR/etc")
    if [[ "$NO_DB" == "1" || "$GATES_ON" == "0" ]]; then
        lines+=("self-check gates: OFF")
    else
        local gate_names=()
        [[ "$CFG_GATE_GSAI" == "1" ]] && gate_names+=("generic_spell_ai")
        [[ "$CFG_GATE_CARRY" == "1" ]] && gate_names+=("carry_src")
        [[ "$CFG_GATE_FER" == "1" ]] && gate_names+=("flags_extra_remap")
        [[ "$CFG_GATE_ANB" == "1" ]] && gate_names+=("ai_name_blank")
        gate_names+=("dead_rows")
        [[ "$CFG_GATE_LIVE" == "1" ]] && gate_names+=("live_overlay")
        gate_names+=("bots_rows_excluded")
        [[ "$CFG_GATE_BG" == "1" ]] && gate_names+=("bg_safe_locs")
        [[ "$CFG_GATE_AT" == "1" ]] && gate_names+=("areatrigger_scripts_bound")
        [[ "$CFG_GATE_CONF" == "1" ]] && gate_names+=("conf_lab_keys")
        [[ "$CFG_GATE_HEALTH" == "1" ]] && gate_names+=("health_exact")
        gate_names+=("runtime_imports_resolve")
        [[ "$CFG_GATE_BOOT" == "1" ]] && gate_names+=("boot_gate")
        lines+=("self-check gates: $(join_by ', ' "${gate_names[@]}") (any FAIL stops before the start)")
    fi
    lines+=("logon rows + first account")
    if [[ "$NO_START" == "1" ]]; then
        lines+=("start: skipped (-NoStart)")
    else
        lines+=("start: realmd + mangosd, boot checks")
    fi
    local step=0 line
    for line in "${lines[@]}"; do
        step=$((step + 1))
        printf '  %2d. %s\n' "$step" "$line"
    done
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
    if [[ -n "$CFG_DATA_SOURCE" ]]; then
        local ds_sub
        if [[ ! -d "$CFG_DATA_SOURCE" ]]; then
            die "data_source not found: $CFG_DATA_SOURCE"
        fi
        for ds_sub in dbc maps vmaps mmaps; do
            if [[ ! -d "$CFG_DATA_SOURCE/$ds_sub" ]]; then
                die "missing $ds_sub under data_source $CFG_DATA_SOURCE"
            fi
        done
        assert_client_data_version "$CFG_DATA_SOURCE"
        note "data_source $CFG_DATA_SOURCE is used as the data set ($CFG_DATA_SOURCE_MODE); client_dir/Data check skipped."
    elif [[ "$CFG_EXTRACT_ENABLED" == "1" ]]; then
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
        note "Note: the vcpkg runtime DLLs are Windows-only and are not staged on Linux; gate runtime_imports_resolve runs ldd on the staged binaries."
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

# --- World-source preflight and database repository tools -------------------------

file_sha256() {
    "$PYTHON_BIN" - "$1" <<'PYSHA'
import hashlib
import sys

digest = hashlib.sha256()
with open(sys.argv[1], "rb") as fh:
    for chunk in iter(lambda: fh.read(1 << 20), b""):
        digest.update(chunk)
sys.stdout.write(digest.hexdigest().upper())
PYSHA
}

gunzip_to() {
    "$PYTHON_BIN" - "$1" "$2" <<'PYGZ'
import gzip
import shutil
import sys

with gzip.open(sys.argv[1], "rb") as src, open(sys.argv[2], "wb") as dst:
    shutil.copyfileobj(src, dst)
PYGZ
}

mysql_value() {
    # mysql_value DB SQL: trimmed stdout of one statement, die on failure
    local db="$1" sql="$2" out
    if ! out="$(mysql_run "$db" -N -B -e "$sql" 2>&1)"; then
        printf '%s\n' "$out" | redact_stream >&2
        die "SQL failed: ${sql:0:120}"
    fi
    printf '%s' "$out" | tr -d '\r' | sed -e 's/^[[:space:]]*//' -e 's/[[:space:]]*$//'
}

mysql_exec() {
    # mysql_exec DB SQL: run statements, no output wanted
    local db="$1" sql="$2" out
    if ! out="$(mysql_run "$db" -e "$sql" 2>&1)"; then
        printf '%s\n' "$out" | redact_stream >&2
        die "SQL failed: ${sql:0:120}"
    fi
}

mysql_file() {
    # mysql_file DB FILE [extra mysql args]: import one SQL file, die on failure
    local db="$1" file="$2" out
    shift 2
    local tmp rc=0
    tmp="$(mktemp)"
    HB_STDIN="$file" hb_run "$tmp" "mysql $(basename "$file")" probe_stdin mysql_run "$db" "$@" || rc=$?
    out="$(cat "$tmp")"
    rm -f "$tmp"
    if (( rc != 0 )); then
        printf '%s\n' "$out" | redact_stream >&2
        die "SQL import failed (database ${db:-none}): $file"
    fi
}

test_world_preflight() {
    # Validates the world-source inputs before any write.
    if [[ "$NO_DB" == "1" ]]; then
        return 0
    fi
    # A pipeline or dump world is in rows format: only mod-tortoise-db-scripts registers its condition types, target types and script commands.
    if [[ "$CFG_WORLD_SOURCE" == "pipeline" || "$CFG_WORLD_SOURCE" == "dump" ]]; then
        local rows_module_off=0
        if [[ "$CFG_SELECTION" == "cpp" || "$CFG_SELECTION" == "mcm" ]]; then
            rows_module_off=1
        elif [[ "$CFG_SELECTION" == "all" ]] && (( ${#OFF_MODULES[@]} > 0 )) && in_list "mod-tortoise-db-scripts" "${OFF_MODULES[@]}"; then
            rows_module_off=1
        fi
        if (( rows_module_off == 1 )); then
            die "The rows package needs mod-tortoise-db-scripts (it registers the condition types, target types and script commands the package uses). Use selection all, rows or both without modules.off for it, or world source stock for a world without the rows package."
        fi
    fi
    PIPE_SOURCE_MODE="db"
    PIPE_SOURCE_DB="$CFG_PIPE_SOURCE_DB"
    PIPE_SOURCE_DUMP="$CFG_PIPE_SOURCE_DUMP"
    PIPE_BUILD_SOURCE=0
    case "$CFG_WORLD_SOURCE" in
        pipeline)
            # Source order: an existing source_db; else tortoise_sql_dir (build it); else source_dump, or the db
            # repository's published dumps/tw_world_src dump (import it). Built or imported sources are work DBs.
            if ! db_exists "$PIPE_SOURCE_DB"; then
                local has_sql_dir=0 has_dump=0
                [[ -n "$CFG_PIPE_SQL_DIR" ]] && has_sql_dir=1
                [[ -n "$PIPE_SOURCE_DUMP" ]] && has_dump=1
                if (( has_sql_dir && has_dump )); then
                    die "database.world.pipeline: set tortoise_sql_dir or source_dump, not both (the source database does not exist, so one of them builds it)."
                fi
                if (( has_sql_dir )); then
                    local base_count
                    base_count="$(find "$CFG_PIPE_SQL_DIR/base" -maxdepth 1 -type f -name 'tw_world_*.sql' 2>/dev/null | wc -l | tr -d '[:space:]')"
                    if [[ "${base_count:-0}" == "0" ]]; then
                        die "database.world.pipeline.tortoise_sql_dir has no base/tw_world_*.sql files: $CFG_PIPE_SQL_DIR"
                    fi
                    if [[ ! -d "$CFG_PIPE_SQL_DIR/database_updates/world" ]]; then
                        die "database.world.pipeline.tortoise_sql_dir has no database_updates/world folder: $CFG_PIPE_SQL_DIR"
                    fi
                    PIPE_SOURCE_MODE="build"
                elif (( has_dump )); then
                    if [[ ! -f "$PIPE_SOURCE_DUMP" && -d "$CFG_DB_DIR" ]]; then
                        die "database.world.pipeline.source_dump not found: $PIPE_SOURCE_DUMP"
                    fi
                    if [[ ! "$PIPE_SOURCE_DUMP" =~ \.sql(\.gz)?$ ]]; then
                        die "database.world.pipeline.source_dump must be a .sql or .sql.gz file: $PIPE_SOURCE_DUMP"
                    fi
                    if [[ -n "$CFG_PIPE_SOURCE_DUMP_SHA" && ! "$CFG_PIPE_SOURCE_DUMP_SHA" =~ ^[0-9A-F]{64}$ ]]; then
                        die "database.world.pipeline.source_dump_sha256 must be 64 hex characters (or empty)."
                    fi
                    PIPE_SOURCE_MODE="dump"
                else
                    die "Pipeline world source: source database '$PIPE_SOURCE_DB' does not exist on $CFG_DB_HOST:$CFG_DB_PORT, and there is no source to make it: set database.world.pipeline.source_dump (a dump of your own Tortoise source database), tortoise_sql_dir (the Tortoise repository's sql/ folder) or an existing source_db. The pipeline route is the own-source mode; the public default is database.world.source=dump."
                fi
                PIPE_BUILD_SOURCE=1
                PIPE_SOURCE_DB="${CFG_PIPE_WORK_PREFIX}_src"
            fi
            if [[ -n "$CFG_PIPE_LIVE_DB" ]] && ! db_exists "$CFG_PIPE_LIVE_DB"; then
                die "database.world.pipeline.live_db '$CFG_PIPE_LIVE_DB' does not exist on the database server (leave it empty to skip the live checks)."
            fi
            if [[ -n "$CFG_PIPE_TABLE_LIST" && ! -f "$CFG_PIPE_TABLE_LIST" ]]; then
                die "database.world.pipeline.table_list not found: $CFG_PIPE_TABLE_LIST"
            fi
            local db_name
            for db_name in "${DB_NAMES[@]}"; do
                if [[ "$db_name" == "${CFG_PIPE_WORK_PREFIX}_"* ]]; then
                    die "database.world.pipeline.work_prefix '$CFG_PIPE_WORK_PREFIX' overlaps the target database '$db_name'; pick another work_prefix."
                fi
            done
            ;;
        dump)
            if [[ -z "$CFG_DUMP_FILE" ]]; then
                # No file: the asset is downloaded (dump.url + dump.sha256, else the db repository's sql/world-converted.source).
                if [[ -z "$CFG_DUMP_URL" && ! -f "$CFG_DB_DIR/sql/world-converted.source" ]] && ! [[ ! -d "$CFG_DB_DIR" && -n "$CFG_DB_URL" ]]; then
                    die "database.world.source is dump: set database.world.dump.file (a local converted world dump) or dump.url + dump.sha256, or provide $CFG_DB_DIR/sql/world-converted.source."
                fi
            else
                if [[ ! -f "$CFG_DUMP_FILE" ]]; then
                    die "World dump not found: $CFG_DUMP_FILE"
                fi
                if [[ ! "$CFG_DUMP_FILE" =~ \.sql(\.gz)?$ ]]; then
                    die "World dump must be a .sql or .sql.gz file: $CFG_DUMP_FILE"
                fi
            fi
            if [[ -n "$CFG_DUMP_SHA" && ! "$CFG_DUMP_SHA" =~ ^[0-9A-F]{64}$ ]]; then
                die "database.world.dump.sha256 must be 64 hex characters (or empty)."
            fi
            ;;
        stock)
            ;;
    esac
    if [[ -n "$CFG_GATE_FER_SOURCE_DB" && "$CFG_WORLD_SOURCE" == "dump" ]] && ! db_exists "$CFG_GATE_FER_SOURCE_DB"; then
        die "gates.flags_extra_source_db '$CFG_GATE_FER_SOURCE_DB' does not exist on the database server."
    fi
    if [[ "$GATES_ON" == "1" && -n "$CFG_GATE_CARRY_SOURCE_DB" ]] && ! db_exists "$CFG_GATE_CARRY_SOURCE_DB"; then
        die "gates.carry_source_db '$CFG_GATE_CARRY_SOURCE_DB' does not exist on the database server."
    fi
}

test_db_tools_present() {
    # The pipeline steps and the gates run the database repository's tools/db scripts.
    if [[ "$NO_DB" == "1" ]]; then
        return 0
    fi
    local tools_dir="$CFG_DB_DIR/tools/db"
    local needed=() missing=() name path
    if [[ "$CFG_WORLD_SOURCE" == "pipeline" ]]; then
        needed+=(live_overlay.py convert_c0.py widen_to_source.py convert_run.py carry_src.py generic_spell_ai.py flags_extra_remap.py ai_name_blank.py health_multiplier.py dead_rows.py)
    fi
    if [[ "$GATES_ON" == "1" ]]; then
        local gate_tools=(bg_safe_locs.py areatrigger_scripts_bound.py boot_gate.py ai_name_blank.py dead_rows.py)
        if [[ "$CFG_WORLD_SOURCE" == "pipeline" ]]; then gate_tools+=(carry_src.py generic_spell_ai.py flags_extra_remap.py); fi
        for name in "${gate_tools[@]}"; do
            if (( ${#needed[@]} == 0 )) || ! in_list "$name" "${needed[@]}"; then
                needed+=("$name")
            fi
        done
    fi
    if (( ${#needed[@]} > 0 )); then
        for name in "${needed[@]}"; do
            if [[ ! -f "$tools_dir/$name" ]]; then
                missing+=("$name")
            fi
        done
    fi
    if [[ "$CFG_WORLD_SOURCE" == "pipeline" ]]; then
        path="$CFG_DB_DIR/sql/overlay/90_repo_newer_values.sql"
        [[ -f "$path" ]] || missing+=("$path")
        if [[ "$PIPE_SOURCE_MODE" == "build" ]]; then
            for path in "$tools_dir/build_repo_world.py" "$CFG_DB_DIR/sql/tortoise_source/client_dbc_tables.sql"; do
                [[ -f "$path" ]] || missing+=("$path")
            done
        fi
        if [[ "$PIPE_SOURCE_MODE" == "dump" && ! -f "$PIPE_SOURCE_DUMP" ]]; then
            missing+=("$PIPE_SOURCE_DUMP")
        fi
    fi
    if [[ ! -f "$SCRIPT_DIR/dbtool_shim.py" ]]; then
        missing+=("$SCRIPT_DIR/dbtool_shim.py")
    fi
    if (( ${#missing[@]} > 0 )); then
        die "Database repository tools missing in $tools_dir: $(join_by ', ' "${missing[@]}")"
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
    name="mod_$name"
    name="${name,,}"
    MODULE_TARGET="${name//[^a-z0-9_]/_}"
}

compute_build_targets() {
    BUILD_TARGETS=(mangosd realmd)
    local name target
    if (( ${#SELECTED_MODULES[@]} > 0 )); then
        for name in "${SELECTED_MODULES[@]}"; do
            module_target_for "$name"
            target="$MODULE_TARGET"
            if ! in_list "$target" "${BUILD_TARGETS[@]}"; then
                BUILD_TARGETS+=("$target")
            fi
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
        step_skipped "08: Compilation and Build" "--no-build"
        return 0
    fi
    step_header "08: Compilation and Build"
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
    if ! cmd_logged cmake -S "$CFG_SOURCE_DIR" -B "$CFG_BUILD_DIR" -G "$generator" "${CMAKE_FLAGS[@]}"; then
        die "CMake configure failed"
    fi
    compute_build_targets
    local build_list=("${BUILD_TARGETS[@]}")
    if [[ "$CFG_SELECTION" == "all" ]]; then
        # The whole configured tree (every enabled module, extractors when on); the per-target list is
        # still used below to verify the outputs.
        if [[ "$generator" == "Visual Studio"* ]]; then
            build_list=(ALL_BUILD)
        else
            build_list=(all)
        fi
    fi
    # A bare --parallel is an unlimited -j under GNU make: 150 modules start hundreds of compilers and the
    # box runs out of memory. Default: min(cores, MemAvailable in GiB / 2), at least 1; MCM_BUILD_JOBS overrides.
    local build_jobs="${MCM_BUILD_JOBS:-}"
    if [[ ! "$build_jobs" =~ ^[1-9][0-9]*$ ]]; then
        local cores mem_gib
        cores="$(nproc 2>/dev/null || echo 4)"
        [[ "$cores" =~ ^[1-9][0-9]*$ ]] || cores=4
        mem_gib="$(awk '/^MemAvailable:/ {print int($2 / 1048576 / 2)}' /proc/meminfo 2>/dev/null)"
        [[ "$mem_gib" =~ ^[0-9]+$ ]] || mem_gib="$cores"
        build_jobs=$(( mem_gib < cores ? mem_gib : cores ))
        (( build_jobs < 1 )) && build_jobs=1
    fi
    note "Building targets: ${build_list[*]} (parallel jobs: $build_jobs)"
    CMD_PROBE=probe_build
    if ! cmd_logged cmake --build "$CFG_BUILD_DIR" --config Release --parallel "$build_jobs" --target "${build_list[@]}"; then
        CMD_PROBE=""
        die "CMake build failed"
    fi
    CMD_PROBE=""
    local path
    if ! path="$(find_binary mangosd)"; then
        die "Build completed but mangosd binary was not found under $CFG_SOURCE_DIR/bin or $CFG_BUILD_DIR"
    fi
    if ! path="$(find_binary realmd)"; then
        die "Build completed but realmd binary was not found under $CFG_SOURCE_DIR/bin or $CFG_BUILD_DIR"
    fi
    ok "Build outputs verified: mangosd and realmd"
    local missing_libs=() module_name
    if (( ${#SELECTED_MODULES[@]} > 0 )); then
        for module_name in "${SELECTED_MODULES[@]}"; do
            if ! find_module_library "$module_name" >/dev/null; then
                missing_libs+=("$module_name")
            fi
        done
    fi
    if (( ${#missing_libs[@]} > 0 )); then
        die "Build did not produce the library of ${#missing_libs[@]} selected module(s): $(join_by ', ' "${missing_libs[@]}")"
    fi
    note "Module libraries present: ${#SELECTED_MODULES[@]} of ${#SELECTED_MODULES[@]} selected."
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

# Removes ONLY the link itself (unlink of a symlink never follows it). Refuses anything that is not a symlink.
# Every removal of data_dir goes through here; the installer has no recursive delete of data_dir or data_source.
remove_link_only() {
    local path="$1"
    if [[ ! -L "$path" ]]; then
        die "Refusing to remove $path: it is not a link."
    fi
    rm -f -- "$path"
}

# Client-data VERSION gate (data_version_check.py): the counts cannot tell data made by other extractors; this reads the headers of a
# sample of files (map tag z1.4, vmap magic VMAP_7.0, mmap generator 6). Dies with the first wrong file named.
assert_client_data_version() {
    local path="$1" out
    if ! out="$("${PYTHON_BIN:-python3}" "$SCRIPT_DIR/data_version_check.py" "$path" 2>&1)"; then
        die "$out"
    fi
    ok "$out"
}

data_counts_exact_at() {
    local base="$1"
    [[ "$(count_files "$base/dbc")" == "158" && "$(count_files "$base/maps")" == "2805" && "$(count_files "$base/vmaps")" == "6940" && "$(count_files "$base/mmaps")" == "2029" ]]
}

install_data_from_source() {
    local src="$CFG_DATA_SOURCE" dst="$CFG_DATA_DIR" entry name n=0 total
    sub "data_source: $src (mode $CFG_DATA_SOURCE_MODE) -> data_dir $dst"
    if ! data_counts_exact_at "$src"; then
        die "data_source is not a complete data set (expected dbc=158 maps=2805 vmaps=6940 mmaps=2029): $src"
    fi
    assert_client_data_version "$src"
    if [[ -e "$dst" ]] && data_counts_exact_at "$dst"; then
        ok "data_dir already has the expected counts (dbc=158 maps=2805 vmaps=6940 mmaps=2029); nothing to copy or link."
        return 0
    fi
    if [[ "$CFG_DATA_SOURCE_MODE" == "link" ]]; then
        if [[ -L "$dst" ]]; then
            remove_link_only "$dst"
        elif [[ -e "$dst" ]]; then
            if [[ -n "$(ls -A -- "$dst" 2>/dev/null)" ]]; then
                die "data_dir $dst exists with files and is not a link; refusing to replace it by a link to data_source (move it away first)."
            fi
            rmdir -- "$dst"
        fi
        mkdir -p -- "$(dirname -- "$dst")"
        ln -s -- "$src" "$dst" || die "Failed to link $dst -> $src"
        ok "data_dir is a symlink to $src (the source is used in place; the 5875 layout folder is added inside it)."
        return 0
    fi
    # copy: never copy through a link left by an earlier link run (that would write into data_source)
    if [[ -L "$dst" ]]; then
        remove_link_only "$dst"
    fi
    mkdir -p -- "$dst"
    total="$(find "$src" -mindepth 1 -maxdepth 1 ! -type l | wc -l | tr -d '[:space:]')"
    while IFS= read -r entry; do
        name="$(basename -- "$entry")"
        n=$((n + 1))
        sub "copying $name ($n/$total) ..."
        cp -r -- "$entry" "$dst/" || die "Copy of $entry failed"
    done < <(find "$src" -mindepth 1 -maxdepth 1 ! -type l | sort)
    if ! data_counts_exact_at "$dst"; then
        die "The copy in $dst does not have the expected counts (dbc=158 maps=2805 vmaps=6940 mmaps=2029)."
    fi
    ok "Copied the data set into $dst."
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
    if [[ -n "$CFG_DATA_SOURCE" ]]; then
        step_header "08a: Client Data Extraction"
        sub "extraction is not run: a data_source is configured"
        install_data_from_source
        ensure_data_layout
        return 0
    fi
    if [[ "$CFG_EXTRACT_ENABLED" != "1" ]]; then
        step_skipped "08a: Client Data Extraction" "extract.enabled=false, the existing data layout is verified"
        if [[ -d "$CFG_DATA_DIR" ]]; then assert_client_data_version "$CFG_DATA_DIR"; fi
        return 0
    fi
    if [[ "$NO_EXTRACT" == "1" ]]; then
        step_skipped "08a: Client Data Extraction" "--no-extract"
        if [[ -d "$CFG_DATA_DIR" ]]; then
            assert_client_data_version "$CFG_DATA_DIR"
            ensure_data_layout
            note "Verified 5875 data layout under $CFG_DATA_DIR."
        fi
        return 0
    fi
    step_header "08a: Client Data Extraction"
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
        CMD_PROBE=probe_extract CMD_SHOW_OUTPUT=1
        if ! cmd_logged pwsh -NoLogo -NoProfile -NonInteractive \
            -File "$CFG_SOURCE_DIR/tools/extract_all.ps1" \
            -ClientDir "$CFG_CLIENT_DIR" \
            -OutputDir "$CFG_DATA_DIR" \
            -Flags "$CFG_EXTRACT_FLAGS" \
            -Threads "$CFG_EXTRACT_THREADS" \
            -ExtractorDir "$extractor_dir"; then
            CMD_PROBE="" CMD_SHOW_OUTPUT=0
            die "Extraction failed"
        fi
        CMD_PROBE="" CMD_SHOW_OUTPUT=0
    fi
    assert_client_data_version "$CFG_DATA_DIR"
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
    # the package content lives in the database repository (db_repo.dir)
    local package_dir="$CFG_DB_DIR/sql/rows_package"
    if [[ ! -d "$package_dir" ]]; then
        die "Rows package content not found: $package_dir (set db_repo.dir to a checkout that has sql/rows_package)"
    fi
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
        --package-dir "$package_dir" \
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
    expected_file="$package_dir/EXPECTED.txt"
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
    # world -> $DB_WORLD, characters -> $DB_CHARACTERS: same id order, same recorded-id check.
    local pair suffix db applied_ids f base ts
    for pair in "world:$DB_WORLD" "characters:$DB_CHARACTERS"; do
        suffix="${pair%%:*}"
        db="${pair#*:}"
        if ! applied_ids="$(mysql_run "$db" -N -B -e "SELECT id FROM \`migrations\`" 2>/dev/null)"; then
            die "Failed checking core migrations in $db"
        fi
        for f in "$dir"/*_"$suffix".sql; do
            [[ -f "$f" ]] || continue
            base="$(basename "$f")"
            ts="${base%%_*}"
            [[ "$ts" =~ ^[0-9]{14}$ ]] || continue
            if printf '%s\n' "$applied_ids" | grep -qx "$ts"; then
                continue
            fi
            note "Applying core migration $base to $db..."
            if ! mysql_run "$db" < "$f"; then
                die "Failed applying core migration $base to $db"
            fi
            if [[ "$(mysql_value "$db" "SELECT COUNT(*) FROM \`migrations\` WHERE id='$ts'")" == "0" ]]; then
                die "Core migration $base did not record id $ts in the migrations table of $db."
            fi
            applied_ids="$applied_ids"$'\n'"$ts"
        done
    done
}

# --- World content (installer v2, docs/INSTALLER-V2.md): pipeline / dump / stock, module SQL, gates ---

ensure_run_dir() {
    if [[ -z "$RUN_DIR" ]]; then
        RUN_DIR="$CFG_PIPE_RUN_DIR"
        if [[ -z "$RUN_DIR" ]]; then
            RUN_DIR="$CFG_SERVER_DIR/logs/world-${CFG_WORLD_SOURCE}-$(date +%Y%m%d-%H%M%S)"
        fi
    fi
    if ! mkdir -p "$RUN_DIR"; then
        die "Failed to create run directory: $RUN_DIR"
    fi
}

last_line() {
    printf '%s\n' "$1" | tr -d '\r' | grep -v '^[[:space:]]*$' | tail -n 1 | sed -e 's/^[[:space:]]*//' -e 's/[[:space:]]*$//' || true
}

invoke_db_tool() {
    # invoke_db_tool TOOL LOGNAME ALLOW_FAILURE ARGS...: runs tools/db/TOOL through dbtool_shim.py (configured
    # server, password only in the environment). The whole output goes to <run dir>/LOGNAME; the result is left
    # in DBTOOL_RC and DBTOOL_OUT.
    local tool="$1" logname="$2" allow="$3"
    shift 3
    ensure_run_dir
    if [[ ! -f "$CFG_DB_DIR/tools/db/$tool" && "$CFG_WORLD_SOURCE" != "pipeline" ]]; then
        # a tool the public database repository does not carry (private conversion/audit tool): its check belongs to the dump producer
        note "  $tool is not in the database repository (private tool); skipped."
        DBTOOL_RC=0
        DBTOOL_OUT="SKIPPED: $tool is not in the database repository"
        DBTOOL_SKIPPED=1
        return 0
    fi
    DBTOOL_SKIPPED=0
    local log="$RUN_DIR/$logname" rc=0 raw
    note "  $tool $* (log $log)"
    cmd_begin python3
    local tmp
    tmp="$(mktemp)"
    hb_run "$tmp" "$tool" "" bash -c 'cd "$1" && shift && exec env "$@"' _ "$CFG_DB_DIR" \
        DBSHIM_MYSQL="$MYSQL_BIN" DBSHIM_MYSQLDUMP="$MYSQLDUMP_BIN" \
        DBSHIM_HOST="$CFG_DB_HOST" DBSHIM_PORT="$CFG_DB_PORT" DBSHIM_USER="$CFG_DB_USER" \
        DBSHIM_PASSWORD="$CFG_DB_PASSWORD" \
        MCM_MYSQL="$MYSQL_BIN" MCM_MYSQLDUMP="$MYSQLDUMP_BIN" \
        MCM_DB_HOST="$CFG_DB_HOST" MCM_DB_PORT="$CFG_DB_PORT" MCM_DB_USER="$CFG_DB_USER" \
        MCM_DB_PASSWORD="$CFG_DB_PASSWORD" MCM_SAFE_DB_PREFIXES="$CFG_SAFE_DB_PREFIXES" \
        PYTHONIOENCODING=utf-8 \
        "$PYTHON_BIN" "$SCRIPT_DIR/dbtool_shim.py" "$CFG_DB_DIR/tools/db/$tool" "$@" || rc=$?
    raw="$(cat "$tmp")"
    rm -f "$tmp"
    cmd_end
    DBTOOL_OUT="$(printf '%s' "$raw" | redact_stream)"
    printf '%s\n' "$DBTOOL_OUT" > "$log"
    DBTOOL_RC=$rc
    if (( rc != 0 )) && [[ "$allow" != "1" ]]; then
        die "$tool failed (exit code $rc); log $log"$'\n'"$(printf '%s' "$DBTOOL_OUT" | tail -c 1500)"
    fi
}

gate_module_needs() {
    # gate_module_needs GATE: the module folder whose tables the gate reads (applied only when the module is part of
    # the selection); empty for a gate that reads the base world and always runs.
    case "$1" in
        bg_safe_locs) printf '%s' "mod-world-safe-locs" ;;
        numbering_state) printf '%s' "mod-tortoise-db-scripts" ;;
    esac
}

gate_module_skip() {
    # gate_module_skip GATE: prints the SKIP detail and returns 0 when the gate's module is not in the selection.
    local need
    need="$(gate_module_needs "$1")"
    [[ -n "$need" ]] || return 1
    module_selected "$need" && return 1
    printf 'module %s not in the selection' "$need"
}

add_gate_result() {
    # add_gate_result NAME STATUS DETAIL [LOG]
    GATE_NAMES+=("$1")
    GATE_STATUSES+=("$2")
    GATE_DETAILS+=("$3")
    GATE_LOGS+=("${4:-}")
    printf '  gate %-20s %-4s %s\n' "$1" "$2" "$3"
}

check_runtime_imports_resolve() {
    # Gate runtime_imports_resolve: `ldd` on every staged binary (mangosd, realmd, the extractors next to them) and every
    # module .so; a line containing "not found" is a FAIL naming the binary and the library.
    local problems=() checked=0 bin line target ldd_out
    local log="$RUN_DIR/gate-runtime-imports.log"
    : > "$log"
    if ! command -v ldd >/dev/null 2>&1; then
        add_gate_result "runtime_imports_resolve" "FAIL" "ldd is not installed; cannot check the imported libraries" "$log"
        return
    fi
    local targets=("$CFG_SERVER_DIR/bin/mangosd" "$CFG_SERVER_DIR/bin/realmd")
    for bin in "$CFG_SERVER_DIR"/bin/modules/*.so; do
        [[ -f "$bin" ]] && targets+=("$bin")
    done
    for target in "${targets[@]}"; do
        if [[ ! -f "$target" ]]; then
            problems+=("$(basename "$target") is missing in $(dirname "$target")")
            continue
        fi
        checked=$((checked + 1))
        ldd_out="$(ldd "$target" 2>&1 || true)"
        printf '== %s\n%s\n' "$target" "$ldd_out" >> "$log"
        while IFS= read -r line; do
            if [[ "$line" == *"not found"* ]]; then
                problems+=("$(basename "$target") imports ${line%%=>*}, which is not found")
            fi
        done <<< "$ldd_out"
    done
    # The legacy provider is loaded by name at run time, so ldd cannot list it; `openssl` can say whether it loads.
    if command -v openssl >/dev/null 2>&1; then
        if ! openssl list -providers -provider legacy -provider default >> "$log" 2>&1; then
            problems+=("runtime-loaded OpenSSL provider legacy missing (mangosd needs it for RC4; Debian/Ubuntu: libssl3 ships ossl-modules/legacy.so; check: openssl list -providers -provider legacy -provider default)")
        fi
    fi
    if (( ${#problems[@]} > 0 )); then
        add_gate_result "runtime_imports_resolve" "FAIL" "$(join_by '; ' "${problems[@]}")" "$log"
    else
        add_gate_result "runtime_imports_resolve" "PASS" "$checked binaries checked, every imported library resolves" "$log"
    fi
}

invoke_gate_tool() {
    # invoke_gate_tool NAME TOOL LOGNAME ARGS...: one gate = one tools/db check; exit 0 PASS, anything else FAIL
    local name="$1" tool="$2" logname="$3" status="PASS"
    shift 3
    invoke_db_tool "$tool" "$logname" 1 "$@"
    if (( DBTOOL_SKIPPED )); then
        add_gate_result "$name" "SKIP" "tool not in the database repository (checked by the dump producer)"
        return 0
    fi
    if (( DBTOOL_RC != 0 )); then
        status="FAIL"
    fi
    add_gate_result "$name" "$status" "$(last_line "$DBTOOL_OUT")" "$RUN_DIR/$logname"
}

copy_database_into() {
    # Clone every table of FROM into the existing database INTO (mysqldump to a file, then import).
    local from="$1" into="$2"
    ensure_run_dir
    local dump_file="$RUN_DIR/clone-$from.sql"
    if ! MYSQL_PWD="$CFG_DB_PASSWORD" "$MYSQLDUMP_BIN" --protocol=TCP \
        -h "$CFG_DB_HOST" -P "$CFG_DB_PORT" -u "$CFG_DB_USER" \
        --single-transaction --routines --triggers --events --skip-add-locks --skip-comments --compact --hex-blob \
        --result-file="$dump_file" "$from"; then
        die "mysqldump of $from failed"
    fi
    mysql_file "$into" "$dump_file" --max-allowed-packet=512M --default-character-set=utf8
    rm -f "$dump_file"
}

move_database_tables() {
    # Replace the world database INTO by the tables of FROM (RENAME TABLE across schemas, same server).
    local from="$1" into="$2"
    local extra
    extra="$(mysql_value "" "SELECT (SELECT COUNT(*) FROM information_schema.VIEWS WHERE TABLE_SCHEMA='$from') + (SELECT COUNT(*) FROM information_schema.TRIGGERS WHERE TRIGGER_SCHEMA='$from');")"
    if [[ "$extra" != "0" ]]; then
        die "Database '$from' has views or triggers; RENAME TABLE cannot move it. Not moved."
    fi
    local tables=()
    mapfile -t tables < <(mysql_value "" "SELECT TABLE_NAME FROM information_schema.TABLES WHERE TABLE_SCHEMA='$from' AND TABLE_TYPE='BASE TABLE' ORDER BY TABLE_NAME;")
    if (( ${#tables[@]} == 0 )) || [[ -z "${tables[0]}" ]]; then
        die "Database '$from' has no tables to move."
    fi
    mysql_exec "" "DROP DATABASE IF EXISTS \`$into\`; CREATE DATABASE \`$into\` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;"
    local batch="" count=0 table
    for table in "${tables[@]}"; do
        if [[ -n "$batch" ]]; then
            batch="$batch, "
        fi
        batch="$batch\`$from\`.\`$table\` TO \`$into\`.\`$table\`"
        count=$((count + 1))
        if (( count >= 50 )); then
            mysql_exec "" "RENAME TABLE $batch;"
            batch=""
            count=0
        fi
    done
    if [[ -n "$batch" ]]; then
        mysql_exec "" "RENAME TABLE $batch;"
    fi
    local left
    left="$(table_count "$from")"
    if [[ "$left" != "0" ]]; then
        die "Moving tables $from -> $into left $left table(s) behind."
    fi
    mysql_exec "" "DROP DATABASE \`$from\`;"
    note "World database '$into' now holds the ${#tables[@]} converted tables."
}

rows_package_files() {
    # The import package files, in apply.py order (NN_*.sql by name across both folders): the module's mechanism files
    # (mod-tortoise-db-scripts/sql/import) and the content of the database repository (sql/rows_package).
    local module_dir="$CFG_SOURCE_DIR/modules/mod-tortoise-db-scripts/sql/import"
    local content_dir="$CFG_DB_DIR/sql/rows_package"
    if [[ ! -d "$module_dir" ]]; then
        die "Rows import mechanism files not found: $module_dir"
    fi
    if [[ ! -d "$content_dir" ]]; then
        die "Rows package content not found: $content_dir (set db_repo.dir to a checkout that has sql/rows_package)"
    fi
    find "$module_dir" "$content_dir" -maxdepth 1 -type f -name '[0-9][0-9]_*.sql' -printf '%f\n' | LC_ALL=C sort
}

rows_package_path() {
    # The path of one package file: the module's folder first, then the database repository's.
    local name="$1"
    if [[ -f "$CFG_SOURCE_DIR/modules/mod-tortoise-db-scripts/sql/import/$name" ]]; then
        printf '%s\n' "$CFG_SOURCE_DIR/modules/mod-tortoise-db-scripts/sql/import/$name"
    elif [[ -f "$CFG_DB_DIR/sql/rows_package/$name" ]]; then
        printf '%s\n' "$CFG_DB_DIR/sql/rows_package/$name"
    else
        die "Rows package file not found: $name"
    fi
}

build_pipeline_source_db() {
    # The Tortoise source world from the Tortoise repository's sql/ folder: the db repository's build_repo_world.py
    # (base, the client-DBC tables the repository has no base for, dated world updates, wip updates). Any file with
    # an error fails the install.
    ensure_run_dir
    note "Building the Tortoise source database '$PIPE_SOURCE_DB' from $CFG_PIPE_SQL_DIR..."
    invoke_db_tool build_repo_world.py source-build.log 0 \
        --sql-dir "$CFG_PIPE_SQL_DIR" --dst "$PIPE_SOURCE_DB" --log "$RUN_DIR/source-build-errors.log"
    note "  $(last_line "$DBTOOL_OUT")"
}

import_pipeline_source_dump() {
    # The Tortoise source world from a published mysqldump of tw_world_src (the db repository's dumps/tw_world_src).
    # Checked: SHA-256 (source_dump_sha256, else the <file>.sha256 next to it) and, when <dir>/tw_world_src.counts.tsv
    # is present, the row count of every table.
    local db="$PIPE_SOURCE_DB" file="$PIPE_SOURCE_DUMP"
    ensure_run_dir
    note "Importing the Tortoise source database '$db' from $file..."
    local want="$CFG_PIPE_SOURCE_DUMP_SHA"
    if [[ -z "$want" && -f "$file.sha256" ]]; then
        want="$(head -n 1 "$file.sha256" | tr -d '\r' | awk '{print toupper($1)}')"
    fi
    if [[ -n "$want" ]]; then
        local hash
        hash="$(file_sha256 "$file")"
        if [[ "$hash" != "$want" ]]; then
            die "Source dump SHA-256 mismatch: file $hash, expected $want."
        fi
        note "  source dump SHA-256 verified."
    else
        note "  no SHA-256 for the source dump; not verified."
    fi
    local sql_file="$file" temp_file=""
    if [[ "$file" == *.gz ]]; then
        temp_file="$RUN_DIR/source-dump.sql"
        gunzip_to "$file" "$temp_file"
        sql_file="$temp_file"
    fi
    mysql_exec "" "CREATE DATABASE \`$db\` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;"
    mysql_file "$db" "$sql_file" --max-allowed-packet=512M
    if [[ -n "$temp_file" ]]; then
        rm -f "$temp_file"
    fi
    local counts_file
    counts_file="$(dirname "$file")/tw_world_src.counts.tsv"
    if [[ -f "$counts_file" ]]; then
        local -A expected=()
        local -A got=()
        local order=() table count
        while IFS=$'\t' read -r table count || [[ -n "$table" ]]; do
            count="${count%$'\r'}"
            if [[ "$table" =~ ^[A-Za-z0-9_]+$ && "$count" =~ ^[0-9]+$ ]]; then
                expected[$table]="$count"
                order+=("$table")
            fi
        done < "$counts_file"
        local selects="" t
        for t in ${order[@]+"${order[@]}"}; do
            if [[ -n "$selects" ]]; then
                selects="$selects"$'\n'"UNION ALL "
            fi
            selects="${selects}SELECT '$t', COUNT(*) FROM \`$db\`.\`$t\`"
        done
        local count_sql="$RUN_DIR/source-dump-counts.sql" out
        printf '%s;\n' "$selects" > "$count_sql"
        if ! out="$(mysql_run "" -B -N < "$count_sql" 2>&1)"; then
            printf '%s\n' "$out" | redact_stream >&2
            die "Source dump row count query failed"
        fi
        while IFS=$'\t' read -r table count || [[ -n "$table" ]]; do
            count="${count%$'\r'}"
            if [[ -n "$table" && "$count" =~ ^[0-9]+$ ]]; then
                got[$table]="$count"
            fi
        done <<<"$out"
        local bad=()
        for t in ${order[@]+"${order[@]}"}; do
            if [[ "${got[$t]:-}" != "${expected[$t]}" ]]; then
                bad+=("$t")
            fi
        done
        local tables
        tables="$(table_count "$db")"
        if (( ${#bad[@]} > 0 )) || [[ "$tables" != "${#order[@]}" ]]; then
            die "Source dump import differs from $counts_file: $tables tables (expected ${#order[@]}); row counts differ in: $(join_by ', ' "${bad[@]}")"
        fi
        note "  $tables tables, every row count equal to $(basename "$counts_file")."
    fi
}

invoke_world_pipeline() {
    # Stock vmangos world (setup_databases.ps1) -> conversion of the Tortoise source -> world database.
    # Same chain as tools/db/regen_world_live.sh of the database repository, on the configured server.
    step_header "05a: World Content - conversion pipeline"
    local world="$DB_WORLD"
    pipeline_work_dbs
    ensure_run_dir

    local work_list=("$WORK_SRCLIVE" "$WORK_VM" "$WORK_TARGET") db
    if [[ "$PIPE_BUILD_SOURCE" == "1" ]]; then
        work_list=("$PIPE_SOURCE_DB" "${work_list[@]}")
    fi
    for db in "${work_list[@]}"; do
        if db_exists "$db"; then
            if [[ "$FORCE_DB" != "1" ]]; then
                die "Pipeline work database '$db' already exists (left by an earlier run). Re-run with --force-db to drop it, or set database.world.pipeline.work_prefix."
            fi
            mysql_exec "" "DROP DATABASE \`$db\`;"
            note "Dropped leftover pipeline work database $db (--force-db)."
        fi
    done
    if [[ "$PIPE_SOURCE_MODE" == "build" ]]; then
        build_pipeline_source_db
    elif [[ "$PIPE_SOURCE_MODE" == "dump" ]]; then
        import_pipeline_source_dump
    fi

    sub "1/8 live-only rows staged into the source copy"
    invoke_db_tool live_overlay.py live-stage.log 0 stage --src "$PIPE_SOURCE_DB" --dst "$WORK_SRCLIVE"
    sub "2/8 C0 schema layer"
    invoke_db_tool convert_c0.py c0.log 0 --src "$WORK_SRCLIVE" --base "$world" --dst "$WORK_VM" --out "$RUN_DIR/c0"
    sub "3/8 clone of the stock world, widened to the source shape"
    mysql_exec "" "CREATE DATABASE \`$WORK_TARGET\` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;"
    copy_database_into "$world" "$WORK_TARGET"
    invoke_db_tool widen_to_source.py widen.log 0 --src "$WORK_VM" --dst "$WORK_TARGET"

    local package_files=() name
    mapfile -t package_files < <(rows_package_files)
    local pre_names=(00_schema.sql 10_conditions.sql 20_generic_scripts.sql 30_hook_tables.sql)
    local overlay_names=(40_references.sql 45_condition_content.sql 46_script_tables.sql 47_drop_legacy_script_table.sql 47_legacy_shadow_rows.sql 48_vmangos_parity_flags.sql 55_deal_damage_kill_datalong.sql 90_state.sql 91_content_version.sql)
    sub "4/8 rows package schema layers (00-30)"
    for name in "${pre_names[@]}"; do
        mysql_file "$WORK_TARGET" "$(rows_package_path "$name")"
    done
    sub "5/8 converters C1,C3,C2,C4,C5,C7,C6"
    local convert_args=(--base-db "$world" --source-db "$WORK_VM" --target-db "$WORK_TARGET" --reuse --groups C1,C3,C2,C4,C5,C7,C6 --out "$RUN_DIR/convert")
    if [[ -n "$CFG_PIPE_TABLE_LIST" ]]; then
        convert_args+=(--table-list "$CFG_PIPE_TABLE_LIST")
    fi
    invoke_db_tool convert_run.py convert.log 0 "${convert_args[@]}"
    sub "6/8 package overlays, repo-newer values, package follow-ups"
    for name in "${overlay_names[@]}"; do
        mysql_file "$WORK_TARGET" "$(rows_package_path "$name")"
    done
    mysql_file "$WORK_TARGET" "$CFG_DB_DIR/sql/overlay/90_repo_newer_values.sql"
    for name in "${package_files[@]}"; do
        if [[ -z "$name" ]] || in_list "$name" "${pre_names[@]}" || in_list "$name" "${overlay_names[@]}"; then
            continue
        fi
        # 53 and 54 clear the script names that 49-52 set on raid creatures, so that the rows run on a world without the raid modules.
        # With selection all the raid modules are built and own those names: they stay set.
        if [[ "$CFG_SELECTION" == "all" && ( "$name" == "53_raid_script_name_shadow.sql" || "$name" == "54_raid_script_name_shadow_module_scripts.sql" ) ]]; then
            note "  package follow-up $name skipped (selection all keeps the module script names)"
            continue
        fi
        mysql_file "$WORK_TARGET" "$(rows_package_path "$name")"
        note "  package follow-up $name"
    done
    # conditions that rows of the converted world name and the world lacks (they reached the world another way than the package); idempotent
    mysql_file "$WORK_TARGET" "$CFG_DB_DIR/sql/overlay/97_dangling_conditions.sql"
    # the upstream Gnomeregan rework layer, right after 97 and before health_multiplier, as regen_world_live.sh does
    # (the core carries no Gnomeregan C++); idempotent (marker row in mcm_layers); database.world.pipeline.apply_overlay_98 = false skips it
    if [[ "$CFG_PIPE_OVERLAY_98" == "1" ]]; then
        mysql_file "$WORK_TARGET" "$CFG_DB_DIR/sql/overlay/98_gnomeregan_upstream.sql"
    else
        note "  overlay 98 skipped by config (apply_overlay_98 = false)"
    fi
    # creature_template.health_multiplier: DOUBLE column + the float32 whose core product is exactly Tortoise's maximum health
    # (a FLOAT column dumps with 6 digits). After the last creature_template writer, before carry_src; the reference is the staged source.
    invoke_db_tool health_multiplier.py health-multiplier.log 0 apply --db "$WORK_TARGET" --ref-db "$WORK_SRCLIVE"
    # rows whose parent does not exist and references to missing menus, traps and conditions: the core skips them with an ERROR line at every boot;
    # they go to mcm_dead_<table> (lossless, idempotent) before the last write
    invoke_db_tool dead_rows.py dead-rows-apply.log 0 apply --db "$WORK_TARGET"
    sub "7/8 carry_src apply (last write of the conversion) and the conversion gates"
    invoke_db_tool carry_src.py carry-apply.log 0 apply --source-db "$WORK_VM" --db "$WORK_TARGET"
    # creature_template.flags_extra in this core's numbering: the converter already remaps what it imports, so this changes nothing on a fresh conversion
    invoke_db_tool flags_extra_remap.py flags-extra-apply.log 0 apply --db "$WORK_TARGET" --src "$WORK_VM"
    # creature_template.ai_name: entries the reference leaves without an AI name; a last-write fix, so it runs after every step that sets ai_name
    invoke_db_tool ai_name_blank.py ai-name-blank-apply.log 0 apply --db "$WORK_TARGET"
    if [[ "$GATES_ON" == "1" ]]; then
        local gsai_source="$CFG_PIPE_LIVE_DB"
        if [[ -z "$gsai_source" ]]; then
            gsai_source="$PIPE_SOURCE_DB"
        fi
        if [[ "$CFG_GATE_GSAI" == "1" ]]; then
            invoke_gate_tool "generic_spell_ai" generic_spell_ai.py gate-generic-spell-ai.log check --db "$WORK_TARGET" --source-db "$gsai_source"
        fi
        if [[ "$CFG_GATE_CARRY" == "1" ]]; then
            invoke_gate_tool "carry_src check" carry_src.py gate-carry-check.log check --source-db "$WORK_VM" --db "$WORK_TARGET"
            invoke_gate_tool "carry_src origin" carry_src.py gate-carry-origin.log origin --source-db "$WORK_SRCLIVE" --db "$WORK_TARGET"
        fi
        if [[ "$CFG_GATE_FER" == "1" ]]; then
            invoke_gate_tool "flags_extra_remap" flags_extra_remap.py gate-flags-extra-remap.log check --db "$WORK_TARGET" --src "$WORK_VM"
        fi
        if [[ "$CFG_GATE_ANB" == "1" ]]; then
            invoke_gate_tool "ai_name_blank" ai_name_blank.py gate-ai-name-blank.log check --db "$WORK_TARGET" --src "$WORK_VM"
        fi
        invoke_gate_tool "dead_rows" dead_rows.py gate-dead-rows.log check --db "$WORK_TARGET"
        if [[ "$CFG_GATE_LIVE" == "1" ]]; then
            if [[ -n "$CFG_PIPE_LIVE_DB" ]]; then
                invoke_gate_tool "live_overlay" live_overlay.py gate-live-overlay.log check --db "$WORK_TARGET" --cur "$CFG_PIPE_LIVE_DB" --src "$PIPE_SOURCE_DB"
            else
                # Without the private live world: the staged copy (source + sql/live_overlay/live_only_rows.sql) stands in
                # for it, so the check proves that every row the overlay staged reached the converted world.
                invoke_gate_tool "live_overlay" live_overlay.py gate-live-overlay.log check --db "$WORK_TARGET" --cur "$WORK_SRCLIVE" --src "$PIPE_SOURCE_DB"
            fi
        fi
    fi
    sub "8/8 converted world moved into the world database"
    move_database_tables "$WORK_TARGET" "$world"
    if [[ "$CFG_PIPE_KEEP_WORK" != "1" ]]; then
        local drop_list=("$WORK_SRCLIVE" "$WORK_VM")
        if [[ "$PIPE_BUILD_SOURCE" == "1" ]]; then
            drop_list=("$PIPE_SOURCE_DB" "${drop_list[@]}")
        fi
        for db in "${drop_list[@]}"; do
            mysql_exec "" "DROP DATABASE IF EXISTS \`$db\`;"
        done
        note "Dropped pipeline work databases: $(join_by ', ' "${drop_list[@]}") (keep_work_dbs=false)."
    fi
    if ! table_exists "$world" "migrations"; then
        die "Converted world '$world' has no migrations table."
    fi
}

resolve_world_dump_asset() {
    # The converted world dump is a release asset: URL and SHA-256 from database.world.dump (url, sha256) or from the db
    # repository's sql/world-converted.source (asset_url, asset_sha256); downloaded into <root>/downloads and verified.
    local url="$CFG_DUMP_URL" sha="$CFG_DUMP_SHA" src="$CFG_DB_DIR/sql/world-converted.source" line
    if [[ -f "$src" ]]; then
        while IFS= read -r line; do
            [[ -z "$url" && "$line" == asset_url=* ]] && url="${line#asset_url=}"
            [[ -z "$sha" && "$line" =~ ^asset_sha256=([0-9A-Fa-f]{64})[[:space:]]*$ ]] && sha="${BASH_REMATCH[1]^^}"
        done < "$src"
    fi
    [[ -n "$url" && -n "$sha" ]] || die "The converted world dump needs a URL and a SHA-256 (database.world.dump.url + sha256, or $src)."
    local dir="$CFG_TESTLAB_ROOT/downloads" file
    mkdir -p "$dir"
    file="$dir/$(basename "${url%%\?*}")"
    note "Downloading the converted world dump: $url"
    curl -fL --retry 3 -o "$file" "$url" || die "Download failed: $url. Download it yourself and set database.world.dump.file."
    CFG_DUMP_FILE="$file"
    CFG_DUMP_SHA="$sha"
    if [[ "$url" == *.sql.gz ]]; then
        curl -fsL -o "$file.manifest.json" "${url%.sql.gz}.manifest.json" 2>/dev/null || rm -f "$file.manifest.json"
    fi
}

invoke_world_dump() {
    # Stock world -> replaced by a published converted world dump (a mysqldump of the pipeline result).
    step_header "05a: World Content - converted world dump"
    local world="$DB_WORLD"
    ensure_run_dir
    [[ -z "$CFG_DUMP_FILE" ]] && resolve_world_dump_asset
    if [[ -n "$CFG_DUMP_SHA" ]]; then
        local hash
        hash="$(file_sha256 "$CFG_DUMP_FILE")"
        if [[ "$hash" != "$CFG_DUMP_SHA" ]]; then
            die "World dump SHA-256 mismatch: file $hash, expected $CFG_DUMP_SHA."
        fi
        note "Dump SHA-256 verified."
    else
        note "No database.world.dump.sha256 configured; the dump is not verified."
    fi
    local manifest="$CFG_DUMP_FILE.manifest.json"
    if [[ -f "$manifest" ]]; then
        note "Dump manifest: $(tr -d '\r' < "$manifest")"
    fi
    local sql_file="$CFG_DUMP_FILE" temp_file=""
    if [[ "$CFG_DUMP_FILE" == *.gz ]]; then
        temp_file="$RUN_DIR/world-dump.sql"
        note "Decompressing to $temp_file..."
        gunzip_to "$CFG_DUMP_FILE" "$temp_file"
        sql_file="$temp_file"
    fi
    mysql_exec "" "DROP DATABASE IF EXISTS \`$world\`; CREATE DATABASE \`$world\` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;"
    mysql_file "$world" "$sql_file" --max-allowed-packet=512M
    if [[ -n "$temp_file" ]]; then
        rm -f "$temp_file"
    fi
    local tables
    tables="$(table_count "$world")"
    if ! table_exists "$world" "migrations"; then
        die "World dump loaded into '$world' ($tables tables) has no migrations table: not a converted world dump."
    fi
    note "World dump loaded: $tables tables in $world."
    if [[ -n "$CFG_GATE_FER_SOURCE_DB" ]]; then
        # a dump made before the flags_extra remap holds the reference numbering: remap the rows still equal to the source's
        invoke_db_tool flags_extra_remap.py flags-extra-apply.log 0 apply --db "$world" --src "$CFG_GATE_FER_SOURCE_DB"
    fi
    # a dump made before the ai_name blanking still names EventAI on entries the reference leaves empty (idempotent on a dump that has it)
    invoke_db_tool ai_name_blank.py ai-name-blank-apply.log 0 apply --db "$world"
    # a dump made before the dead-row stage still carries the rows the core skips with an ERROR line (idempotent on a dump that has it)
    invoke_db_tool dead_rows.py dead-rows-apply.log 0 apply --db "$world"
    if [[ "$GATES_ON" == "1" ]]; then
        invoke_gate_tool "dead_rows" dead_rows.py gate-dead-rows.log check --db "$world"
        if [[ "$CFG_GATE_GSAI" == "1" ]]; then
            invoke_gate_tool "generic_spell_ai" generic_spell_ai.py gate-generic-spell-ai.log check --db "$world"
        fi
        if [[ "$CFG_GATE_FER" == "1" ]]; then
            if [[ -n "$CFG_GATE_FER_SOURCE_DB" ]]; then
                invoke_gate_tool "flags_extra_remap" flags_extra_remap.py gate-flags-extra-remap.log check --db "$world" --src "$CFG_GATE_FER_SOURCE_DB"
            else
                # without the source only a bit this core does not define can be proven wrong
                invoke_gate_tool "flags_extra_remap" flags_extra_remap.py gate-flags-extra-remap.log check --db "$world"
            fi
        fi
        if [[ "$CFG_GATE_ANB" == "1" ]]; then
            if [[ -n "$CFG_GATE_FER_SOURCE_DB" ]]; then
                invoke_gate_tool "ai_name_blank" ai_name_blank.py gate-ai-name-blank.log check --db "$world" --src "$CFG_GATE_FER_SOURCE_DB"
            else
                invoke_gate_tool "ai_name_blank" ai_name_blank.py gate-ai-name-blank.log check --db "$world"
            fi
        fi
        if [[ "$CFG_GATE_CARRY" == "1" ]]; then
            if [[ -n "$CFG_GATE_CARRY_SOURCE_DB" ]]; then
                invoke_gate_tool "carry_src check" carry_src.py gate-carry-check.log check --source-db "$CFG_GATE_CARRY_SOURCE_DB" --db "$world"
            else
                add_gate_result "carry_src check" "SKIP" "dump route without gates.carry_source_db (the dump producer ran it; see the dump manifest)"
            fi
        fi
        if [[ "$CFG_GATE_LIVE" == "1" ]]; then
            add_gate_result "live_overlay" "SKIP" "dump route (checked by the dump producer)"
        fi
    fi
}

invoke_world_stock() {
    # Plain vmangos world (installer v1 behaviour); the rows package is imported when mod-tortoise-db-scripts is selected.
    step_header "05a: World Content - stock vmangos world"
    if [[ "$ROWS_SELECTED" == "1" ]]; then
        import_rows_package
    else
        note "Rows package not imported (mod-tortoise-db-scripts is not selected)."
    fi
}

invoke_unbuilt_script_names() {
    # The world data names the script of every Tortoise module; a module that is not built registers nothing, and the core logs
    # "No script found for script_name" for each such name. unbuilt_script_names.py lists the names only unbuilt modules register
    # (not the legacy tree, not a built module) and clears them in the world tables the core reads. With every module built it is a no-op.
    [[ -d "$CFG_SOURCE_DIR/modules" ]] || return 0
    step_header "05a: Clearing script names of modules that are not built"
    local sql_file built
    sql_file="$(mktemp)"
    built="$(IFS=,; echo "${SELECTED_MODULES[*]-}")"
    "$PYTHON_BIN" "$SCRIPT_DIR/unbuilt_script_names.py" --core-dir "$CFG_SOURCE_DIR" --built "$built" --out "$sql_file" || { rm -f "$sql_file"; die "unbuilt_script_names.py failed"; }
    mysql_file "$DB_WORLD" "$sql_file"
    rm -f "$sql_file"
    ok "Script names of modules that are not built are cleared."
}

invoke_dangling_battlemasters() {
    # After the module SQL: battlemaster rows of module battleground types the world does not have are removed (the core logs and ignores each).
    [[ "$CFG_MODULE_SQL" == "1" ]] || return 0
    step_header "05c: Removing battlemaster rows without a battleground type"
    mysql_file "$DB_WORLD" "$SCRIPT_DIR/dangling_battlemasters.sql"
    ok "Battlemaster rows without a battleground type are removed."
}

invoke_module_sql() {
    # data/sql of every selected module: world files first, then character(s) and auth files, each pass sorted by path.
    if [[ "$CFG_MODULE_SQL" != "1" ]]; then
        step_skipped "05b: Importing module SQL data" "database.world.module_sql=false"
        return 0
    fi
    local modules=()
    if (( ${#SELECTED_MODULES[@]} > 0 )); then
        mapfile -t modules < <(printf '%s\n' "${SELECTED_MODULES[@]}" | LC_ALL=C sort)
    fi
    step_header "05b: Importing module SQL data"
    note "Applying module SQL of ${#modules[@]} selected module(s)"
    local world_files=() other_files=() module_name kind kind_dir file sql_root
    for module_name in ${modules[@]+"${modules[@]}"}; do
        sql_root="$CFG_SOURCE_DIR/modules/$module_name/data/sql"
        [[ -d "$sql_root" ]] || continue
        for kind in world character characters auth; do
            kind_dir="$sql_root/$kind"
            [[ -d "$kind_dir" ]] || continue
            while IFS= read -r file; do
                [[ -n "$file" ]] || continue
                if [[ "$kind" == "world" ]]; then
                    world_files+=("$file"$'\t'"$module_name"$'\t'"$kind")
                else
                    other_files+=("$file"$'\t'"$module_name"$'\t'"$kind")
                fi
            done < <(find "$kind_dir" -maxdepth 1 -type f -name '*.sql')
        done
    done
    local ordered=() entry
    if (( ${#world_files[@]} > 0 )); then
        while IFS= read -r entry; do ordered+=("$entry"); done < <(printf '%s\n' "${world_files[@]}" | LC_ALL=C sort)
    fi
    if (( ${#other_files[@]} > 0 )); then
        while IFS= read -r entry; do ordered+=("$entry"); done < <(printf '%s\n' "${other_files[@]}" | LC_ALL=C sort)
    fi
    local applied=0 target path mod
    if (( ${#ordered[@]} > 0 )); then
        local file_index=0
        for entry in "${ordered[@]}"; do
            file_index=$(( file_index + 1 ))
            IFS=$'\t' read -r path mod kind <<<"$entry"
            if (( file_index == 1 || file_index == ${#ordered[@]} || file_index % 10 == 0 )); then
                sub "file $file_index of ${#ordered[@]} ($(( 100 * file_index / ${#ordered[@]} ))%): $mod/$(basename "$path")"
            fi
            target="$DB_WORLD"
            if [[ "$kind" == "character" || "$kind" == "characters" ]]; then
                target="$DB_CHARACTERS"
            elif [[ "$kind" == "auth" ]]; then
                target="$DB_LOGON"
            fi
            mysql_file "$target" "$path"
            applied=$((applied + 1))
        done
    fi
    note "Module SQL applied: $applied file(s) (${#world_files[@]} world, ${#other_files[@]} character/auth)."
}

invoke_bots_sql() {
    # Optional install step (off unless bots is static/dynamic): the bots module's own data SQL, read from the
    # configured bots_dir (data/sql/world/*_world.sql into the world database, then data/sql/character/*_char.sql
    # into the characters database, each in name order). Nothing of it is stored in this repository. A file named in
    # bots_sql_tolerated.tsv (next to this script) may fail with the listed text (it is harmless on this core);
    # any other failure stops the install.
    if [[ "$CFG_BOTS" == "off" ]]; then
        step_skipped "11: Importing bot module SQL data" "bots is off"
        return 0
    fi
    step_header "11: Importing bot module SQL data"
    local list="$SCRIPT_DIR/bots_sql_tolerated.tsv"
    if [[ ! -f "$list" ]]; then
        die "bots-sql: tolerated-failure list not found: $list"
    fi
    local side dir pattern db sql_dir files=() file base out count=0 skipped=0 line l_side l_file l_marker l_reason
    for side in world character; do
        if [[ "$side" == "world" ]]; then
            dir="world"; pattern='*_world.sql'; db="$DB_WORLD"
        else
            dir="character"; pattern='*_char.sql'; db="$DB_CHARACTERS"
        fi
        sql_dir="$CFG_BOTS_DIR/data/sql/$dir"
        if [[ ! -d "$sql_dir" ]]; then
            die "bots-sql: bots_dir has no data/sql/$dir folder: $sql_dir"
        fi
        mapfile -t files < <(find "$sql_dir" -maxdepth 1 -type f -name "$pattern" | LC_ALL=C sort)
        for file in ${files[@]+"${files[@]}"}; do
            [[ -n "$file" ]] || continue
            base="$(basename "$file")"
            if out="$(mysql_run "$db" < "$file" 2>&1)"; then
                count=$((count + 1))
                continue
            fi
            local tolerated=0
            while IFS=$'\t' read -r l_side l_file l_marker l_reason; do
                [[ -n "$l_side" && "${l_side:0:1}" != "#" ]] || continue
                if [[ "$l_side" == "$side" && "$l_file" == "$base" && "$out" == *"$l_marker"* ]]; then
                    note "bots-sql: tolerated failure in $side/$base ($l_marker): $l_reason"
                    tolerated=1
                    break
                fi
            done < "$list"
            if (( tolerated == 0 )); then
                printf '%s\n' "$out" | redact_stream >&2
                die "bots-sql: $side/$base failed and is not a tolerated failure"
            fi
            skipped=$((skipped + 1))
        done
    done
    note "bots-sql: imported $count file(s), $skipped tolerated failure(s) (bots_sql_tolerated.tsv), from $CFG_BOTS_DIR/data/sql."
}

show_gate_table() {
    if (( ${#GATE_NAMES[@]} == 0 )); then
        return 0
    fi
    printf '\nSelf-check gates:\n'
    local i
    for i in "${!GATE_NAMES[@]}"; do
        printf '  %-20s %-4s %s\n' "${GATE_NAMES[$i]}" "${GATE_STATUSES[$i]}" "${GATE_DETAILS[$i]}"
    done
}

write_gates_json() {
    local out="$1" tsv="" i
    for i in "${!GATE_NAMES[@]}"; do
        tsv+="${GATE_NAMES[$i]}"$'\t'"${GATE_STATUSES[$i]}"$'\t'"${GATE_DETAILS[$i]}"$'\t'"${GATE_LOGS[$i]}"$'\n'
    done
    GATES_TSV="$tsv" "$PYTHON_BIN" - "$out" <<'PYGATES'
import json
import os
import sys

rows = []
for line in os.environ.get("GATES_TSV", "").splitlines():
    parts = line.split("\t")
    while len(parts) < 4:
        parts.append("")
    rows.append({"Name": parts[0], "Status": parts[1], "Detail": parts[2], "Log": parts[3]})
with open(sys.argv[1], "w", encoding="utf-8", newline="\n") as fh:
    json.dump(rows, fh, indent=2)
    fh.write("\n")
PYGATES
}

invoke_server_gates() {
    # Self-check after the server layout exists: bots rows, battleground safe locs, boot gate. The conversion
    # gates (carry_src, generic_spell_ai, live_overlay) already ran in the world step.
    if [[ "$NO_DB" == "1" ]]; then
        step_skipped "13b: Self-Check Gates" "--no-db"
        return 0
    fi
    if [[ "$GATES_ON" != "1" ]]; then
        step_skipped "13b: Self-Check Gates" "gates.enabled=false or --no-gates: this install is UNCHECKED"
        return 0
    fi
    step_header "13b: Self-Check Gates"
    local world="$DB_WORLD"
    ensure_run_dir

    if [[ "$CFG_BOTS" == "off" ]]; then
        local n
        n="$(mysql_value "$world" "SELECT (SELECT COUNT(*) FROM creature_template WHERE entry BETWEEN 95000 AND 95067) + (SELECT COUNT(*) FROM creature WHERE id BETWEEN 95000 AND 95067);")"
        if [[ "$n" == "0" ]]; then
            add_gate_result "bots_rows_excluded" "PASS" "no bots recruiter rows (95000-95067) in the world (bots off)"
        else
            add_gate_result "bots_rows_excluded" "FAIL" "$n bots recruiter rows (creature_template/creature 95000-95067) while bots is off"
        fi
    else
        add_gate_result "bots_rows_excluded" "SKIP" "bots is on: the bots module brings its own rows"
    fi

    if [[ "$CFG_GATE_BG" == "1" ]]; then
        local dbc="$CFG_DATA_DIR/dbc/WorldSafeLocs.dbc"
        local bg_skip
        if bg_skip="$(gate_module_skip bg_safe_locs)"; then
            add_gate_result "bg_safe_locs" "SKIP" "$bg_skip"
        elif [[ "$CFG_WORLD_SOURCE" == "stock" ]]; then
            add_gate_result "bg_safe_locs" "SKIP" "stock world (no Tortoise battleground data)"
        elif [[ ! -f "$dbc" ]]; then
            add_gate_result "bg_safe_locs" "FAIL" "WorldSafeLocs.dbc not found: $dbc"
        else
            invoke_gate_tool "bg_safe_locs" bg_safe_locs.py gate-bg-safe-locs.log check --db "$world" --dbc "$dbc"
        fi
    fi

    if [[ "$CFG_GATE_AT" == "1" ]]; then
        # FAIL = a script name registered by the C++ sources (core scripts, modules) has a scripted_areatrigger row
        # that areatrigger_template.script_name does not carry; names bound but owned by no script are only listed (WARN).
        local at_roots=()
        [[ -d "$CFG_SOURCE_DIR/src/scripts" ]] && at_roots+=("$CFG_SOURCE_DIR/src/scripts")
        # Only the modules built into this install are scanned: step 05a cleared the names an unbuilt module would register.
        local at_mod
        for at_mod in "${SELECTED_MODULES[@]-}"; do
            [[ -n "$at_mod" && -d "$CFG_SOURCE_DIR/modules/$at_mod" ]] && at_roots+=("$CFG_SOURCE_DIR/modules/$at_mod")
        done
        if (( ${#at_roots[@]} == 0 )); then
            add_gate_result "areatrigger_scripts_bound" "SKIP" "no C++ source folder under $CFG_SOURCE_DIR"
        else
            invoke_gate_tool "areatrigger_scripts_bound" areatrigger_scripts_bound.py gate-areatrigger-scripts-bound.log --db "$world" --source-roots "${at_roots[@]}"
        fi
    fi

    if [[ "$CFG_GATE_HEALTH" == "1" ]]; then
        # FAIL = a creature's maximum health (core formula over creature_classlevelstats and health_multiplier) differs from
        # Tortoise's for a rank 3 / >= 100000 health row of health_exact_expected.tsv (health_exact.py; 50516 is excepted).
        if [[ "$CFG_WORLD_SOURCE" == "stock" ]]; then
            add_gate_result "health_exact" "SKIP" "stock world (no Tortoise creature data)"
        else
            ensure_run_dir
            local hp_out hp_rc=0 hp_status="PASS"
            hp_out="$(MYSQL_PWD="$CFG_DB_PASSWORD" "$PYTHON_BIN" "$SCRIPT_DIR/health_exact.py" --db "$world" --mysql "$MYSQL_BIN" \
                --host "$CFG_DB_HOST" --port "$CFG_DB_PORT" --user "$CFG_DB_USER" 2>&1)" || hp_rc=$?
            printf '%s\n' "$hp_out" > "$RUN_DIR/gate-health-exact.log"
            (( hp_rc != 0 )) && hp_status="FAIL"
            add_gate_result "health_exact" "$hp_status" "$(last_line "$hp_out")" "$RUN_DIR/gate-health-exact.log"
        fi
    fi

    if [[ "$CFG_GATE_CONF" == "1" ]]; then
        # FAIL = the generated mangosd.conf lacks a gameplay key the lab checks run under (conf_lab_keys.py lists them).
        ensure_run_dir
        local conf_out conf_rc=0 conf_status="PASS"
        conf_out="$("$PYTHON_BIN" "$SCRIPT_DIR/conf_lab_keys.py" "$CFG_SERVER_DIR/etc/mangosd.conf" 2>&1)" || conf_rc=$?
        printf '%s\n' "$conf_out" > "$RUN_DIR/gate-conf-lab-keys.log"
        (( conf_rc != 0 )) && conf_status="FAIL"
        add_gate_result "conf_lab_keys" "$conf_status" "$(last_line "$conf_out")" "$RUN_DIR/gate-conf-lab-keys.log"
    fi

    # FAIL = ldd shows a library "not found" for a staged binary (the binary and the library are named), or the
    # OpenSSL 3 legacy provider (runtime-loaded, in no ldd output; the core needs it for RC4) is not available.
    ensure_run_dir
    check_runtime_imports_resolve

    if [[ "$CFG_GATE_BOOT" == "1" ]]; then
        if tcp_ready "$CFG_PORT_WORLD"; then
            add_gate_result "boot_gate" "FAIL" "world port $CFG_PORT_WORLD is in use; the boot gate needs it free"
        else
            local boot_dir="$RUN_DIR/boot-gate" json_out="$RUN_DIR/gate-boot.json" status="PASS" detail=""
            # mangosd appends to <boot_dir>/logs/Server.log and the gate looks for "World initialized." in it: drop an earlier run's log
            rm -rf -- "$boot_dir"
            # the stock route boots a vmangos base: its own floor lines (stock_*_allowlist.tsv) are explained, a converted world has none
            local boot_stock=()
            [[ "$CFG_WORLD_SOURCE" == "stock" ]] && boot_stock=(--stock)
            invoke_db_tool boot_gate.py gate-boot.log 1 \
                ${boot_stock[@]+"${boot_stock[@]}"} \
                --db "$world" \
                --conf-template "$CFG_SERVER_DIR/etc/mangosd.conf" \
                --mangosd "$CFG_SERVER_DIR/bin/mangosd" \
                --work-dir "$boot_dir" \
                --port "$CFG_PORT_WORLD" \
                --data-dir "$CFG_DATA_DIR" \
                --wait "$CFG_GATE_BOOT_WAIT" \
                --max-errors "$CFG_GATE_BOOT_MAX_ERRORS" \
                --max-warnings "$CFG_GATE_BOOT_MAX_WARNINGS" \
                --out "$RUN_DIR/gate-boot.md" \
                --json-out "$json_out"
            if [[ -f "$json_out" ]]; then
                local expected=${#SELECTED_MODULES[@]} report
                if [[ "$CFG_BOTS" == "dynamic" ]]; then
                    expected=$((expected + 1))
                fi
                if ! report="$(BOOT_EXPECTED="$expected" BOOT_MAX="$CFG_GATE_BOOT_MAX_ERRORS" BOOT_MAX_WARN="$CFG_GATE_BOOT_MAX_WARNINGS" "$PYTHON_BIN" - "$json_out" <<'PYBOOT'
import json
import os
import sys

with open(sys.argv[1], "r", encoding="utf-8-sig") as fh:
    report = json.load(fh)
loaded = len(report.get("loaded_dynamic_modules") or [])
expected = int(os.environ["BOOT_EXPECTED"])
booted = bool(report.get("booted"))
unexplained = int(report.get("unexplained_error_count") or 0)
detail = "booted=%s in %ss, %d/%d dynamic modules loaded, ERROR lines %s (unexplained %d, allow-listed %s), unexplained warnings %s" % (
    booted, report.get("elapsed_seconds"), loaded, expected, report.get("error_count"),
    unexplained, report.get("explained_error_count"), report.get("unexplained_warning_count"))
good = booted and loaded >= expected and unexplained <= int(os.environ["BOOT_MAX"]) and int(report.get("unexplained_warning_count") or 0) <= int(os.environ["BOOT_MAX_WARN"])
sys.stdout.write(("OK|" if good else "BAD|") + detail)
PYBOOT
)"; then
                    status="FAIL"
                    detail="boot report unreadable"
                else
                    detail="${report#*|}"
                    if [[ "${report%%|*}" != "OK" ]]; then
                        status="FAIL"
                    fi
                fi
            else
                detail="no boot report written"
                status="FAIL"
            fi
            if (( DBTOOL_RC != 0 )); then
                status="FAIL"
            fi
            add_gate_result "boot_gate" "$status" "$detail" "$RUN_DIR/gate-boot.md"
        fi
    fi

    show_gate_table
    local gates_json="$CFG_SERVER_DIR/etc/testlab.gates.json"
    write_gates_json "$gates_json"
    note "Gate results written to $gates_json"
    local failed=() i
    for i in "${!GATE_NAMES[@]}"; do
        if [[ "${GATE_STATUSES[$i]}" == "FAIL" ]]; then
            failed+=("${GATE_NAMES[$i]}")
        fi
    done
    if (( ${#failed[@]} > 0 )); then
        die "Self-check failed: ${#failed[@]} gate(s) FAIL ($(join_by ', ' "${failed[@]}")). Logs in $RUN_DIR."
    fi
}

# Step 04 of the original: what is cleaned before anything is generated. Here: a stale bots symlink, then the guard on the
# target databases (a database that holds tables is refused without --force-db, before any long step), the backup and
# the drop. Running servers are not stopped (the original kills mangosd/realmd): a busy port refuses the start instead.
environment_cleanup() {
    step_header "04: Environment Cleanup"
    if [[ "$CFG_BOTS" == "off" ]]; then
        stage_bots_link
    fi
    sub "running servers are not stopped by this installer; a busy port refuses the start"
    if [[ "$NO_DB" == "1" ]]; then
        sub "databases untouched (--no-db)"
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
}

prep_database() {
    if [[ "$NO_DB" == "1" ]]; then
        step_skipped "05: Database Generation & Imports" "--no-db"
        return 0
    fi
    step_header "05: Database Generation & Imports"
    local all_dbs=("$DB_WORLD" "$DB_CHARACTERS" "$DB_LOGON" "$DB_LOGS")
    note "Running companion sql/setup_databases.ps1..."
    local setup_out=""
    cmd_begin pwsh
    local setup_tmp setup_rc=0
    setup_tmp="$(mktemp)"
    hb_run "$setup_tmp" "setup_databases.ps1" "" env MYSQL_PASSWORD="$CFG_DB_PASSWORD" pwsh -NoLogo -NoProfile -NonInteractive \
        -File "$CFG_DB_DIR/sql/setup_databases.ps1" \
        -DbHost "$CFG_DB_HOST" \
        -Port "$CFG_DB_PORT" \
        -User "$CFG_DB_USER" \
        -Prefix "$CFG_DB_PREFIX" \
        -MySQL "$MYSQL_BIN" || setup_rc=$?
    setup_out="$(cat "$setup_tmp")"
    rm -f "$setup_tmp"
    if (( setup_rc != 0 )); then
        printf '%s\n' "$setup_out" | redact_stream >&2
        cmd_end
        die "setup_databases.ps1 failed"
    fi
    cmd_end
    printf '%s\n' "$setup_out" | redact_stream
    if ! table_exists "$DB_WORLD" "migrations"; then
        die "setup_databases.ps1 completed but the migrations table is missing from $DB_WORLD"
    fi
    ok "Database setup verified (migrations table present in $DB_WORLD)"
    sync_core_migrations

    case "$CFG_WORLD_SOURCE" in
        pipeline) invoke_world_pipeline ;;
        dump) invoke_world_dump ;;
        stock) invoke_world_stock ;;
    esac
    sync_core_migrations
    invoke_unbuilt_script_names
    invoke_module_sql
    invoke_dangling_battlemasters
}

# Step 06 of the original creates the 'mangos' database user. Here the user is database.user from the config, used as is.
db_user_config() {
    step_skipped "06: Database User Configuration" "the install uses the existing database.user ($CFG_DB_USER); no user is created or altered"
}

# Step 07 of the original creates character_inventory_copy (a table its core wanted at boot). Nothing in this core reads
# that table, and the database setup of step 05 does not need it.
honor_tables() {
    step_skipped "07: Honor Maintenance Tables" "this core has no character_inventory_copy table and nothing reads it, so there is nothing to inject"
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
    lines = set_key(lines, "ShowHealthValues", "ShowHealthValues = 1")
    for pair in (
        ("ShowHealthValues", "1"),
        ("ServerTrace.Enable", "1"),
        ("ThreatRadius", "100"),
        ("Visibility.Distance.Continents", "250"),
        ("Visibility.Distance.Instances", "250"),
        ("MaxCreaturesAttackRadius", "35"),
        ("MaxPlayersStealthDetectRange", "40"),
        ("MaxCreaturesStealthDetectRange", "10"),
        ("DebuffLimit", "40"),
        ("DynamicRespawn.Range", "120"),
        ("DynamicRespawn.PercentPerPlayer", "7"),
        ("DynamicRespawn.MaxReductionRate", "0.25"),
        ("DynamicRespawn.MinRespawnTime", "25"),
        ("DynamicRespawn.AffectRespawnTimeBelow", "900"),
        ("DynamicRespawn.AffectLevelBelow", "60"),
        ("DynamicRespawn.PlayersThreshold", "4"),
        ("DynamicRespawn.PlayersMaxLevelDiff", "5"),
        ("AllowTwoSide.Accounts", "1"),
        ("AllowTwoSide.WhoList", "1"),
        ("AllowTwoSide.AddFriend", "1"),
        ("AllowTwoSide.Interaction.Chat", "1"),
        ("AllowTwoSide.Interaction.Channel", "1"),
        ("AllowTwoSide.Interaction.Group", "1"),
        ("AllowTwoSide.Interaction.Guild", "1"),
        ("AllowTwoSide.Interaction.Trade", "1"),
        ("AllowTwoSide.Interaction.Auction", "1"),
        ("AllowTwoSide.Interaction.Mail", "1"),
        ("GM.LoginState", "1"),
        ("GM.Visible", "0"),
        ("GM.AcceptTickets", "1"),
        ("GM.Chat", "1"),
        ("GM.WhisperingTo", "1"),
        ("GM.StartLevel", "60"),
        ("GM.LowerSecurity", "1"),
        ("GM.AllowPublicChannels", "1"),
    ):
        lines = set_key(lines, pair[0], pair[0] + " = " + pair[1])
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
    local module_sql_true="false" gates_true="false" overlay98_true="false"
    if [[ "$CFG_PIPE_OVERLAY_98" == "1" && "$CFG_WORLD_SOURCE" == "pipeline" ]]; then overlay98_true="true"; fi
    if [[ "$CFG_MODULE_SQL" == "1" ]]; then module_sql_true="true"; fi
    if [[ "$GATES_ON" == "1" ]]; then gates_true="true"; fi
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
        R_SELECTED_MODULES="$(printf '%s\n' ${SELECTED_MODULES[@]+"${SELECTED_MODULES[@]}"})" \
        R_OFF_MODULES="$(printf '%s\n' ${OFF_MODULES[@]+"${OFF_MODULES[@]}"})" \
        R_WORLD_SOURCE="$CFG_WORLD_SOURCE" \
        R_MODULE_SQL="$module_sql_true" \
        R_GATES_ENABLED="$gates_true" \
        R_OVERLAY_98="$overlay98_true" \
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
    "selected_modules": lines("R_SELECTED_MODULES"),
    "off_modules": lines("R_OFF_MODULES"),
    "world_source": os.environ.get("R_WORLD_SOURCE", ""),
    "module_sql": boolean("R_MODULE_SQL"),
    "gates_enabled": boolean("R_GATES_ENABLED"),
    "overlay_98_applied": boolean("R_OVERLAY_98"),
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

# Step 12 of the original: the playerbot configuration. The bots module reads aiplayerbot.conf beside mangosd.conf and
# tortoise_bots.conf from etc/modules; a missing file stops the world at start, so both are checked here.
playerbot_config() {
    if [[ "$CFG_BOTS" == "off" ]]; then
        step_skipped "12: Playerbot Configuration" "bots is off"
        return 0
    fi
    step_header "12: Playerbot Configuration"
    stage_module_configs "TortoiseBots" "$CFG_BOTS_DIR"
    # The bots module reads aiplayerbot.conf beside mangosd.conf and tortoise_bots.conf from etc/modules; a
    # missing file stops the world at start, so both are checked here. An edited aiplayerbot.conf is kept.
    local ai_dist="$CFG_BOTS_DIR/ai/playerbot/aiplayerbot.conf.dist.in"
    local ai_live="$CFG_SERVER_DIR/etc/aiplayerbot.conf"
    if [[ ! -f "$ai_live" ]]; then
        [[ -f "$ai_dist" ]] || die "bots: template not found, cannot place aiplayerbot.conf: $ai_dist"
        cp -f "$ai_dist" "$ai_live" || die "Failed to place aiplayerbot.conf from $ai_dist"
        note "Staged TortoiseBots config: etc/aiplayerbot.conf"
    fi
    [[ -f "$CFG_SERVER_DIR/etc/modules/tortoise_bots.conf" ]] || die "bots: etc/modules/tortoise_bots.conf is missing; the world would wait at start with nothing on screen. Check that bots_dir has conf/tortoise_bots.conf.dist."
    ok "Playerbot configuration is in place."
}

# Step 14 of the original creates the runtime folders. Here step 09 created logs, etc/modules and bin/modules already
# (the boot gate of 13b needs them), so this step verifies and creates what is still missing.
runtime_directories() {
    step_header "14: Runtime Application Directory Factory"
    echo "Verifying the runtime directories in the server root..."
    local rel folder
    for rel in logs etc/modules bin/modules; do
        folder="$CFG_SERVER_DIR/$rel"
        if [[ -d "$folder" ]]; then
            sub "Directory already exists (created in step 09): $folder"
        else
            mkdir -p "$folder" || die "Failed to create runtime directory: $folder"
            sub "Created runtime directory: $folder"
        fi
    done
    ok "Runtime directories are in place."
}

layout_server() {
    step_header "09: Installation and directory restructuring"
    if ! mkdir -p \
        "$CFG_SERVER_DIR/bin" \
        "$CFG_SERVER_DIR/etc" \
        "$CFG_SERVER_DIR/logs" \
        "$CFG_SERVER_DIR/etc/modules" \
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

    # mangosd loads every library in bin/modules: a module switched off since the last install must not stay there.
    local keep_names=() lib stale entry
    if (( ${#SELECTED_MODULES[@]} > 0 )); then
        for entry in "${SELECTED_MODULES[@]}"; do
            if ! lib="$(find_module_library "$entry")"; then
                die "Selected module library not found (build first, or omit --no-build): $entry"
            fi
            keep_names+=("$(basename "$lib")")
        done
    fi
    if [[ "$CFG_BOTS" == "dynamic" ]]; then
        keep_names+=("libTortoiseBots.so")
    fi
    for stale in "$CFG_SERVER_DIR/bin/modules"/*.so "$CFG_SERVER_DIR/bin/modules"/*.dll; do
        [[ -e "$stale" ]] || continue
        if (( ${#keep_names[@]} == 0 )) || ! in_list "$(basename "$stale")" "${keep_names[@]}"; then
            rm -f "$stale"
            note "Removed module library not selected any more: $(basename "$stale")"
        fi
    done
    if (( ${#SELECTED_MODULES[@]} > 0 )); then
        for entry in "${SELECTED_MODULES[@]}"; do
            stage_module "$entry"
        done
    fi
    if [[ "$CFG_BOTS" == "dynamic" ]]; then
        stage_bots_dynamic_module
    fi
    step_header "10: Configuration Injection & Tuning"
    if (( ${#SELECTED_MODULES[@]} > 0 )); then
        for entry in "${SELECTED_MODULES[@]}"; do
            stage_module_configs "$entry" "$CFG_SOURCE_DIR/modules/$entry"
        done
    fi
    note "Note: Windows runtime DLLs (libcrypto, libssl, libmariadb, zlib1) are not staged on Linux."

    local mangosd_template="" t
    for t in "$CFG_BUILD_DIR/src/mangosd/mangosd.conf.dist" \
             "$CFG_BUILD_DIR/bin/Release/mangosd.conf.dist" \
             "$CFG_SOURCE_DIR/bin/Release/mangosd.conf.dist" \
             "$CFG_SOURCE_DIR/src/mangosd/mangosd.conf.dist"; do
        if [[ -f "$t" ]]; then mangosd_template="$t"; break; fi
    done
    local realmd_template="$CFG_SOURCE_DIR/src/realmd/realmd.conf.dist.in"
    if [[ ! -f "$mangosd_template" ]]; then
        die "mangosd config template not found (run CMake configure without --no-build). Tried: $CFG_BUILD_DIR/src/mangosd/mangosd.conf.dist; $CFG_BUILD_DIR/bin/Release/mangosd.conf.dist; $CFG_SOURCE_DIR/bin/Release/mangosd.conf.dist; $CFG_SOURCE_DIR/src/mangosd/mangosd.conf.dist"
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
        step_skipped "13: Configuring local realmlist DB options..." "--no-db"
        return 0
    fi
    step_header "13: Configuring local realmlist DB options..."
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
        step_skipped "13c: First Account" "--no-db"
        ACCOUNT_STATUS="skipped (--no-db)"
        return 0
    fi
    if [[ -z "$CFG_FIRST_ACCOUNT_USERNAME" ]]; then
        step_skipped "13c: First Account" "first_account.username is empty"
        ACCOUNT_STATUS="skipped (empty username)"
        return 0
    fi
    step_header "13c: First Account"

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
    if (( ${#SELECTED_MODULES[@]} > 0 )); then
        local entry
        for entry in "${SELECTED_MODULES[@]}"; do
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
    printf 'Modules: %d selected, %d off\n' "${#SELECTED_MODULES[@]}" "${#OFF_MODULES[@]}"
    printf 'World source: %s\n' "$CFG_WORLD_SOURCE"
    printf 'World port: %s; Realm port: %s; SOAP port: %s\n' \
        "$CFG_PORT_WORLD" "$CFG_PORT_REALM" "$CFG_PORT_SOAP"
    printf 'Databases (%s@%s:%s): %s, %s, %s, %s\n' \
        "$CFG_DB_USER" "$CFG_DB_HOST" "$CFG_DB_PORT" \
        "$DB_WORLD" "$DB_CHARACTERS" "$DB_LOGON" "$DB_LOGS"
    if [[ -n "$CFG_FIRST_ACCOUNT_USERNAME" ]]; then
        printf 'Account username: %s (%s)\n' "$NORMALIZED_USERNAME" "$ACCOUNT_STATUS"
        if [[ -n "$GENERATED_PASSWORD" ]]; then
            # Shown once, never in install_console.log: written to the terminal only, not to the tee'd stdout.
            if [[ -w /dev/tty ]] && { : >/dev/tty; } 2>/dev/null; then
                printf 'Generated password: %s\n' "$GENERATED_PASSWORD" > /dev/tty
                printf 'Generated password: shown on the terminal, not kept in install_console.log; file: %s/testlab.account.txt\n' "$CFG_SERVER_DIR"
            else
                printf 'Generated password: not shown (no terminal); read it in %s/testlab.account.txt\n' "$CFG_SERVER_DIR"
            fi
            printf 'Password file: %s/testlab.account.txt\n' "$CFG_SERVER_DIR"
        fi
    else
        printf 'Account: skipped (first_account.username empty)\n'
    fi
    printf 'Server dir: %s\n' "$CFG_SERVER_DIR"
    if (( ${#GATE_NAMES[@]} > 0 )); then
        show_gate_table
    elif [[ "$GATES_ON" != "1" ]]; then
        printf 'Self-check: gates off (UNCHECKED install)\n'
    fi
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
        printf '  The servers are ALREADY RUNNING (realmd pid %s on realm port %s, mangosd pid %s on world port %s): do not start them a second time, the ports are taken.\n' \
            "$REALMD_PID" "$CFG_PORT_REALM" "$MANGOSD_PID" "$CFG_PORT_WORLD"
        printf '  Stop them by pid, never by image name: kill %s %s\n' "$REALMD_PID" "$MANGOSD_PID"
    else
        printf '  Before starting them, check that the ports are free (ss -ltn | grep -E ":(%s|%s) "); a busy port means a server is already running.\n' \
            "$CFG_PORT_REALM" "$CFG_PORT_WORLD"
        printf '  cd "%s/bin" && ./realmd -c ../etc/realmd.conf & ./mangosd -c ../etc/mangosd.conf &\n' \
            "$CFG_SERVER_DIR"
    fi
    printf '  Logs: %s/logs (installer logs: installer-realmd.log, installer-mangosd.log)\n' \
        "$CFG_SERVER_DIR"
    printf '  Reconnect with the configured realm %s on port %s.\n' \
        "$CFG_REALM_NAME" "$CFG_PORT_WORLD"
}

# Step 01 of the original: the client data is checked at the start, before anything is built (see Install-Testlab.ps1).
show_client_data_check() {
    step_header "01: Client Data Verification"
    echo "Verifying the client data..."
    if [[ "$CFG_EXTRACT_ENABLED" == "1" && "$NO_EXTRACT" != "1" ]]; then
        local data_folder="$CFG_CLIENT_DIR/Data" mpq_count
        mpq_count="$(find "$data_folder" -maxdepth 1 -type f -iname '*.mpq' 2>/dev/null | wc -l)"
        (( mpq_count > 0 )) || die "No .MPQ archives in the client Data folder: $data_folder"
        sub "client folder: $CFG_CLIENT_DIR"
        sub "Data folder: $mpq_count MPQ archives"
        local required
        for required in dbc.mpq patch.mpq; do
            if [[ -z "$(find "$data_folder" -maxdepth 1 -type f -iname "$required" 2>/dev/null | head -1)" ]]; then
                die "Required client archive missing in $data_folder: $required"
            fi
        done
        ok "Client archives present (dbc.MPQ, patch.MPQ)."
    else
        skip_line "Client archives not checked: extraction is off (extract.enabled=false or --no-extract), the extracted data is used as it is."
    fi
    if [[ -d "$CFG_DATA_DIR" ]]; then
        sub "existing data layout $CFG_DATA_DIR: dbc=$(count_files "$CFG_DATA_DIR/dbc") maps=$(count_files "$CFG_DATA_DIR/maps") vmaps=$(count_files "$CFG_DATA_DIR/vmaps") mmaps=$(count_files "$CFG_DATA_DIR/mmaps") (complete: dbc=158 maps=2805 vmaps=6940 mmaps=2029)"
    else
        sub "existing data layout: none yet at $CFG_DATA_DIR"
    fi
    skip_line "DBC SHA-256 blueprint: this installer has no DBC hash manifest for the client; the extraction counts above are the check."
    ok "Client data verified."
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

exec 3>&1
trap on_interrupt INT TERM HUP
# Console transcript (not for --check-only, which writes nothing): everything below is also kept in install_console.log.
if [[ "$CHECK_ONLY" != "1" ]]; then
    mkdir -p "$CFG_TESTLAB_ROOT"
    exec > >(tee >(sed -u 's/\x1b\[[0-9;]*m//g' >> "$CFG_TESTLAB_ROOT/install_console.log")) 2>&1
    echo "Transcript started, output file is $CFG_TESTLAB_ROOT/install_console.log"
fi
TIMING_FILE="$CFG_TESTLAB_ROOT/step_timings.tsv"
echo "Press Ctrl+C to stop; progress lines show what runs"
step_header "00: Starting variable definitions"
echo "Invoked as: setup-testlab.sh${INVOKED_ARGS:+ $INVOKED_ARGS}"
echo "Setting up variables"
preflight

if [[ -d "$CFG_SOURCE_DIR" ]]; then
    load_cpp_modules
fi
# On a fresh checkout the module list (and the per-module CMake flags) is resolved again after the clone.
resolve_module_selection
test_world_preflight
compute_build_targets
print_preflight_summary
ok "Variables were set up."
if [[ "$CHECK_ONLY" != "1" ]]; then
    acquire_lock
    trap release_lock EXIT
fi
step_header "00b: Preflight"
echo "Verifying the tools and services this run depends on..."
sub "config: $CONFIG_PATH parsed, selection '$CFG_SELECTION' valid"
sub "python3: $PYTHON_BIN"
sub "git: $(command -v git || echo 'not found (needed only for repository operations)')"
sub "cmake: $(command -v cmake || echo 'not found (needed unless --no-build)')"
sub "mysql client: ${MYSQL_BIN:-not needed (--no-db)}"
sub "ports: world=$CFG_PORT_WORLD realm=$CFG_PORT_REALM soap=$CFG_PORT_SOAP (checked free before the start)"
ok "Preflight passed - the run has everything it needs."
show_client_data_check
step_header "02: Dependency Check"
echo "Verifying the build toolchain..."
sub "CMake generator: ${CFG_CMAKE_GENERATOR:-Unix Makefiles}"
sub "CMake: $(command -v cmake || echo 'not found (needed unless --no-build)')"
sub "pwsh: $(command -v pwsh || echo 'not found')"
ok "Dependencies verified."

if [[ "$CHECK_ONLY" == "1" ]]; then
    close_step
    printf '\n'
    note "CheckOnly: validation passed; no files were written."
    ok "Total pipeline run time: $(format_duration $(( $(date +%s%N) - PIPELINE_START_NS )))"
    exit 0
fi
step_header "03: Git Source Management"

ensure_repos
load_cpp_modules
if [[ "$CFG_SELECTION" == "cpp" || "$CFG_SELECTION" == "both" ]] && (( ${#CPP_MODULES[@]} == 0 )); then
    note "C++ module list (modules/COMPILES.txt) is empty; only core targets will be built."
fi
resolve_module_selection
if [[ "$MODULES_DEFERRED" == "1" ]]; then
    die "Selection 'all' could not discover modules after the repository step under $CFG_SOURCE_DIR/modules."
fi
sub "Modules selected (${#SELECTED_MODULES[@]}):"
wrap_list ${SELECTED_MODULES[@]+"${SELECTED_MODULES[@]}"}
if (( ${#OFF_MODULES[@]} > 0 )); then
    sub "Modules off (${#OFF_MODULES[@]}):"
    wrap_list "${OFF_MODULES[@]}"
fi
test_db_tools_present
ok "Database tools are present."
compute_build_targets

step_skipped "03b: Promoting sql/wip_updates" "not used by this installer: the sql/migrations of the database repo are applied in step 05"
environment_cleanup
prep_database
db_user_config
honor_tables
run_build
run_extraction
layout_server
invoke_bots_sql
playerbot_config
# The realmlist row must exist before the boot gate: mangosd refuses to start with an unknown realm id.
apply_logon_rows
invoke_server_gates
create_first_account
runtime_directories
step_skipped "15: SERVER LAUNCHER SCRIPTS" "Linux: realmd and mangosd are started by the commands in the summary"

if [[ "$CFG_START" == "1" && "$NO_START" == "0" ]]; then
    step_header "16: Starting realmd and mangosd"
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
        step_skipped "16: Starting realmd and mangosd" "start=false"
    else
        step_skipped "16: Starting realmd and mangosd" "--no-start"
    fi
fi

close_step
print_summary "PASS"
ok "Total pipeline run time: $(format_duration $(( $(date +%s%N) - PIPELINE_START_NS )))"
ok "Pipeline execution fully completed! Server environment is ready."
