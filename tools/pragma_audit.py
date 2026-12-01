#!/usr/bin/env python3
"""Stale optimisation-pragma audit: remove pragmas that no function needs, verified per unit.

Semantics and the per-function state model: tools/pragma_sim.py (b210 pragma stacks; docs/notes/prototype-unification-3.md batch 8).

  python tools/pragma_audit.py stubwrap FILE --base REPORT [--dry] [--no-commit]
      Delete the pragma lines that sit around INCLUDE_ASM stubs only (the bodies they were measured for are gone).
      A candidate set is accepted when no C function in the file changes pragma state *or owner* (the line that sets it;
      deleting one function's closer and the next one's opener keeps the state but turns two regions into a leak) and
      the unit verifies with no function worse than REPORT.

  python tools/pragma_audit.py narrow FILE OPENER_LINE [CLOSER_LINES|none] --base REPORT [--dry]
      A pragma region (`on`/`off`/`optimization_level` ... `reset`/opposite value, or open to end of file) covers more functions
      than need it. Delete the opener and closer, verify, and re-add the pragma (with a `/* measured: */` note) around only the
      functions that got worse. A function that got better is a payoff and stays without the pragma.

REPORT is a full `tools/verify.py --json` report of the tree the edit starts from (use p3fes-complete's head: a region can be load-bearing
for a function that matched after your base). Each accepted edit is committed (one commit per file) unless --no-commit.
Lines are edited at byte level; the file's CRLF/LF mix is kept."""
import argparse
import difflib
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pragma_sim as S  # noqa: E402

REPO = Path(__file__).resolve().parent.parent
PRAGMA = re.compile(r'^\s*#\s*pragma\s+(\w+)\s*(\w*)')
KNOBS = set(S.DEFAULTS) | {'push', 'pop'}
MARK = re.compile(r'^\s*//\s*(?:FUN_|func_)?([0-9A-Fa-f]{8})\b')
RANK = {'MATCH': 0, 'NONMATCHING': 1, 'MISMATCH': 2, 'SIZE_MISMATCH': 2, 'STUB': 1, 'COMPILE_ERROR': 3, 'SKIPPED': 1}


def load_bytes(path):
    raw = Path(path).read_bytes().decode('latin-1')
    lines = raw.split('\n')
    ends, norm = [], []
    for ln in lines:
        if ln.endswith('\r'):
            ends.append('\r\n')
            norm.append(ln[:-1])
        else:
            ends.append('\n')
            norm.append(ln)
    return norm, ends


def store_bytes(path, old_norm, old_ends, new_norm):
    sm = difflib.SequenceMatcher(None, old_norm, new_norm, autojunk=False)
    new_ends = [None] * len(new_norm)
    default = '\r\n' if old_ends.count('\r\n') >= old_ends.count('\n') - 1 else '\n'
    last = default
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            for k in range(j2 - j1):
                new_ends[j1 + k] = old_ends[i1 + k]
                last = old_ends[i1 + k]
        else:
            for k in range(j1, j2):
                new_ends[k] = last
    out = []
    for i, ln in enumerate(new_norm):
        out.append(ln if i == len(new_norm) - 1 else ln + ('\r' if new_ends[i] == '\r\n' else ''))
    Path(path).write_bytes('\n'.join(out).encode('latin-1'))


def apply_ops(path, delete=(), before=None, after=None):
    """delete: 1-based line numbers; before/after: {line: [text, ...]} inserted before/after that original line."""
    before, after = before or {}, after or {}
    norm, ends = load_bytes(path)
    new = []
    for i in range(1, len(norm) + 1):
        new.extend(before.get(i, []))
        if i not in set(delete):
            new.append(norm[i - 1])
        new.extend(after.get(i, []))
    store_bytes(path, norm, ends, new)


def run_verify(path, out):
    r = subprocess.run([sys.executable, 'tools/verify.py', str(path), '--json', str(out)], cwd=REPO, capture_output=True, text=True)
    return r.stdout


def compare(new_json, base_json):
    """-> (worse, better): lists of (addr, name, old_status, old_nd, new_status, new_nd)."""
    r = subprocess.run([sys.executable, 'tools/report_cmp.py', str(new_json), str(base_json)], cwd=REPO, capture_output=True, text=True)
    worse, better = [], []
    for ln in r.stdout.splitlines():
        m = re.match(r'^([0-9a-f]{8}) (\S+) (\w+) (\d+|None) -> (\w+) (\d+|None)$', ln)
        if not m:
            continue
        a, n, s0, n0, s1, n1 = m.groups()
        n0, n1 = int(n0) if n0 != 'None' else 0, int(n1) if n1 != 'None' else 0
        item = (a, n, s0, n0, s1, n1)
        (better if (RANK.get(s1, 3), n1) < (RANK.get(s0, 3), n0) else worse).append(item)
    return worse, better


def git(*args):
    return subprocess.run(['git', *args], cwd=REPO, capture_output=True, text=True)


def summary_counts(json_path):
    s = json.load(open(json_path)).get('summary_first_party', {})
    return s


def fn_ranges(lines):
    """[(marker_idx, def_idx, end_idx, is_asm, addr)] 0-based."""
    out = []
    for i, t in enumerate(lines):
        m = MARK.match(t)
        if not m:
            continue
        k = i + 1
        while k < len(lines) and (not lines[k].strip() or lines[k].lstrip().startswith('#')):
            k += 1
        if k >= len(lines):
            continue
        if lines[k].startswith('INCLUDE_ASM'):
            out.append((i, k, k, True, m.group(1).lower()))
            continue
        depth, seen, end = 0, False, len(lines) - 1
        for j in range(k, len(lines)):
            depth += lines[j].count('{') - lines[j].count('}')
            seen = seen or '{' in lines[j]
            if seen and depth <= 0:
                end = j
                break
        out.append((i, k, end, False, m.group(1).lower()))
    return out


def _tmpdir():
    """A temporary directory removed when the process exits."""
    import atexit, shutil
    d = tempfile.mkdtemp(prefix="p3pragma_")
    atexit.register(shutil.rmtree, d, ignore_errors=True)
    return d

def states_of(text_lines):
    tmp = Path(_tmpdir()) / 'x.c'
    tmp.write_bytes('\n'.join(text_lines).encode('latin-1'))
    return S.states(str(tmp))


def changed_functions(old_st, new_st, new_to_old):
    out = []
    for a in old_st:
        if a not in new_st or old_st[a][2]:
            continue
        for knob in set(old_st[a][0]) | set(new_st[a][0]):
            vo, vn = old_st[a][0].get(knob), new_st[a][0].get(knob)
            if (vo and vo[0]) != (vn and vn[0]) or (vo and vo[1]) != (vn and new_to_old.get(vn[1])):
                out.append(a)
                break
    return out


def stubwrap(path, base, dry, commit):
    L = S.read_lines(path)
    defs = fn_ranges(L)
    cands = []  # (line, stub index, window)
    for n, (mi, di, en, asm, addr) in enumerate(defs):
        if not asm:
            continue
        prev_end = defs[n - 1][2] if n else -1
        next_mark = defs[n + 1][0] if n + 1 < len(defs) else len(L)
        for win, rng in (('pre', range(prev_end + 1, di)), ('post', range(en + 1, next_mark))):
            for j in rng:
                m = PRAGMA.match(L[j])
                if m and m.group(1) in KNOBS:
                    cands.append((j + 1, n, win))
    if not cands:
        print(path, 'no pragma lines around stubs')
        return 0
    pair, st = {}, []
    for i, t in enumerate(L):
        m = PRAGMA.match(t)
        if m and m.group(1) == 'push':
            st.append(i + 1)
        elif m and m.group(1) == 'pop' and st:
            o = st.pop()
            pair[o], pair[i + 1] = i + 1, o

    def balance(act):
        while True:
            nums = {c[0] for c in act}
            keep = [c for c in act if PRAGMA.match(L[c[0] - 1]).group(1) not in ('push', 'pop') or (c[0] in pair and pair[c[0]] in nums)]
            if len(keep) == len(act):
                return keep
            act = keep

    old = states_of(L)
    active = balance(list(cands))
    for _ in range(80):
        gone = {c[0] for c in active}
        keep = [(i + 1, t) for i, t in enumerate(L) if (i + 1) not in gone]
        ns = states_of([t for _, t in keep])
        n2o = {k + 1: n for k, (n, _) in enumerate(keep)}
        changed = changed_functions(old, ns, n2o)
        if not changed:
            break
        first = min(changed, key=lambda a: old[a][1])
        fm = old[first][1]
        prev = [c for c in active if defs[c[1]][0] + 1 < fm]
        if not prev:
            active = []
            break
        blame = max(c[1] for c in prev)
        posts = [c for c in active if c[1] == blame and c[2] == 'post']
        pres = [c for c in active if c[1] == blame and c[2] == 'pre']
        drop = posts or pres
        active = balance([c for c in active if c not in drop])
    else:
        active = []
    dele = sorted({c[0] for c in active})
    print(path, len(cands), 'candidate lines,', len(dele), 'after the state/owner filter')
    if not dele or dry:
        if dele:
            print(dele)
        return 0
    apply_ops(path, delete=dele)
    out = Path(_tmpdir()) / 'v.json'
    run_verify(path, out)
    summ = summary_counts(out)
    worse, better = compare(out, base)
    if summ.get('COMPILE_ERROR') or worse:
        git('checkout', '-q', '--', str(path))
        print('REVERTED', worse[:5] or 'compile error')
        return 1
    if commit:
        git('add', '-A', '--', str(path))
        git('commit', '-q', '-m', '%s: delete %d pragma lines that wrap only INCLUDE_ASM stubs (no C function is in their scope)' % (
            Path(path).as_posix().replace('src/', ''), len(dele)))
        print('COMMITTED', len(dele), 'lines;', len(better), 'function(s) improved')
    return 0


def region_functions(path, opener):
    L = S.read_lines(path)
    st = S.states(path)
    defs = {d[4]: d for d in fn_ranges(L)}
    cov = []
    for a, (state, ml, asm, dl) in st.items():
        for knob, v in state.items():
            if v[1] == opener and not asm:
                cov.append((a, knob, v[0]))
    return L, defs, sorted(cov, key=lambda c: defs[c[0]][0])


def narrow(path, opener, closers, base, dry, commit):
    L, defs, cov = region_functions(path, opener)
    if not cov:
        sys.exit('no C function is covered by the pragma set at line %d' % opener)
    knob, value = cov[0][1], cov[0][2]
    if closers is None:
        last_end = defs[cov[-1][0]][2]
        closer = None
        for j in range(last_end + 1, len(L)):
            m = PRAGMA.match(L[j])
            if m and m.group(1) == knob:
                closer = j + 1
                break
        if closer is None or PRAGMA.match(L[closer - 1]).group(2) == value:
            sys.exit('no usable closer; pass the closer line(s) or "none"')
        closers = [closer]
    print('region', knob, value, 'opener', opener, 'closers', closers, 'covers', len(cov), 'C function(s)')
    ops_del = [opener] + closers
    apply_ops(path, delete=ops_del)
    out = Path(_tmpdir()) / 'v.json'
    run_verify(path, out)
    git('checkout', '-q', '--', str(path))
    if summary_counts(out).get('COMPILE_ERROR'):
        sys.exit('compile error without the region')
    worse, better = compare(out, base)
    print('without the pragma: %d worse, %d better' % (len(worse), len(better)))
    for w in worse + better:
        print('   ', w)
    if len(worse) >= len(cov) and not better:
        print('every covered function needs it: left alone')
        return 0
    if dry:
        return 0
    groups = []
    for (addr, name, s0, n0, s1, n1) in sorted(worse, key=lambda w: defs[w[0]][0]):
        d = defs[addr]
        item = (d[0] + 1, d[2] + 1, name, s0, n0, s1, n1)
        if groups:
            gap = L[groups[-1][-1][1]:item[0] - 1]
            if all(not g.strip() or g.lstrip().startswith(('//', '/*', '*')) for g in gap):
                groups[-1].append(item)
                continue
        groups.append([item])
    before, after = {}, {}
    for g in groups:
        notes = []
        for (ms, en, name, s0, n0, s1, n1) in g:
            notes.append('%s MATCH only with %s %s (%s nd %d without)' % (name, knob, value, s1, n1) if s0 == 'MATCH'
                         else '%s nd %d with %s %s (nd %d without)' % (name, n0, knob, value, n1))
        before.setdefault(g[0][0], []).extend(['/* measured: ' + '; '.join(notes) + '. */', '#pragma %s %s' % (knob, value)])
        after.setdefault(g[-1][1], []).append('#pragma %s reset' % knob)
    apply_ops(path, delete=ops_del, before=before, after=after)
    out2 = Path(_tmpdir()) / 'v2.json'
    run_verify(path, out2)
    w2, b2 = compare(out2, base)
    if summary_counts(out2).get('COMPILE_ERROR') or w2:
        git('checkout', '-q', '--', str(path))
        print('REVERTED', w2[:5] or 'compile error')
        return 1
    if commit:
        git('add', '-A', '--', str(path))
        git('commit', '-q', '-m', '%s: %s %s opened at line %d covered %d functions; %d of them do not need it, so it is %s' % (
            Path(path).as_posix().replace('src/', ''), knob, value, opener, len(cov), len(cov) - len(worse),
            'scoped to the others' if worse else 'removed'))
        print('COMMITTED;', len(b2), 'function(s) improved')
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    a = sub.add_parser('stubwrap')
    a.add_argument('file')
    b = sub.add_parser('narrow')
    b.add_argument('file')
    b.add_argument('opener', type=int)
    b.add_argument('closers', nargs='?', default=None, help='comma list of closer lines, or "none" (region open to end of file)')
    for p in (a, b):
        p.add_argument('--base', required=True, help='full verify report of the starting tree')
        p.add_argument('--dry', action='store_true')
        p.add_argument('--no-commit', action='store_true')
    args = ap.parse_args()
    if args.cmd == 'stubwrap':
        sys.exit(stubwrap(args.file, args.base, args.dry, not args.no_commit))
    cl = None if args.closers is None else ([] if args.closers == 'none' else [int(x) for x in args.closers.split(',')])
    sys.exit(narrow(args.file, args.opener, cl, args.base, args.dry, not args.no_commit))


if __name__ == '__main__':
    main()
