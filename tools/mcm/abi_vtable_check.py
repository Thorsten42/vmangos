#!/usr/bin/env python3
"""MCM vtable gate: usage abi_vtable_check.py <core-root> [--allow FILE] [--quiet]

Fails (exit 1) when the virtual functions a strict class declares in its header differ from the vtable slots the committed ABI dump
(abi/layout-vmangos-1.12-msvc.txt) lists for that class, in either direction:
  header-only: declared `virtual` / `override` in the class body but no `vtable <Class>` slot `<Class>::<name>` in the dump
               (a virtual was added and the dump was not regenerated: the 1.72 InstanceData::AllowsMountAt case)
  dump-only:   a slot owned by the class in the dump that the header no longer declares.
The strict class list is MCM_ABI_STRICT_LIST in src/game/Mcm/abi_layout.h (the list abi_diff.py works with).

HEURISTIC, text-based (no compiler): comments, strings and preprocessor lines are stripped, the class body is found by brace matching,
and a member counts when its statement (at depth 1 of the body) contains the word `virtual`, `override` or `final` and a `(`; `~X` is {dtor}.
Overloads are compared as a multiset by name. Known blind spots: an implicit virtual destructor (a dtor slot is never reported dump-only), an override written without `virtual`/`override`/`final`, virtuals produced by
macros, a class declared under #if variants. Such false positives are allowed per entry in abi/vtable-check-allow.tsv (default path,
optional): `<Class><TAB><name><TAB>header|dump` (header = ignore a header-only finding, dump = ignore a dump-only finding), '#' comments.
A strict class with virtuals in the header but no vtable section in the dump is reported as header-only for every virtual.
"""
import os, re, sys
from collections import Counter

LAYOUT = 'abi/layout-vmangos-1.12-msvc.txt'
STRICT_H = 'src/game/Mcm/abi_layout.h'
ALLOW = 'abi/vtable-check-allow.tsv'
SCAN = ['src/game', 'src/shared', 'src/framework', 'src/scripts']


def strict_classes(text):
    m = re.search(r'#define\s+MCM_ABI_STRICT_LIST\(X\)(.*?)(?:\n(?!\s)|\Z)', text, re.S)
    return re.findall(r'X\((\w+)\)', m.group(1)) if m else []


def parse_dump_vtables(text):
    """{class: Counter(name)} of the slots a class owns (slot N Owner::name)."""
    res, cur = {}, None
    for l in text.replace('\r\n', '\n').split('\n'):
        m = re.match(r'vtable (\w+)\s*$', l)
        if m: cur = m.group(1); res[cur] = Counter(); continue
        if l and not l.startswith(' '): cur = None; continue
        m = re.match(r'\s+slot \d+ (\w+)::(\S+)', l)
        if m and cur and m.group(1) == cur: res[cur][m.group(2)] += 1
    return res


def strip_noise(src):
    src = re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m.group(0)), src, flags=re.S)
    src = re.sub(r'//[^\n]*', '', src)
    src = re.sub(r'"(?:\\.|[^"\\\n])*"', '""', src)
    src = re.sub(r"'(?:\\.|[^'\\\n])+'", "' '", src)
    return re.sub(r'^[ \t]*#[^\n]*(?:\\\n[^\n]*)*', '', src, flags=re.M)


def class_bodies(src, name):
    """Bodies (text between the braces) of every definition `class|struct <name> [: bases] {` in src."""
    out = []
    for m in re.finditer(r'\b(?:class|struct)\s+(?:\w+\s+)?' + re.escape(name) + r'\b\s*(?:final\s*)?([:{;])', src):
        if m.group(1) == ';': continue
        i = src.find('{', m.start())
        if i < 0: continue
        if m.group(1) == ':' and ';' in src[m.end():i]: continue
        d, j = 0, i
        while j < len(src):
            c = src[j]
            if c == '{': d += 1
            elif c == '}':
                d -= 1
                if d == 0: break
            j += 1
        out.append(src[i + 1:j])
    return out


def body_virtuals(body):
    """Splits a class body into depth-1 statements: ended by ';' or by the '}' closing an inline body."""
    stmts, d, cur = [], 0, []
    for c in body:
        if c == '{':
            if d == 0: cur.append(' {} ')  # keep a marker so `X() {}` ends a statement
            d += 1
            continue
        if c == '}':
            d -= 1
            if d == 0:
                s = ''.join(cur)
                # an inline function body ends the statement; an initializer `= {..};` keeps going to ';'
                if re.search(r'\)\s*(?:const|override|final|noexcept|\s)*(?::[^;{}]*)?\s*\{\}\s*$', s): stmts.append(s); cur = []
            continue
        if d > 0: continue
        if c == ';': stmts.append(''.join(cur)); cur = []
        else: cur.append(c)
    if ''.join(cur).strip(): stmts.append(''.join(cur))
    res = Counter()
    for s in stmts:
        s = re.sub(r'\b(?:public|private|protected)\s*:', ' ', s).strip()
        if '(' not in s or not re.search(r'\b(?:virtual|override|final)\b', s): continue
        head = s.split('(', 1)[0]
        if re.search(r'\boperator\b', head): continue
        m = re.search(r'(~?\w+)\s*$', head)
        if m: res['{dtor}' if m.group(1).startswith('~') else m.group(1)] += 1
    return res


def header_virtuals(root, name):
    """Counter of virtual names of class `name`, from the first header/source under SCAN that defines it with a body; None if none."""
    best = None
    for sub in SCAN:
        for dp, _, fs in os.walk(os.path.join(root, sub)):
            for f in fs:
                if not f.endswith(('.h', '.hpp')): continue
                try: raw = open(os.path.join(dp, f), encoding='utf-8', errors='replace').read()
                except OSError: continue
                if name not in raw: continue
                for b in class_bodies(strip_noise(raw), name):
                    v = body_virtuals(b)
                    if best is None or sum(v.values()) > sum(best.values()): best = v
    return best


def parse_allow(text):
    res = set()
    for l in (text or '').split('\n'):
        l = l.split('#', 1)[0].strip()
        p = l.split('\t')
        if len(p) == 3 and p[2].strip() in ('header', 'dump'): res.add((p[0].strip(), p[1].strip(), p[2].strip()))
    return res


def compare(classes, dump, headers, allow=frozenset()):
    """headers: {class: Counter or None}. Returns the list of finding strings."""
    out = []
    for c in classes:
        h = headers.get(c)
        if h is None: continue
        d = dump.get(c, Counter())
        for n in sorted(set(h) | set(d)):
            if h[n] > d[n] and (c, n, 'header') not in allow:
                out.append('%s::%s: declared virtual in the header (%d) but %d slot(s) in the dump' % (c, n, h[n], d[n]))
            elif d[n] > h[n] and n != '{dtor}' and (c, n, 'dump') not in allow:
                out.append('%s::%s: %d slot(s) in the dump but the header declares %d' % (c, n, d[n], h[n]))
    return out


def main(argv):
    args = [a for a in argv if not a.startswith('--')]
    quiet = '--quiet' in argv
    root = args[0] if args else '.'
    allow_path = os.path.join(root, ALLOW)
    if '--allow' in argv: allow_path = argv[argv.index('--allow') + 1]; args = [a for a in args if a != allow_path]
    rd = lambda p: open(os.path.join(root, p), encoding='utf-8').read()
    classes = strict_classes(rd(STRICT_H))
    dump = parse_dump_vtables(rd(LAYOUT))
    allow = parse_allow(open(allow_path, encoding='utf-8').read()) if os.path.exists(allow_path) else set()
    headers = {c: header_virtuals(root, c) for c in classes}
    res = compare(classes, dump, headers, allow)
    if not quiet:
        miss = [c for c in classes if headers[c] is None]
        if miss: print('note: no class body found for: ' + ', '.join(miss))
    for f in res: print('VTABLE MISMATCH ' + f)
    print('vtable gate: %s (%d strict classes checked)' % ('FAIL, %d finding(s); regenerate the dump (abi_dump.py) or allow-list' % len(res) if res else 'ok', sum(1 for c in classes if headers[c] is not None)))
    return 1 if res else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
