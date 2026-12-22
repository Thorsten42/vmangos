#!/usr/bin/env python3
"""Write a testlab.config.json for Install-Testlab.ps1 / setup-testlab.sh from command-line flags.

Non-interactive, Python 3 standard library only. The file is built from
testlab.config.example.json (same keys, nesting and types), so what is written is exactly
what the installers read. The database password is NEVER written (`database.password` stays
empty): both installers then read it from the environment variable MCM_DB_PASSWORD.

Example:
  python3 make_config.py --os windows --root D:/testlab --client-dir "D:/Client" \
      --vcpkg-dir D:/vcpkg --db-user root
"""
import argparse
import copy
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
EXAMPLE = os.path.join(HERE, "testlab.config.example.json")

SELECTIONS = ("all", "rows", "cpp", "mcm", "both")  # the installer's allowed list
BOTS = ("off", "static", "dynamic")
WORLD_SOURCES = ("pipeline", "dump", "stock")
DATA_MODES = ("copy", "link")
PREFIX_RE = re.compile(r"^[A-Za-z0-9_]+$")
MODULE_RE = re.compile(r"^[A-Za-z0-9_.-]+$")


class ConfigError(Exception):
    pass


def norm(path):
    """Forward slashes, no trailing slash (the installers accept both; JSON stays free of escapes)."""
    if path is None or path == "":
        return ""
    p = path.replace("\\", "/")
    return p.rstrip("/") if len(p) > 1 and not p.endswith(":/") else p


def join(root, name):
    return root + "/" + name if root else name


def load_example():
    with open(EXAMPLE, "r", encoding="utf-8") as fh:
        return json.load(fh)


def build(args):
    if args.selection not in SELECTIONS:
        raise ConfigError("selection must be one of: " + ", ".join(SELECTIONS))
    if args.bots not in BOTS:
        raise ConfigError("bots must be one of: " + ", ".join(BOTS))
    if args.world_source not in WORLD_SOURCES:
        raise ConfigError("world source must be one of: " + ", ".join(WORLD_SOURCES))
    if args.data_source_mode not in DATA_MODES:
        raise ConfigError("data source mode must be one of: " + ", ".join(DATA_MODES))
    if not PREFIX_RE.match(args.db_prefix):
        raise ConfigError("db prefix must match ^[A-Za-z0-9_]+$")
    off = [m.strip() for m in (args.modules_off or "").split(",") if m.strip()]
    for m in off:
        if not MODULE_RE.match(m):
            raise ConfigError("modules-off entry is not a module folder name: " + m)
    if off and args.selection != "all":
        raise ConfigError("--modules-off is used only with --selection all")
    if args.world_source in ("pipeline", "dump") and (
            args.selection in ("cpp", "mcm") or (args.selection == "all" and "mod-tortoise-db-scripts" in off)):
        raise ConfigError("The rows package needs mod-tortoise-db-scripts (it registers the condition types, target types and script commands the package uses). Use selection all, rows or both without modules.off for it, or world source stock for a world without the rows package.")
    if args.bots != "off" and not args.bots_dir:
        raise ConfigError("--bots " + args.bots + " needs --bots-dir (a TortoiseBots checkout containing src/)")
    if not args.root:
        raise ConfigError("--root is required")
    if not args.client_dir and not args.data_source:
        raise ConfigError("give --client-dir (extraction) or --data-source (an extracted data set)")
    if args.world_dump and args.world_dump_url:
        raise ConfigError("give --world-dump FILE or --world-dump-url, not both")
    if args.world_dump_url and not args.world_dump_sha256:
        raise ConfigError("--world-dump-url needs --world-dump-sha256")
    for flag, val in (("world", args.port_world), ("realm", args.port_realm), ("soap", args.port_soap)):
        if not 1 <= val <= 65535:
            raise ConfigError("port " + flag + " must be 1-65535")

    cfg = load_example()
    root = norm(args.root)
    cfg["testlab_root"] = root
    cfg["source"]["dir"] = norm(args.source_dir) or join(root, "core")
    cfg["source"]["repo_url"] = args.source_url or ""
    cfg["source"]["ref"] = args.source_ref
    cfg["db_repo"]["dir"] = norm(args.db_repo_dir) or join(root, "db")
    cfg["db_repo"]["repo_url"] = args.db_repo_url or ""
    cfg["db_repo"]["ref"] = args.db_repo_ref
    cfg["client_dir"] = norm(args.client_dir)
    cfg["data_dir"] = norm(args.data_dir)
    cfg["data_source"] = norm(args.data_source)
    cfg["data_source_mode"] = args.data_source_mode
    cfg["build_dir"] = norm(args.build_dir) or join(root, "build")
    cfg["server_dir"] = norm(args.server_dir) or join(root, "server")
    cfg["selection"] = args.selection
    cfg["modules"]["off"] = off
    cfg["bots"] = args.bots
    cfg["bots_dir"] = norm(args.bots_dir)
    db = cfg["database"]
    db["host"] = args.db_host
    db["port"] = args.db_port
    db["user"] = args.db_user
    db["password"] = ""  # never written; the installers fall back to MCM_DB_PASSWORD
    db["prefix"] = args.db_prefix
    db["mysql"] = norm(args.mysql)  # "" = found on PATH
    db["mysqldump"] = norm(args.mysqldump)
    db["world"]["source"] = args.world_source
    if args.world_source == "dump":
        db["world"]["dump"]["file"] = norm(args.world_dump)
        db["world"]["dump"]["url"] = args.world_dump_url or ""
        db["world"]["dump"]["sha256"] = args.world_dump_sha256 or ""
    elif args.world_source == "pipeline":
        if args.world_source_dump:
            db["world"]["pipeline"]["source_dump"] = norm(args.world_source_dump)
    cfg["backup"]["dir"] = join(root, "backups")
    cfg["ports"] = {"world": args.port_world, "realm": args.port_realm, "soap": args.port_soap}
    cfg["realm_name"] = args.realm_name
    cfg["vcpkg_dir"] = norm(args.vcpkg_dir)
    cfg["runtime_dll_dir"] = norm(args.runtime_dll_dir)
    cfg["start"] = not args.no_start
    if args.os == "linux":
        # no Windows-only values; the Linux twin resolves the tools on PATH and has no vcpkg
        cfg["vcpkg_dir"] = ""
        cfg["runtime_dll_dir"] = ""
    return cfg


def parser():
    p = argparse.ArgumentParser(description="Write a testlab.config.json (never a password; the installers read MCM_DB_PASSWORD).")
    p.add_argument("--os", choices=("windows", "linux"), required=True)
    p.add_argument("--selection", default="all", help="all|rows|cpp|mcm|both (default all; supported worlds: all and rows)")
    p.add_argument("--modules-off", default="", help="comma list of module folder names, selection all only")
    p.add_argument("--bots", default="off", help="off|static|dynamic")
    p.add_argument("--bots-dir", default="")
    p.add_argument("--root", help="install root (testlab_root)")
    p.add_argument("--source-dir", default="", help="core checkout (default <root>/core)")
    p.add_argument("--source-url", default="")
    p.add_argument("--source-ref", default="main")
    p.add_argument("--db-repo-dir", default="", help="database repo checkout (default <root>/db)")
    p.add_argument("--db-repo-url", default="")
    p.add_argument("--db-repo-ref", default="main")
    p.add_argument("--client-dir", default="", help="game client folder containing Data/")
    p.add_argument("--data-source", default="", help="an extracted data set (dbc, maps, vmaps, mmaps)")
    p.add_argument("--data-source-mode", default="copy", help="copy|link")
    p.add_argument("--data-dir", default="")
    p.add_argument("--build-dir", default="")
    p.add_argument("--server-dir", default="")
    p.add_argument("--vcpkg-dir", default="", help="vcpkg checkout (Windows; default: VCPKG_ROOT)")
    p.add_argument("--runtime-dll-dir", default="")
    p.add_argument("--db-host", default="127.0.0.1")
    p.add_argument("--db-port", type=int, default=3306)
    p.add_argument("--db-user", default="root")
    p.add_argument("--db-prefix", default="vmtest", help="prefix of the four databases the installer may drop")
    p.add_argument("--mysql", default="", help="mysql client path (default: PATH)")
    p.add_argument("--mysqldump", default="", help="mysqldump path (default: PATH)")
    p.add_argument("--world-source", default="dump", help="dump (default: the converted world dump, downloaded as a release asset unless --world-dump FILE is given)|stock (vmangos base + rows package)|pipeline (own-source mode)")
    p.add_argument("--world-dump-url", default="", help="URL of the converted world dump (needs --world-dump-sha256); default: sql/world-converted.source of the database repository")
    p.add_argument("--world-dump", default="", help="a local converted world dump (.sql/.sql.gz) instead of the download")
    p.add_argument("--world-dump-sha256", default="")
    p.add_argument("--world-source-dump", default="", help="source dump for the pipeline route when the source DB is absent")
    p.add_argument("--realm-name", default="vmtest")
    p.add_argument("--port-world", type=int, default=8085)
    p.add_argument("--port-realm", type=int, default=3724)
    p.add_argument("--port-soap", type=int, default=7878)
    p.add_argument("--no-start", action="store_true", help="start=false (installer does not launch the servers)")
    p.add_argument("--out", default="testlab.config.json")
    p.add_argument("--force", action="store_true", help="overwrite an existing --out file")
    return p


def main(argv=None):
    args = parser().parse_args(argv)
    try:
        if os.path.exists(args.out) and not args.force:
            raise ConfigError("refusing to overwrite " + args.out + " (use --force)")
        cfg = build(args)
    except ConfigError as exc:
        sys.stderr.write("make_config: " + str(exc) + "\n")
        return 2
    text = json.dumps(cfg, indent=2) + "\n"
    with open(args.out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(text)
    print("wrote " + os.path.abspath(args.out))
    print("note: database.password is left empty; set the environment variable MCM_DB_PASSWORD before running the installer.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
