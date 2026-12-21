#!/usr/bin/env python3
"""Move a world between "module C++ scripts" and "EventAI rows" for the module-owned creature names.

The rows package clears creature_template.script_name for creatures whose rows replace a script;
each module's own SQL (modules/<m>/data/sql/world/*.sql) gives the name back with a guarded
UPDATE ... AND script_name = ''.  This tool reads exactly those statements (single source of truth)
and sets or clears the names per module, idempotently.  Python 3 stdlib only.

  module_script_names.py {status|set|clear} (--module <folder> ... | --all) --db <world>
        [--host H --port P --user U --mysql <exe>] [--dry-run] [--server-dir <dir>] [--repo <core>]

The password comes only from the environment (MYSQL_PWD, or MCM_DB_PASSWORD), never the command line.
Exit codes: 0 ok, 2 usage/parse/connection error, 3 conflict (nothing written).
"""
import argparse
import glob
import os
import re
import subprocess
import sys

EXIT_OK, EXIT_ERROR, EXIT_CONFLICT = 0, 2, 3

_STMT = re.compile(
    r"UPDATE\s+`?creature_template`?\s+SET\s+(?P<set>[^;]*?)\s+WHERE\s+`?entry`?\s*"
    r"(?:=\s*(?P<one>\d+)|IN\s*\((?P<many>[\d\s,]+)\))\s+AND\s+`?script_name`?\s*=\s*''\s*;",
    re.IGNORECASE | re.DOTALL)
_NAME = re.compile(r"`?script_name`?\s*=\s*'([A-Za-z0-9_]+)'", re.IGNORECASE)
_GUARDED = re.compile(r"UPDATE\s+`?creature_template`?[^;]*AND\s+`?script_name`?\s*=\s*''", re.IGNORECASE | re.DOTALL)


def _strip_comments(text):
    return "\n".join(l for l in text.splitlines() if not l.lstrip().startswith("--"))


def parse_sql_text(text, label="<text>"):
    """Return [(entry, name)] from the guarded creature_template restore statements of one file.

    Unguarded statements (unconditional bindings) and other tables are not restorable and are ignored;
    a guarded creature_template statement that does not parse is an error, never a skip."""
    text = _strip_comments(text)
    pairs = []
    for raw in re.split(r";", text):
        stmt = raw.strip()
        if not stmt:
            continue
        stmt += ";"
        if not _GUARDED.search(stmt):
            continue
        m = _STMT.fullmatch(stmt)
        n = _NAME.search(m.group("set")) if m else None
        if not m or not n:
            raise ValueError("%s: unparsable script_name statement: %s" % (label, stmt[:120]))
        ids = [int(m.group("one"))] if m.group("one") else [int(x) for x in m.group("many").replace(" ", "").split(",") if x]
        pairs.extend((i, n.group(1)) for i in ids)
    return pairs


def load_pairs(repo):
    """{module folder: [(entry, name)]} from modules/*/data/sql/world/*script_name*.sql."""
    out = {}
    for path in sorted(glob.glob(os.path.join(repo, "modules", "*", "data", "sql", "world", "*script_name*.sql"))):
        module = os.path.relpath(path, os.path.join(repo, "modules")).split(os.sep)[0]
        with open(path, "r", encoding="utf-8", newline="") as fh:
            pairs = parse_sql_text(fh.read(), path)
        if pairs:
            out.setdefault(module, []).extend(pairs)
    return out


def clear_sql(entry, name):
    return "UPDATE `creature_template` SET `script_name` = '' WHERE `entry` = %d AND `script_name` = '%s';" % (entry, name)


def set_sql(entry, name):
    return "UPDATE `creature_template` SET `script_name` = '%s' WHERE `entry` = %d AND `script_name` = '';" % (name, entry)


def write_batch(action, pairs):
    f = clear_sql if action == "clear" else set_sql
    return ["START TRANSACTION;"] + [f(e, n) for e, n in pairs] + ["COMMIT;"]


def classify(pairs, rows):
    """rows: {entry: (script_name, ai_name)} -> [(entry, name, state, ai_name)]; state cpp|rows|conflict|missing."""
    res = []
    for e, n in pairs:
        if e not in rows:
            res.append((e, n, "missing", ""))
            continue
        cur, ai = rows[e]
        res.append((e, n, "cpp" if cur == n else "rows" if cur == "" else "conflict", ai))
    return res


class MysqlExecutor:
    """Runs SQL through the mysql client; the password is only in the child's environment."""

    def __init__(self, mysql, host, port, user, db):
        self.base = [mysql, "-h", host, "-P", str(port), "-u", user, "-N", "-B", db]

    def _run(self, sql):
        env = dict(os.environ)
        pw = os.environ.get("MYSQL_PWD") or os.environ.get("MCM_DB_PASSWORD")
        if pw:
            env["MYSQL_PWD"] = pw
        r = subprocess.run(self.base + ["-e", sql], capture_output=True, text=True, env=env)
        if r.returncode != 0:
            raise RuntimeError("mysql failed: " + r.stderr.strip())
        return r.stdout

    def query(self, sql):
        return [l.split("\t") for l in self._run(sql).splitlines() if l]

    def execute(self, sql):
        self._run(sql)


def _ids(pairs):
    return ",".join(str(e) for e in sorted({e for e, _ in pairs}))


def _fetch(ex, pairs):
    ids = _ids(pairs)
    rows = {int(r[0]): (r[1], r[2]) for r in ex.query(
        "SELECT entry, IFNULL(script_name,''), IFNULL(ai_name,'') FROM creature_template WHERE entry IN (%s);" % ids)}
    ev = {int(r[0]): int(r[1]) for r in ex.query(
        "SELECT creature_id, COUNT(*) FROM creature_ai_events WHERE creature_id IN (%s) GROUP BY creature_id;" % ids)}
    return rows, ev


def _module_present(server_dir, module):
    """True/False when it can be known from the server folder, else None."""
    if not server_dir or not os.path.isdir(server_dir):
        return None
    want = {module.lower(), module.lower().replace("-", "_")}
    for root, _dirs, files in os.walk(server_dir):
        for f in files:
            stem, ext = os.path.splitext(f.lower())
            if ext in (".dll", ".so") and (stem in want or (stem.startswith("lib") and stem[3:] in want)):
                return True
    return False


def main(argv=None, executor=None, out=None):
    out = out or sys.stdout
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("action", choices=["status", "set", "clear"])
    ap.add_argument("--module", action="append", default=[])
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--db")
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=3306)
    ap.add_argument("--user", default="mangos")
    ap.add_argument("--mysql", default=os.environ.get("MCM_MYSQL", "mysql"))
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--server-dir")
    ap.add_argument("--repo", default=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")))
    a = ap.parse_args(argv)

    def say(s=""):
        out.write(s + "\n")

    try:
        data = load_pairs(a.repo)
    except (ValueError, OSError) as e:
        say("ERROR: " + str(e))
        return EXIT_ERROR
    if a.all == bool(a.module):
        say("ERROR: give exactly one of --module <folder> (repeatable) or --all")
        return EXIT_ERROR
    mods = sorted(data) if a.all else a.module
    for m in mods:
        if m not in data:
            say("ERROR: module '%s' has no restorable script names (known: %s)" % (m, ", ".join(sorted(data))))
            return EXIT_ERROR

    if a.action != "status" and a.dry_run:
        for m in mods:
            say("-- %s" % m)
            for l in write_batch(a.action, data[m]):
                say(l)
        say("-- dry run: nothing executed")
        return EXIT_OK
    if not a.db:
        say("ERROR: --db <world database> is required")
        return EXIT_ERROR
    prefixes = [p for p in os.environ.get("MCM_SAFE_DB_PREFIXES", "").split(",") if p.strip()]
    if prefixes and not any(a.db == p.strip() or a.db.startswith(p.strip() + "_") for p in prefixes):
        say("ERROR: database '%s' does not start with a safe prefix (%s)" % (a.db, ",".join(prefixes)))
        return EXIT_ERROR

    ex = executor or MysqlExecutor(a.mysql, a.host, a.port, a.user, a.db)
    try:
        state = {m: classify(data[m], _fetch(ex, data[m])[0]) for m in mods}
        events = _fetch(ex, [p for m in mods for p in data[m]])[1]
    except (RuntimeError, OSError) as e:
        say("ERROR: " + str(e))
        return EXIT_ERROR

    if a.action == "status":
        for m in mods:
            present = _module_present(a.server_dir, m)
            say("%s%s" % (m, "" if present is None else "  (module binary %s)" % ("present" if present else "ABSENT")))
            for e, n, st, ai in state[m]:
                say("  %-9s %-9s %-18s ai_name=%-9s creature_ai_events=%d" % (e, st, n, ai or "-", events.get(e, 0)))
            if present is False and any(st == "cpp" for _e, _n, st, _a in state[m]):
                say("  WARNING: %s: script names are set but the module is absent; the boot logs "
                    "'No script found for script_name'. Run: module_script_names.py clear --module %s" % (m, m))
        return EXIT_CONFLICT if any(st == "conflict" for m in mods for _e, _n, st, _a in state[m]) else EXIT_OK

    bad = [(m, e, n, st) for m in mods for e, n, st, _a in state[m] if st in ("conflict", "missing")]
    if bad:
        for m, e, n, st in bad:
            say("CONFLICT: %s entry %d (%s): %s" % (m, e, n, st))
        say("nothing written")
        return EXIT_CONFLICT
    for m in mods:
        for e, n, st, ai in state[m]:
            if a.action == "clear" and ai != "EventAI" and st == "cpp":
                say("WARNING: %s entry %d has ai_name '%s', not EventAI: the rows will not run after the clear" % (m, e, ai))
    changed = 0
    for m in mods:
        present = _module_present(a.server_dir, m)
        if a.action == "set" and present is False:
            say("WARNING: %s binary not found in %s: the name would bind to upstream C++ or log 'No script found'" % (m, a.server_dir))
        todo = [(e, n) for e, n, st, _a in state[m] if st == ("cpp" if a.action == "clear" else "rows")]
        if todo:
            ex.execute("\n".join(write_batch(a.action, todo)))
        changed += len(todo)
        say("%s: %s %d of %d" % (m, a.action, len(todo), len(data[m])))
    say("changed %d; restart mangosd: script names are read at start-up" % changed)
    return EXIT_OK


if __name__ == "__main__":
    sys.exit(main())
