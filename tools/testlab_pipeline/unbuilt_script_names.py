#!/usr/bin/env python3
"""Writes SQL that clears the script names which only a module NOT built into this install registers.

A world whose data names a module's script ('boss_lucifron') logs "No script found for script_name" when that module is not built.
The names come from the module sources: every name a module registers (Name = "x", Script("x"), AddScript("x"), Register...("x")), minus every
string literal under src/ (names the core and the legacy scripts register) and minus the names the built modules register.
Only the tables ScriptMgr::LoadScriptNames reads are touched; a table or column that does not exist is skipped.

usage: unbuilt_script_names.py --core-dir <core> --built mod-a,mod-b --out <file.sql> [--list]
"""
import argparse
import os
import re
import sys

REGISTER = re.compile(r'(?:\bName\s*=\s*|\b\w*Script\(\s*|\bAddScript\(\s*|\bRegister\w*\(\s*)"([A-Za-z0-9_]+)"')
LITERAL = re.compile(r'"([A-Za-z][A-Za-z0-9_]*)"')
TABLES = ("areatrigger_template", "creature_template", "gameobject_template", "scripted_event_id",
          "spell_template", "map_template", "item_template")


def _sources(root):
    for base, dirs, files in os.walk(root):
        dirs[:] = [d for d in dirs if d not in (".git", "build")]
        for name in files:
            if name.endswith((".cpp", ".h", ".hpp", ".inl")):
                yield os.path.join(base, name)


COMMENTS = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)


def _read(path):
    with open(path, encoding="utf-8", errors="replace") as handle:
        return COMMENTS.sub("", handle.read())


def module_names(module_dir, pattern):
    found = set()
    for path in _sources(module_dir):
        found.update(pattern.findall(_read(path)))
    return found


def core_literals(core_dir):
    found = set()
    for path in _sources(os.path.join(core_dir, "src")):
        found.update(LITERAL.findall(_read(path)))
    return found


def unbuilt_names(core_dir, built):
    modules_dir = os.path.join(core_dir, "modules")
    keep = set(core_literals(core_dir))
    registered = set()
    for entry in sorted(os.listdir(modules_dir)):
        path = os.path.join(modules_dir, entry)
        if not os.path.isdir(path) or not os.path.isdir(os.path.join(path, "src")):
            continue
        names = module_names(path, REGISTER)
        if entry in built:
            keep.update(module_names(path, LITERAL))
        else:
            registered.update(names)
    return sorted(registered - keep)


def build_sql(names):
    lines = ["-- script names registered only by modules that are not built into this install (unbuilt_script_names.py)"]
    if not names:
        lines.append("SELECT 'no unbuilt module script names' AS note;")
        return "\n".join(lines) + "\n"
    in_list = ",".join("'" + n + "'" for n in names)
    for table in TABLES:
        update = "UPDATE `%s` SET `script_name` = '' WHERE `script_name` IN (%s)" % (table, in_list)
        guard = ("SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = '%s' "
                 "AND COLUMN_NAME = 'script_name'" % table)
        lines.append("SET @stmt = IF((%s) > 0, '%s', 'SELECT 1');" % (guard, update.replace("'", "''")))
        lines.append("PREPARE st FROM @stmt; EXECUTE st; DEALLOCATE PREPARE st;")
    return "\n".join(lines) + "\n"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--core-dir", required=True)
    ap.add_argument("--built", default="")
    ap.add_argument("--out", required=True)
    ap.add_argument("--list", action="store_true", help="print the names")
    args = ap.parse_args(argv)
    built = {item for item in args.built.split(",") if item}
    names = unbuilt_names(args.core_dir, built)
    with open(args.out, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(build_sql(names))
    if args.list:
        print("\n".join(names))
    print("unbuilt module script names: %d" % len(names))
    return 0


if __name__ == "__main__":
    sys.exit(main())
