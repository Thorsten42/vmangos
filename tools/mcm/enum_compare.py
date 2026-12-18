#!/usr/bin/env python3
"""Compare named enum values between a reference tree and this tree.

  python tools/mcm/enum_compare.py <reference-root> <our-root> [--allow allow.tsv]
                                   [--enum FILE:ENUM ...]

Default checked enums: src/game/Spells/SpellDefines.h:SpellAttributesCustom.
Exit 1 on any difference that is not listed in the allow-list.

Allow-list (tsv, '#' comments): ENUM<TAB>NAME<TAB>reason. An entry allows that
name to differ (value, or missing on one side) between the two trees.
"""
import os, re, sys

DEFAULT_ENUMS = ["src/game/Spells/SpellDefines.h:SpellAttributesCustom"]


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def parse_enum(text, name):
    """Return {enumerator: value} for `enum name { ... }` (values resolved in order)."""
    text = strip_comments(text)
    m = re.search(r"\benum\s+(?:class\s+)?" + re.escape(name) + r"\b[^{;]*\{(.*?)\}", text, flags=re.S)
    if not m:
        raise ValueError("enum %s not found" % name)
    values, env, nxt = {}, {}, 0
    for item in m.group(1).split(","):
        item = item.strip()
        if not item:
            continue
        if "=" in item:
            k, expr = (x.strip() for x in item.split("=", 1))
            expr = re.sub(r"\b(0[xX][0-9a-fA-F]+|\d+)[uUlL]+\b", r"\1", expr)
            expr = re.sub(r"\b[A-Za-z_]\w*\b", lambda t: str(env[t.group(0)]) if t.group(0) in env else t.group(0), expr)
            if re.search(r"[A-Za-z_]", re.sub(r"0[xX][0-9a-fA-F]+", "0", expr)):
                raise ValueError("cannot evaluate %s = %s" % (k, expr))
            v = eval(expr, {"__builtins__": {}})
        else:
            k, v = item, nxt
        values[k] = env[k] = v
        nxt = v + 1
    return values


def load_allow(path):
    allow = {}
    if path and os.path.exists(path):
        for line in open(path, encoding="utf-8"):
            line = line.rstrip("\n")
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            parts = line.split("\t")
            if len(parts) < 2:
                raise ValueError("bad allow-list line: %r" % line)
            allow[(parts[0], parts[1])] = parts[2] if len(parts) > 2 else ""
    return allow


def compare(ref_vals, our_vals, enum, allow):
    """Return (problems, used_allow_keys)."""
    problems, used = [], set()
    for k in sorted(set(ref_vals) | set(our_vals)):
        r, o = ref_vals.get(k), our_vals.get(k)
        if r == o:
            continue
        if (enum, k) in allow:
            used.add((enum, k))
            continue
        problems.append("%s::%s reference=%s ours=%s" % (
            enum, k, "missing" if r is None else hex(r), "missing" if o is None else hex(o)))
    return problems, used


def main(argv):
    args = argv[1:]
    allow_path, enums = None, []
    pos = []
    i = 0
    while i < len(args):
        if args[i] == "--allow":
            allow_path = args[i + 1]; i += 2
        elif args[i] == "--enum":
            enums.append(args[i + 1]); i += 2
        else:
            pos.append(args[i]); i += 1
    if len(pos) != 2:
        print(__doc__); return 2
    ref_root, our_root = pos
    allow = load_allow(allow_path)
    problems, used = [], set()
    for spec in (enums or DEFAULT_ENUMS):
        path, enum = spec.split(":")
        rv = parse_enum(open(os.path.join(ref_root, path), encoding="utf-8", errors="replace").read(), enum)
        ov = parse_enum(open(os.path.join(our_root, path), encoding="utf-8", errors="replace").read(), enum)
        p, u = compare(rv, ov, enum, allow)
        problems += p; used |= u
        print("%s: %d reference names, %d ours" % (enum, len(rv), len(ov)))
    for key in sorted(set(allow) - used):
        print("note: allow-list entry not needed: %s::%s" % key)
    for p in problems:
        print("DIFF " + p)
    print("enum_compare: %s" % ("FAIL" if problems else "ok"))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
