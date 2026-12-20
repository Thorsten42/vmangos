#!/usr/bin/env bash
# Hard stop of a testlab install (the normal stop is Ctrl+C in its window): kills the installer named in
# <testlab_root>/install_running.lock and everything it started (that PID and its descendants only, never by name),
# then removes the lock. Usage: stop-testlab.sh [--config FILE | --root DIR]
set -u
CONFIG="./testlab.config.json"
ROOT=""
while (( $# > 0 )); do
    case "$1" in
        --config) CONFIG="$2"; shift 2 ;;
        --root) ROOT="$2"; shift 2 ;;
        *) echo "usage: stop-testlab.sh [--config FILE | --root DIR]" >&2; exit 1 ;;
    esac
done
if [[ -z "$ROOT" ]]; then
    [[ -f "$CONFIG" ]] || { echo "ERROR: no --root given and the config file was not found: $CONFIG" >&2; exit 1; }
    ROOT="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["testlab_root"])' "$CONFIG")"
fi
LOCK="$ROOT/install_running.lock"
if [[ ! -f "$LOCK" ]]; then
    echo "No install is running here: there is no lock file at $LOCK"
    exit 0
fi
OWNER="$(sed -n 's/^Pid=\([0-9][0-9]*\).*/\1/p' "$LOCK" | head -n 1)"
[[ -n "$OWNER" ]] || { echo "ERROR: the lock file names no PID: $LOCK" >&2; exit 1; }
kill_tree() {
    local pid="$1" child
    for child in $(pgrep -P "$pid" 2>/dev/null); do kill_tree "$child"; done
    kill -TERM "$pid" 2>/dev/null || true
}
if kill -0 "$OWNER" 2>/dev/null; then
    kill_tree "$OWNER"
    sleep 1
    echo "Stopped the installer (PID $OWNER) and everything it started."
else
    echo "PID $OWNER is not running any more; only the lock is removed."
fi
rm -f "$LOCK"
echo "Lock removed: $LOCK"
