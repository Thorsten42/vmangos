#!/usr/bin/env python3
"""Standing drift gate: our module sources against the reference (Tortoise fork) line.

    python tools/mcm/module_drift.py [--reference PATH] [--ref REF] [--modules-dir DIR]
                                     [--allow FILE] [--module NAME] [--json] [--update-allow]

Run it at every Tortoise sync. For each module under --modules-dir (default <repo>/modules)
it finds the reference module (mod-event-X is mod-wboss-X in the reference, and likewise in
file names such as mod_event_X_loader.cpp), pairs the .cpp/.h
files by base name, and compares the NORMALIZED content (see normalize()) of our file with the
file at REF in the reference checkout. Every difference that is not in the allow-list is drift,
reported with the normalized diff line count and the newest reference commit touching the file.
Kinds: diff (content differs), local-only (we have a file the reference lacks), ref-only (the
reference has a source file we lack), no-reference (the module has no reference counterpart).

Defaults: --reference $MCM_REFERENCE_REPO (the Tortoise core checkout), --ref $MCM_REFERENCE_REF (default HEAD of the reference checkout),
--allow tools/mcm/module_drift_allow.tsv (tab separated: module, file, reason; file may be
"*" for the whole module; "#" starts a comment line). The allow-list is for intentional
divergence only: local-only files, our SpellHit signature, our own fixes not in the reference,
lab-only parts left out as a GAP. A behavioural difference is never allowed silently: port it
or write the reason down.

Exit: 0 no unallowed drift, 1 drift, 2 tool error. --json prints the findings as JSON.
--update-allow prints candidate allow lines for the current drift (to stdout, never writes).
"""
import argparse, difflib, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
DEF_REF_REPO = os.environ.get('MCM_REFERENCE_REPO', '')
SRC_EXT = ('.cpp', '.h')


class ToolError(Exception):
    pass


def normalize(text):
    """The one definition of 'same behaviour': returns the list of significant lines.

    Dropped: carriage returns, blank lines, #include, namespace openers and closers,
    pure-brace lines, // comment lines, and every line mentioning SpellHit (our core's
    SpellHit signature differs from the reference). The mod_event_/mod_wboss_ and
    mod-event-/mod-wboss- name prefixes are unified. Whitespace runs collapse to one space."""
    text = text.replace('\r', '')
    text = re.sub(r'mod_(event|wboss)_', 'mod_X_', text)
    text = re.sub(r'mod-(event|wboss)-', 'mod-X-', text)
    out = []
    for line in text.split('\n'):
        s = line.strip()
        if (not s or s.startswith('#include') or s.startswith('namespace') or 'SpellHit' in s
                or s.startswith('//') or s.startswith('}  // namespace') or s in ('{', '}')):
            continue
        out.append(re.sub(r'\s+', ' ', s))
    return out


def unify_name(base):
    return re.sub(r'mod_(event|wboss)_', 'mod_X_', base)


def git(repo, *args):
    p = subprocess.run(['git', '-C', repo] + list(args), capture_output=True)
    if p.returncode != 0:
        raise ToolError('git %s failed: %s' % (' '.join(args), p.stderr.decode('utf8', 'replace').strip()))
    return p.stdout.decode('utf8', 'replace')


def ref_modules(repo, ref):
    mods = {}
    for p in git(repo, 'ls-tree', '-r', '--name-only', ref, 'modules/').split('\n'):
        parts = p.split('/')
        if len(parts) > 2 and p.endswith(SRC_EXT):
            mods.setdefault(parts[1], []).append(p)
    return mods


def ref_name(name, refmods):
    if name in refmods:
        return name
    alt = name.replace('mod-event-', 'mod-wboss-', 1)
    return alt if alt in refmods else None


def load_allow(path):
    allow = set()
    if path and os.path.isfile(path):
        for line in open(path, encoding='utf8'):
            if line.strip() and not line.startswith('#'):
                f = line.rstrip('\n').split('\t')
                if len(f) < 3 or not f[2].strip():
                    raise ToolError('allow-list line needs module, file, reason: %r' % line)
                allow.add((f[0], f[1]))
    return allow


def our_files(mdir):
    files = {}
    for d, _, fs in os.walk(mdir):
        for f in fs:
            if f.endswith(SRC_EXT):
                files.setdefault(f, os.path.join(d, f))
    return files


def check(reference, ref, modules_dir, allow, only=None):
    """Return the list of unallowed findings (dicts: module, file, kind, lines, commit)."""
    refmods = ref_modules(reference, ref)
    if not refmods:
        raise ToolError('no modules/ files at %s in %s' % (ref, reference))
    found = []

    def add(m, f, kind, lines=0, rp=None):
        if (m, f) in allow or (m, '*') in allow:
            return
        c = ''
        if rp:
            c = git(reference, 'log', '-1', '--format=%h %ad %s', '--date=short', ref, '--', rp).strip()
        found.append({'module': m, 'file': f, 'kind': kind, 'lines': lines, 'commit': c})

    for m in sorted(os.listdir(modules_dir)):
        if not m.startswith('mod-') or not os.path.isdir(os.path.join(modules_dir, m)):
            continue
        if only and m != only:
            continue
        rn = ref_name(m, refmods)
        if not rn:
            add(m, '*', 'no-reference')
            continue
        byb = {}
        for p in refmods[rn]:
            byb.setdefault(unify_name(os.path.basename(p)), p)
        ours = our_files(os.path.join(modules_dir, m))
        ours = {unify_name(b): p for b, p in ours.items()}
        for b in sorted(ours):
            if b not in byb:
                add(m, b, 'local-only')
                continue
            a = normalize(open(ours[b], encoding='utf8', errors='replace').read())
            t = normalize(git(reference, 'show', '%s:%s' % (ref, byb[b])))
            if a != t:
                n = sum(1 for l in difflib.unified_diff(a, t, lineterm='', n=0)
                        if l[:1] in '+-' and l[:3] not in ('+++', '---'))
                add(m, b, 'diff', n, byb[b])
        for b in sorted(byb):
            if b not in ours:
                add(m, b, 'ref-only', 0, byb[b])
    return found


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--reference', default=DEF_REF_REPO)
    ap.add_argument('--ref', default=os.environ.get('MCM_REFERENCE_REF', 'HEAD'))
    ap.add_argument('--modules-dir', default=os.path.join(REPO, 'modules'))
    ap.add_argument('--allow', default=os.path.join(HERE, 'module_drift_allow.tsv'))
    ap.add_argument('--module')
    ap.add_argument('--json', action='store_true')
    ap.add_argument('--update-allow', action='store_true')
    a = ap.parse_args(argv)
    try:
        found = check(a.reference, a.ref, a.modules_dir, load_allow(a.allow), a.module)
    except (ToolError, OSError) as e:
        print('module_drift: error: %s' % e, file=sys.stderr)
        return 2
    if a.update_allow:
        for f in found:
            print('%s\t%s\tTODO reason (%s)' % (f['module'], f['file'], f['kind']))
    elif a.json:
        print(json.dumps(found, indent=1))
    else:
        per = {}
        for f in found:
            per.setdefault(f['module'], []).append(f)
            print('%-34s %-40s %-12s %5d  %s' % (f['module'], f['file'], f['kind'], f['lines'], f['commit']))
        print('\ndrift: %d finding(s) in %d module(s)' % (len(found), len(per)))
        for m, fs in sorted(per.items(), key=lambda kv: -len(kv[1])):
            print('  %-34s %d file(s), %d diff lines' % (m, len(fs), sum(x['lines'] for x in fs)))
    return 1 if found else 0


if __name__ == '__main__':
    sys.exit(main())
