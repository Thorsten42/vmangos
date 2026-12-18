#!/usr/bin/env python3
"""MCM ABI classifier: usage abi_diff.py <core-root> [<old-ref>] [--layout NAME] [--quiet]

Compares the checked-in ABI artefacts of the working tree with those at <old-ref> (default: tag mcm-api-1.0 when it exists, else HEAD):
  src/mangosd/mcm_exports.def, abi/layout-vmangos-1.12-msvc.txt, abi/enums.txt, src/game/Mcm/McmCapabilities.inc
and prints one line:  ABI change: none | minor (2 exports, 1 hook) | MAJOR (Unit: m_x at 0x1A8 moved)
Pre-freeze corrections: abi/pre-freeze-corrections.txt (`<class> <minor> <reason>`) downgrades a layout MAJOR of that class to minor when <minor> equals the new MCM_API_MINOR; the file is refused (exit 2) once tag mcm-api-1.0 or abi/FROZEN exists.
Exit 1 when MCM_API_MAJOR / MCM_API_MINOR in src/game/Mcm/McmModuleInfo.h were not raised by at least the class of change found.
Rules: a removed or changed .def line, a changed strict class, a loose class whose existing members/slots moved, a changed or removed enum
value, a removed capability = MAJOR. An added export, capability, class, appended enum value, a loose class that only grew at the tail,
a strict... (strict classes never grow) = minor / none.
Exception (minor): a strict class whose size and old members are unchanged and that only gained named members (they fill padding;
modules built before leave that padding as garbage, so the core treats such members as advisory only). The end marker of an enum (its last enumerator, e.g. TOTAL_AURAS, MCM_HOOK_COUNT)
that is still last and only grew because values were appended before it = minor.
"""
import os, re, subprocess, sys

LAYOUT = 'abi/layout-vmangos-1.12-msvc.txt'
ENUMS = 'abi/enums.txt'
DEF = 'src/mangosd/mcm_exports.def'
CAPS = 'src/game/Mcm/McmCapabilities.inc'
INFO = 'src/game/Mcm/McmModuleInfo.h'
CORRECTIONS = 'abi/pre-freeze-corrections.txt'
FROZEN = 'abi/FROZEN'


class LayoutFinding(str):
    """A MAJOR finding about one layout class; .cls names the class so a pre-freeze correction can match it."""
    cls = None


def layout_finding(cls, text):
    f = LayoutFinding(text); f.cls = cls
    return f


def parse_corrections(t):
    """One entry per line: <class> <minor> <reason...>; '#' starts a comment. Returns [(class, minor, reason)]."""
    res = []
    for l in (t or '').split('\n'):
        l = l.split('#', 1)[0].strip()
        if not l: continue
        p = l.split(None, 2)
        if len(p) >= 2 and p[1].isdigit(): res.append((p[0], int(p[1]), p[2] if len(p) > 2 else ''))
    return res


def apply_corrections(major, entries, new_minor):
    """Split MAJOR findings into (still_major, corrected): a layout finding is corrected only when an entry names its class AND the new API minor.
    Returns also the list of (class, reason) that were used."""
    left, used = [], []
    for f in major:
        hit = next((e for e in entries if getattr(f, 'cls', None) == e[0] and e[1] == new_minor), None)
        if hit: used.append((hit[0], hit[2]))
        else: left.append(f)
    return left, used


def corrections_refused(root, entries):
    """The corrections file is only valid before the freeze: refuse it when tag mcm-api-1.0 exists or abi/FROZEN exists."""
    if not entries: return None
    if git(root, 'rev-parse', '--verify', '-q', 'refs/tags/mcm-api-1.0')[0] == 0:
        return 'tag mcm-api-1.0 exists: %s must be deleted (pre-freeze corrections are over)' % CORRECTIONS
    if os.path.exists(os.path.join(root, FROZEN)):
        return '%s exists: %s must be deleted (pre-freeze corrections are over)' % (FROZEN, CORRECTIONS)
    return None


def git(root, *args):
    r = subprocess.run(['git', '-C', root] + list(args), capture_output=True, text=True)
    return r.returncode, r.stdout


def at_ref(root, ref, path):
    rc, out = git(root, 'show', '%s:%s' % (ref, path))
    return out.replace('\r\n', '\n') if rc == 0 else None


def now(root, path):
    p = os.path.join(root, path)
    return open(p, encoding='utf-8', errors='replace', newline='').read().replace('\r\n', '\n') if os.path.isfile(p) else None


def def_lines(t):
    return {l.strip() for l in (t or '').split('\n') if l.strip() and not l.strip().startswith(';')}


def caps(t):
    return set(re.findall(r'MCM_CAPABILITY\("([^"]+)"\)', t or ''))


def parse_layout(t):
    cls, cur = {}, None
    for l in (t or '').split('\n'):
        if not l or l.startswith('#'): continue
        m = re.match(r'(\w+) size (\d+) (strict|loose)$', l)
        if m:
            cur = cls[m.group(1)] = {'size': int(m.group(2)), 'kind': m.group(3), 'at': [], 'slots': []}
            continue
        if cur is None: continue
        m = re.match(r'  at (\d+) (.*)$', l)
        if m: cur['at'].append((int(m.group(1)), m.group(2))); continue
        m = re.match(r'  slot (\d+) (.*)$', l)
        if m: cur['slots'].append((int(m.group(1)), m.group(2)))
    return cls


def padding_fill(o, c):
    """The one exception to "a changed strict class is MAJOR": the size is the same, every old member keeps its offset and name,
    and the only difference is new named members (they sit in what was padding, so no old offset can have moved)."""
    if o['size'] != c['size']: return False
    oat, cat = list(o['at']), list(c['at'])
    if len(cat) <= len(oat): return False
    rest = list(cat)
    for m in oat:
        if m not in rest: return False
        rest.remove(m)
    return o['slots'] == c['slots']


def parse_enums(t):
    res, cur = {}, None
    for l in (t or '').split('\n'):
        m = re.match(r'enum (\w+)$', l)
        if m: cur = res.setdefault(m.group(1), []); continue
        m = re.match(r'  (\w+) = (.+)$', l)
        if m and cur is not None: cur.append((m.group(1), m.group(2)))
    return res


def end_marker_grew(old, new, name):
    """The last enumerator of the old enum is still the last one and its value rose: values were appended before an end marker."""
    if not old or not new or old[-1][0] != name or new[-1][0] != name: return False
    try: return int(new[-1][1]) > int(old[-1][1])
    except ValueError: return False


def version(t):
    ma = re.search(r'#define\s+MCM_API_MAJOR\s+(\d+)', t or ''); mi = re.search(r'#define\s+MCM_API_MINOR\s+(\d+)', t or '')
    return (int(ma.group(1)), int(mi.group(1))) if ma and mi else (0, 0)


def classify(root, ref):
    major, minor = [], []
    # exports
    od, nd = def_lines(at_ref(root, ref, DEF)), def_lines(now(root, DEF))
    for l in sorted(od - nd): major.append('export removed or changed: %s' % l[:60])
    added = sorted(nd - od)
    # an export that appears for a name whose old line vanished is already counted as removed above
    if added: minor.append('%d export%s' % (len(added), '' if len(added) == 1 else 's'))
    # capabilities
    oc, nc = caps(at_ref(root, ref, CAPS)), caps(now(root, CAPS))
    for c in sorted(oc - nc): major.append('capability removed: %s' % c)
    if nc - oc: minor.append('%d capabilit%s' % (len(nc - oc), 'y' if len(nc - oc) == 1 else 'ies'))
    # enums
    oe, ne = parse_enums(at_ref(root, ref, ENUMS)), parse_enums(now(root, ENUMS))
    for n, vals in oe.items():
        if n not in ne: major.append('enum %s removed' % n); continue
        nv = dict(ne[n])
        for k, v in vals:
            if k not in nv: major.append('%s: %s removed' % (n, k))
            elif nv[k] != v:
                if end_marker_grew(vals, ne[n], k): minor.append('%s: end marker %s %s -> %s' % (n, k, v, nv[k]))
                else: major.append('%s: %s %s -> %s' % (n, k, v, nv[k]))
        app = [k for k, _ in ne[n] if k not in dict(vals)]
        if app: minor.append('%s +%d value%s' % (n, len(app), '' if len(app) == 1 else 's'))
    for n in ne:
        if n not in oe: minor.append('enum %s added' % n)
    # layouts
    ol, nl = parse_layout(at_ref(root, ref, LAYOUT)), parse_layout(now(root, LAYOUT))
    for n, o in ol.items():
        if n not in nl: major.append(layout_finding(n, '%s: class dropped from the layout' % n)); continue
        c = nl[n]
        if o['kind'] == 'strict' or c['kind'] == 'strict':
            if o['size'] != c['size']: major.append(layout_finding(n, '%s: size %d -> %d' % (n, o['size'], c['size']))); continue
            if o['at'] != c['at'] and padding_fill(o, c):
                minor.append('%s: %d named member%s fill existing padding' % (n, len(c['at']) - len(o['at']), '' if len(c['at']) - len(o['at']) == 1 else 's'))
            elif o['at'] != c['at']:
                om, cm = dict((s, a) for a, s in o['at']), dict((s, a) for a, s in c['at'])
                d = next(((s, om.get(s), cm.get(s)) for s in list(om) + list(cm) if om.get(s) != cm.get(s)), None)
                major.append(layout_finding(n, '%s: %s at 0x%X moved' % (n, d[0], d[1] if d[1] is not None else (d[2] or 0)) if d else '%s: member list changed' % n)); continue
            if o['slots'] != c['slots']:
                major.append(layout_finding(n, '%s: vtable slots changed' % n))
            continue
        # loose: old members and slots keep their place, growth only at the tail
        bad = [m for m in o['at'] if m not in c['at']]
        if bad or c['size'] < o['size']:
            major.append(layout_finding(n, '%s: %s at 0x%X moved or class shrank' % (n, bad[0][1] if bad else '(size)', bad[0][0] if bad else 0))); continue
        if o['slots'] != c['slots'][:len(o['slots'])]: major.append(layout_finding(n, '%s: vtable slot moved' % n))
    for n in nl:
        if n not in ol: minor.append('class %s in the layout' % n)
    return major, minor


def main():
    a = sys.argv[1:]
    if not a: print(__doc__); return 2
    root = a[0]
    ref = a[1] if len(a) > 1 and not a[1].startswith('-') else None
    if ref is None:
        ref = 'mcm-api-1.0' if git(root, 'rev-parse', '--verify', '-q', 'refs/tags/mcm-api-1.0')[0] == 0 else 'HEAD'
    if at_ref(root, ref, LAYOUT) is None:
        print('ABI change: no baseline (%s has no %s yet); first dump, nothing to compare' % (ref, LAYOUT)); return 0
    major, minor = classify(root, ref)
    ov, nv = version(at_ref(root, ref, INFO)), version(now(root, INFO))
    entries = parse_corrections(now(root, CORRECTIONS))
    why = corrections_refused(root, entries)
    if why: print('FAIL: ' + why); return 2
    major, used = apply_corrections(major, entries, nv[1])
    if used:
        # a correction is a minor change of the new API version (same major)
        minor.append('pre-freeze correction: %s (%s)' % (', '.join(sorted({c for c, _ in used})), '; '.join(sorted({r for _, r in used if r}))))
    if major: line = 'MAJOR (%s%s)' % ('; '.join(major[:3]), ', +%d more' % (len(major) - 3) if len(major) > 3 else '')
    elif minor: line = 'minor (%s)' % ', '.join(minor[:6])
    else: line = 'none'
    print('ABI change: ' + line + '   [baseline %s, API %d.%d -> %d.%d]' % (ref, ov[0], ov[1], nv[0], nv[1]))
    if major and nv[0] <= ov[0]:
        print('FAIL: MCM_API_MAJOR was not raised (%d) although the change is MAJOR' % nv[0]); return 1
    if minor and not major and nv <= ov:
        print('FAIL: MCM_API_MINOR was not raised (%d.%d) although the change is minor' % nv); return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
