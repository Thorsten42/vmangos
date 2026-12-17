#!/usr/bin/env python3
"""MCM API gate for ELF/Mach-O builds (Linux): usage api_check_nm.py <mcm_exports.def> <mangosd binary> <module.so>... [--nm nm]

The core links with -rdynamic there, so a module binds to ANY core symbol and the loader refuses nothing. This reads, per module,
`nm -D --undefined-only` (demangled), keeps the symbols the core really defines (`nm -D --defined-only` of mangosd) and names each one
whose `Class::Method` is not an entry of the export list (src/mangosd/mcm_exports.def). The def holds MSVC-decorated names; they are reduced to the same
`Class::Method` form (template arguments, parameters and return types dropped), so overloads compare as one name. Exit 1 when a
module reaches past the frozen API.
"""
import re, subprocess, sys


def key_from_msvc(sym):
    s = sym.strip()
    if not s.startswith('?'): return s
    m = re.match(r'\?(\w+)@\?\$(\w+)@', s)       # a member of a class template instance: ?Name@?$Tmpl@<args>@@...
    if m: return m.group(2) + '::' + m.group(1)
    if s.startswith('??_') : # vtables, RTTI, dtors with flags: reduce to the class
        m = re.match(r'\?\?_\w([\w$]+)@@', s)
        return (m.group(1) + '::<' + s[2:4] + '>') if m else s
    special = None
    body = s[1:]
    if body.startswith('?'):
        code = body[1]
        body = body[2:]
        if code == '$': special = 'T'            # a template function: ??$Name@<args>@@@Scope@@...
        elif code == '0': special = 'ctor'
        elif code == '1': special = 'dtor'
        else: special = 'op'
    if special == 'T':
        name, _, rest = body.partition('@')
        tail = rest.split('@@@', 1)
        scopes = tail[1].split('@@', 1)[0].split('@') if len(tail) > 1 else []
        return '::'.join(list(reversed([x for x in scopes if x])) + [name])
    parts = body.split('@@', 1)[0].split('@')
    parts = [x for x in parts if x]
    if special == 'ctor': return '::'.join(list(reversed(parts)) + [parts[0]])
    if special == 'dtor': return '::'.join(list(reversed(parts)) + ['~' + parts[0]])
    if special == 'op': return '::'.join(list(reversed(parts)) + ['operator'])
    return '::'.join(list(reversed(parts[1:])) + [parts[0]])


def key_from_demangled(d):
    d = d.strip()
    # drop template arguments (nested), then the parameter list and anything after, then a leading return type
    out, depth = '', 0
    for ch in d:
        if ch == '<': depth += 1; continue
        if ch == '>': depth = max(0, depth - 1); continue
        if depth == 0: out += ch
    i = out.find('(')
    if i >= 0: out = out[:i]
    out = out.strip()
    if ' ' in out: out = out.rsplit(' ', 1)[1]
    if out.startswith('operator'): return out
    if '::operator' in out: return out[:out.index('::operator')] + '::operator'
    return out


def nm(tool, flags, path):
    r = subprocess.run([tool, '-D', '-C'] + flags + [path], capture_output=True, text=True)
    res = []
    for ln in r.stdout.splitlines():
        m = re.match(r'^\s*(?:[0-9a-fA-F]+)?\s*[A-Za-z]\s+(.*)$', ln) or re.match(r'^\s*[A-Za-z]\s+(.*)$', ln)
        if m: res.append(m.group(1))
    return res


def main():
    a = sys.argv[1:]
    tool = 'nm'
    if '--nm' in a:
        i = a.index('--nm'); tool = a[i + 1]; del a[i:i + 2]
    if len(a) < 3: print(__doc__); return 2
    defn, core, mods = a[0], a[1], a[2:]
    api = set()
    for ln in open(defn, encoding='utf-8', errors='replace'):
        if ln.startswith('    '):
            api.add(key_from_msvc(re.sub(r'\s+DATA\s*$', '', ln.strip())))
    core_defined = {key_from_demangled(x) for x in nm(tool, ['--defined-only'], core)}
    bad = 0
    for m in mods:
        und = {key_from_demangled(x) for x in nm(tool, ['--undefined-only'], m)}
        miss = sorted(k for k in und if k in core_defined and k not in api and '::' in k)
        if miss:
            bad = 1
            print('module_api_check: %s asks the core for %d name%s the export list does not list:' % (m, len(miss), '' if len(miss) == 1 else 's'))
            for k in miss[:50]: print('  ' + k)
    print('module_api_check (nm): %s' % ('FAIL' if bad else 'every core symbol the modules bind to is in the export list'))
    return bad


if __name__ == '__main__':
    sys.exit(main())
