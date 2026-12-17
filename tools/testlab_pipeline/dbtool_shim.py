#!/usr/bin/env python3
"""Run a database-repo tool (tools/db/*.py) against the installer's configured MySQL server.

The conversion and gate tools of the database repository were written for one lab server: several
of them carry a fixed mysql client path and fixed connection arguments. This shim runs such a
tool unchanged in the same Python process and rewrites every mysql/mysqldump child-process call it
makes:

  * the client executable becomes the configured mysql / mysqldump;
  * every host, port, user and password argument is dropped and replaced by the configured
    host, port and user;
  * the password travels only in the child environment (MYSQL_PWD), never on a command line.

Configuration comes from the environment (set by the installer):
  DBSHIM_MYSQL, DBSHIM_MYSQLDUMP, DBSHIM_HOST, DBSHIM_PORT, DBSHIM_USER, DBSHIM_PASSWORD
  DBSHIM_TRACE=1 prints every rewritten command line (without any password) to stderr.

Usage: python dbtool_shim.py <tool.py> [tool arguments...]
       python dbtool_shim.py --self-test
"""
import os
import runpy
import subprocess
import sys

_ORIGINAL_POPEN = subprocess.Popen

# Options that take the value glued to the flag (-h127.0.0.1) or as the next argument (-h 127.0.0.1).
_SHORT_WITH_VALUE = ("-h", "-P", "-u")
_LONG_PREFIXES = ("--host=", "--port=", "--user=", "--password=")
_LONG_WITH_NEXT = ("--host", "--port", "--user")


def _client_kind(executable):
    base = os.path.basename(str(executable)).lower()
    if base.endswith(".exe"):
        base = base[:-4]
    if base == "mysql" or base == "mariadb":
        return "mysql"
    if base == "mysqldump" or base == "mariadb-dump":
        return "mysqldump"
    return ""


def _settings():
    return {
        "mysql": os.environ.get("DBSHIM_MYSQL", ""),
        "mysqldump": os.environ.get("DBSHIM_MYSQLDUMP", ""),
        "host": os.environ.get("DBSHIM_HOST", ""),
        "port": os.environ.get("DBSHIM_PORT", ""),
        "user": os.environ.get("DBSHIM_USER", ""),
        "password": os.environ.get("DBSHIM_PASSWORD", ""),
    }


def rewrite_args(args, settings):
    """Return the rewritten argument list for a mysql/mysqldump call, or None for other programs."""
    if isinstance(args, (str, bytes)) or not args:
        return None
    args = [str(a) for a in args]
    kind = _client_kind(args[0])
    if not kind:
        return None
    exe = settings.get(kind) or args[0]
    out = [exe]
    if settings.get("host"):
        out.append("--host=" + settings["host"])
    if settings.get("port"):
        out.append("--port=" + str(settings["port"]))
    if settings.get("user"):
        out.append("--user=" + settings["user"])
    i = 1
    while i < len(args):
        a = args[i]
        if a.startswith(_LONG_PREFIXES):
            i += 1
            continue
        if a in _LONG_WITH_NEXT:
            i += 2
            continue
        if a == "-p" or (a.startswith("-p") and not a.startswith("--")):
            # -pSECRET (the glued form; a bare -p would prompt) is dropped: the password goes in MYSQL_PWD.
            i += 1
            continue
        if a in _SHORT_WITH_VALUE:
            i += 2
            continue
        if len(a) > 2 and a[:2] in _SHORT_WITH_VALUE and not a.startswith("--"):
            i += 1
            continue
        out.append(a)
        i += 1
    return out


def _child_env(env, settings):
    merged = dict(os.environ if env is None else env)
    for key in list(merged.keys()):
        if key.startswith("DBSHIM_"):
            del merged[key]
    if settings.get("password"):
        merged["MYSQL_PWD"] = settings["password"]
    else:
        merged.pop("MYSQL_PWD", None)
    return merged


class ShimPopen(_ORIGINAL_POPEN):
    def __init__(self, args, *pargs, **kwargs):
        settings = _settings()
        new_args = rewrite_args(args, settings)
        if new_args is not None:
            if os.environ.get("DBSHIM_TRACE") == "1":
                sys.stderr.write("[dbtool_shim] " + " ".join(new_args) + "\n")
            kwargs["env"] = _child_env(kwargs.get("env"), settings)
            args = new_args
        super().__init__(args, *pargs, **kwargs)


def self_test():
    s = {"mysql": "X:/my/mysql.exe", "mysqldump": "X:/my/mysqldump.exe", "host": "db", "port": "3400",
         "user": "inst", "password": "pw"}
    cases = [
        (["C:/lab/mysql.exe", "-h127.0.0.1", "-P3317", "-umangos", "-pmangos", "-N", "-B", "w"],
         ["X:/my/mysql.exe", "--host=db", "--port=3400", "--user=inst", "-N", "-B", "w"]),
        (["mysql", "--host=a", "--port=1", "--user=b", "--default-character-set=utf8", "--database=w", "-N"],
         ["X:/my/mysql.exe", "--host=db", "--port=3400", "--user=inst", "--default-character-set=utf8", "--database=w", "-N"]),
        (["/usr/bin/mysqldump", "--host", "h", "--port", "1", "--user", "u", "--password=p", "--hex-blob", "db"],
         ["X:/my/mysqldump.exe", "--host=db", "--port=3400", "--user=inst", "--hex-blob", "db"]),
        (["mysql", "-h", "h", "-P", "9", "-u", "u", "-e", "SELECT 1"],
         ["X:/my/mysql.exe", "--host=db", "--port=3400", "--user=inst", "-e", "SELECT 1"]),
        (["mysql", "--max-allowed-packet=256M", "-D", "w"],
         ["X:/my/mysql.exe", "--host=db", "--port=3400", "--user=inst", "--max-allowed-packet=256M", "-D", "w"]),
    ]
    bad = 0
    for given, want in cases:
        got = rewrite_args(given, s)
        if got != want:
            bad += 1
            print("FAIL %r -> %r (want %r)" % (given, got, want))
    if rewrite_args(["python", "-h"], s) is not None:
        bad += 1
        print("FAIL a non-mysql program was rewritten")
    env = _child_env({"A": "1", "DBSHIM_PASSWORD": "pw"}, s)
    if env.get("MYSQL_PWD") != "pw" or "DBSHIM_PASSWORD" in env:
        bad += 1
        print("FAIL child environment")
    print("SELF-TEST PASS" if not bad else "SELF-TEST FAIL (%d)" % bad)
    return 1 if bad else 0


def main():
    if len(sys.argv) >= 2 and sys.argv[1] == "--self-test":
        return self_test()
    if len(sys.argv) < 2:
        sys.stderr.write(__doc__)
        return 2
    tool = os.path.abspath(sys.argv[1])
    if not os.path.isfile(tool):
        sys.stderr.write("dbtool_shim: tool not found: %s\n" % tool)
        return 2
    subprocess.Popen = ShimPopen
    sys.argv = [tool] + sys.argv[2:]
    sys.path.insert(0, os.path.dirname(tool))
    try:
        runpy.run_path(tool, run_name="__main__")
    except SystemExit as exc:
        code = exc.code
        if code is None:
            return 0
        if isinstance(code, int):
            return code
        sys.stderr.write(str(code) + "\n")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
