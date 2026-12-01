#!/usr/bin/env python3
"""One prototype per function, applied mechanically and kept only when every object stays byte-identical.

    python tools/proto_unify.py base                          # pristine object signatures of every unit (once, on a clean tree)
    python tools/proto_unify.py apply NAME... --owner PREFIX[,PREFIX]   [--variants] [--measure] [--header H]
    python tools/proto_unify.py check [--names N1,N2] [UNIT...]          # compile units and compare them with the pristine build

`apply` takes functions of `python tools/proto_conflicts.py --list` (the definition is the reference). For each function it
  1. edits in memory (tools/pu_edit.py): the owner header gets the definition's prototype, every local declaration in a .c file goes, the
     header is included where one went, other spellings of the function are renamed to the definition's;
  2. writes the files and compiles the translation unit of every touched file, the definition's unit and (when a header declaration was
     retyped) every unit that mentions the function;
  3. compares each function's .text bytes and relocation offsets with the pristine object (tools/pu_objsig.py), runs
     `tools/protos_lint.py --gate` on the units and compiles a touched header alone;
  4. keeps the edit only if all of that is clean; otherwise rolls every file back to the text it had and prints the first reason.
When the compiler names another function as redeclared the attempt widens to it (or strips a K&R local declaration) and tries again.
`--variants` then retypes the DEFINITION to each disagreeing caller's return/parameter types and applies the same test: a type that
satisfies the definition and every caller is the answer, no demotion. `--measure` prints `verify.py`'s normalized diff of the callers
that regress. Edits are made on the working tree; commit what stays, and run the full gates (docs/CONTRIBUTING.md) before you push.

The pristine signatures are compared as they were when `base` ran: a unification that must change a byte is never accepted, which is the
rule for this work (status-identical).
"""
from __future__ import annotations

import json
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build as B  # noqa: E402
import pu_edit as UN  # noqa: E402
import pu_objsig as OS  # noqa: E402
import pu_scope as S  # noqa: E402
import pu_types as T  # noqa: E402
import srcunits as SU  # noqa: E402

REPO = S.REPO

_CS: dict = {}
_AMAP: dict = {}
_BASE: dict | None = None
_REV: dict | None = None


# ---------------------------------------------------------------------------------------------------- the checks (replaceable in tests)

def compile_unit(rel):
    """-> (rel, return code, diagnostic lines): the unit compiled as the analysis build does, into build/proto_unify/."""
    out = OS.D / (rel.replace('/', '_') + '.o')
    out.parent.mkdir(parents=True, exist_ok=True)
    argv = B.compile_argv(B.cfg(), REPO / rel, str(out))
    p = subprocess.run(argv, cwd=REPO, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    lines = [x for x in p.stdout.splitlines() if 'Usage Warning' not in x and 'MWCIncludes' not in x and not x.startswith('### ')]
    return rel, p.returncode, lines


def base_sigs():
    global _BASE
    if _BASE is None:
        if not OS.BASE.is_file():
            raise SystemExit('proto_unify: no pristine signatures; run `python tools/proto_unify.py base` on a clean tree first')
        _BASE = json.loads(OS.BASE.read_text())
    return _BASE


def object_diff(rel):
    """names of the functions (and '<data>') whose object code differs from the pristine build; None when the unit has no baseline"""
    b = base_sigs().get(rel)
    if not b:
        return None
    a = OS.sig(OS.D / (rel.replace('/', '_') + '.o'))
    changed = [n for n in set(a['funcs']) | set(b['funcs']) if a['funcs'].get(n) != b['funcs'].get(n)]
    if a['other'] != b['other']:
        changed.append('<data>')
    return changed


def lint(units):
    """the protos_lint gate lines that failed for these units"""
    if not units:
        return []
    p = subprocess.run([sys.executable, 'tools/protos_lint.py', '--gate', *units], cwd=REPO, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    return [] if p.returncode == 0 else ([x for x in p.stdout.splitlines() if 'GATE' in x][:3] or ['gate failed'])


def header_errors(header_rel, unit_rel):
    return T.header_probe_errors(header_rel, unit_rel)


def measure(units):
    """verify.py on the units as they are on disk: 'func STATUS nd N; ...' for every function that regressed"""
    out = OS.D / 'measure.json'
    subprocess.run([sys.executable, 'tools/verify.py', '--json', str(out), *units], cwd=REPO, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        rows = json.loads(out.read_text())['results']
    except (OSError, ValueError):
        return 'verify failed'
    bad = [r for r in rows if r['status'] not in ('MATCH', 'NONMATCHING')]
    return '; '.join('%s %s nd %s' % (r['name'], r['status'], r.get('normalized_diff')) for r in bad[:8]) or 'verify: all MATCH'


# ---------------------------------------------------------------------------------------------------- units

def unit_root(rel):
    return SU.unit_of(REPO / rel).resolve().relative_to(REPO).as_posix()


def units_to_check(files, deffile):
    units = {unit_root(r) for r in files if r.startswith('src/') and r.endswith('.c')}
    units.add(unit_root(deffile))
    return sorted(units)


def includers(header_rel):
    """units whose files include the header, directly or through other headers (and that have a pristine signature)"""
    global _REV
    if _REV is None:
        _REV = {}
        inc = re.compile(r'^[ \t]*#[ \t]*include[ \t]+"([^"]+)"', re.M)
        for base in ('include', 'src'):
            for q in (REPO / base).rglob('*'):
                if q.suffix not in ('.h', '.c') or not q.is_file():
                    continue
                rel = q.relative_to(REPO).as_posix()
                for m in inc.finditer(q.read_bytes().decode('latin-1')):
                    for cnd in (REPO / 'include' / m.group(1), q.parent / m.group(1), REPO / 'src' / m.group(1)):
                        if cnd.is_file():
                            _REV.setdefault(cnd.resolve().relative_to(REPO).as_posix(), set()).add(rel)
                            break
    seen, todo = {header_rel}, [header_rel]
    while todo:
        for x in _REV.get(todo.pop(), ()):
            if x not in seen:
                seen.add(x)
                todo.append(x)
    return sorted({unit_root(x) for x in seen if x.startswith('src/') and x.endswith('.c')} & set(base_sigs()))


def units_mentioning(names):
    pat = re.compile(r'\b(' + '|'.join(map(re.escape, names)) + r')\b')
    out = set()
    for p in SU.unit_sources():
        rel = Path(p).resolve().relative_to(REPO).as_posix()
        if rel.startswith(('src/cri', 'src/lib/')):
            continue
        if any(pat.search(Path(f).read_bytes().decode('latin-1')) for f in SU.unit_files(p)):
            out.add(rel)
    return sorted(out)


# ---------------------------------------------------------------------------------------------------- roll-back

def snapshot_all():
    return {rel: f.snapshot() for rel, f in UN._files.items()}


def restore_all(snap):
    """every file back to its state in `snap` (files first read since then: the text they had), on disk too"""
    for rel in list(UN._files):
        if rel not in snap:
            f = UN._files.pop(rel)
            (REPO / rel).write_bytes(f.orig.encode('latin-1'))
        else:
            UN._files[rel].restore(snap[rel])
            UN._files[rel].save(force=True)


# ---------------------------------------------------------------------------------------------------- definition retype variants

def ret_text(r):
    """the return type as spelled on the declaration line of row r, or None"""
    try:
        line = UN.F(r['file']).lines[r['line'] - 1]
    except Exception:  # noqa: BLE001
        return None
    m = re.match(r'^\s*(?:extern\s+)?(.*?)\s*\**\s*%s\s*\(' % re.escape(r['name']), line)
    if not m:
        return None
    stars = re.match(r'^\s*(?:extern\s+)?.*?(\**)\s*%s\s*\(' % re.escape(r['name']), line).group(1)
    return (m.group(1).strip() + stars).strip() or None


def param_texts(r):
    """type text of each parameter of the declaration row r (single-line declarations only)"""
    try:
        line = UN.F(r['file']).lines[r['line'] - 1]
    except Exception:  # noqa: BLE001
        return None
    m = re.search(r'\b%s\s*\(' % re.escape(r['name']), line)
    if not m:
        return None
    depth, k = 1, m.end()
    while k < len(line) and depth:
        depth += (line[k] == '(') - (line[k] == ')')
        k += 1
    if depth:
        return None
    ps = UN.split_params(line[m.end():k - 1])
    if len(ps) == 1 and ps[0] in ('', 'void'):
        return []
    return [UN.param_type_and_name(x)[0] for x in ps]


def all_variants(c, d):
    """definition retypes to try: each disagreeing .c declaration's return type, parameter types, and both"""
    cur = ret_text(d)
    out = []
    for r in c['bad']:
        if r['kind'] != 'decl' or r['block'] or r['file'].startswith('include/'):
            continue
        t = ret_text(r)
        if t and t != cur and not re.match(r'^(static|inline)\b', t) and {'ret': t} not in out:
            out.append({'ret': t})
    ref = c['ref'][1]
    for r in c['bad']:
        if r['kind'] != 'decl' or r['block'] or r['file'].startswith('include/'):
            continue
        ps = r['sig'][1]
        if ps is None or ref is None or len(ps) != len(ref):
            continue
        diffs = [i for i, (x, y) in enumerate(zip(ps, ref)) if x != y]
        texts = param_texts(r) if diffs else None
        if not diffs or texts is None or len(texts) != len(ps):
            continue
        v = {'ptypes': {i: texts[i] for i in diffs}}
        if v not in out:
            out.append(v)
        rt = ret_text(r)
        if rt and cur and rt != cur and {**v, 'ret': rt} not in out:
            out.append({**v, 'ret': rt})
    return out


# ---------------------------------------------------------------------------------------------------- one attempt

def attempt(n, c, d, args, extra=(), strips=()):
    """apply the unification of n (and of the functions in `extra`); keep it when it compiles, every object is identical, the lint holds
    and a touched header compiles alone. -> (ok, message, names applied)"""
    T._vis_cache.clear()
    snap = snapshot_all()
    names = [n]
    notes = UN.process(n, c, args)
    for x in extra:
        cx = _CS.get(x)
        if cx is not None:
            notes += UN.process(x, cx, {k: v for k, v in args.items() if k != 'ret'})
            names.append(x)
    for g in strips:
        for rel in [r for r, f in UN._files.items() if f.dirty and r.startswith('src/')]:
            UN.strip_local_decls(rel, g)
    retype = bool(args.get('ret') or args.get('ptypes') or args.get('allow_retype'))
    manual = [x for x in notes if any(k in x for k in ('manual', 'not found', 'skipped', 'cannot', 'no owner', 'has no #endif'))
              or ('retyped header' in x and not retype)]
    if manual or not d:
        restore_all(snap)
        return False, '(plan) ' + '; '.join(manual or notes)[:200], []
    touched = [rel for rel, f in UN._files.items() if f.dirty and (rel not in snap or f.snapshot() != snap[rel])]
    for rel in touched:
        UN._files[rel].save()
    units = units_to_check(touched, d[0]['file'])
    if any('retyped header' in x for x in notes):
        al = set()
        for nm in names:
            al |= S.aliases(nm, _CS[nm]) if nm in _CS else {nm}
        pat = re.compile(r'\b(' + '|'.join(map(re.escape, al)) + r')\b')
        for rel in touched:
            if rel.startswith('include/'):
                units = sorted(set(units) | {u for u in includers(rel) if any(pat.search(l) for r in UN.unit_files(u) for l in UN.F(r).live())})
    with ThreadPoolExecutor(2) as ex:
        res = list(ex.map(compile_unit, units))
    bad = [(rel, lines) for rel, rc, lines in res if rc != 0]
    if not bad and not args.get('force'):
        for rel, _rc, _lines in res:
            ch = object_diff(rel)
            if ch:
                more = ''
                if args.get('measure'):
                    more = ' [' + measure([u for u, _r, _l in res if object_diff(u)]) + ']'
                bad.append((rel, ['bytes changed in ' + ', '.join(sorted(ch)[:5]) + (' ...' if len(ch) > 5 else '') + more]))
                break
    if not bad:
        failed = lint([u for u in units if u.startswith('src/')])
        if failed:
            bad.append(('protos_lint', failed))
    if not bad:
        for rel in touched:
            if rel.startswith('include/'):
                errs = header_errors(rel, d[0]['file'])
                if errs:
                    bad.append((rel + ' (included alone)', errs))
                    break
    if bad:
        restore_all(snap)
        rel, lines = bad[0]
        msg = ' | '.join(x.strip('# ').strip() for x in lines if x.strip('# ').strip() and not set(x.strip('# ').strip()) <= set('-^'))[:900]
        return False, '%s: %s' % (rel, msg), []
    return True, 'touched %d units %d' % (len(touched), len(units)), names


def attempt_closure(n, c, d, args, done):
    """attempt n; when the compiler reports another function redeclared, add it (a conflict) or strip its local declaration (a K&R
    one the analysis calls compatible) and try again, up to 10 rounds"""
    extra, strips = [], []
    msg = ''
    for _ in range(11):
        good, msg, names = attempt(n, c, d, args, extra, strips)
        if good:
            return good, msg, names
        progressed = False
        for m in re.finditer(r"identifier '(\w+)\(", msg):
            g = m.group(1)
            conf = _AMAP.get(g)
            if conf and conf != n and conf not in extra and conf not in done:
                extra.append(conf)
                progressed = True
            elif not conf and g not in strips:
                strips.append(g)
                progressed = True
        if not progressed:
            return good, msg, []
    return False, msg + ' [closure too deep]', []


def load_conflicts():
    _CS.clear()
    _AMAP.clear()
    _CS.update(S.conflicts())
    for nn, cc in _CS.items():
        for a in S.aliases(nn, cc):
            _AMAP[a] = nn
    return _CS


# ---------------------------------------------------------------------------------------------------- CLI

def cmd_apply(argv):
    args, names, variants, owner = {}, [], False, []
    i = 0
    while i < len(argv):
        a = argv[i]
        if a == '--header':
            args['header'] = argv[i + 1]
            i += 2
        elif a == '--owner':
            owner = argv[i + 1].split(',')
            i += 2
        elif a == '--variants':
            variants = True
            i += 1
        elif a == '--measure':
            args['measure'] = args['allow_retype'] = True
            i += 1
        elif a == '--force':
            args['force'] = args['allow_retype'] = True
            i += 1
        else:
            names.append(a)
            i += 1
    S.set_owner(owner)
    cs = load_conflicts()
    ok, failed = [], []
    for n in names:
        if n in ok:
            continue
        c = cs.get(n)
        if c is None:
            print('--', n, ': no conflict')
            continue
        d = [r for r in c['rows'] if r['kind'] == 'def']
        good, msg, applied = attempt_closure(n, c, d, args, set(ok))
        how = ''
        if not good and variants and d:
            for v in all_variants(c, d[0]):
                good, msg, applied = attempt_closure(n, c, d, {**args, **v}, set(ok))
                if good:
                    how = ' [definition retyped: %s]' % v
                    break
        if good:
            ok.extend(x for x in applied if x not in ok)
            print('ok', ' '.join(applied), msg + how)
        else:
            failed.append((n, msg))
            print('XX', n, msg[:230])
    touched = sorted(rel for rel, f in UN._files.items() if f.dirty)
    print('ok %d, failed %d; files changed: %s' % (len(ok), len(failed), ' '.join(touched)))
    return 0


def cmd_check(argv):
    units, names, i = [], [], 0
    while i < len(argv):
        if argv[i] == '--names':
            names = argv[i + 1].split(',')
            i += 2
        else:
            units.append(argv[i])
            i += 1
    if names:
        units = sorted(set(units) | set(units_mentioning(names)))
    with ThreadPoolExecutor(2) as ex:
        res = list(ex.map(compile_unit, units))
    clean = True
    for rel, rc, lines in res:
        if rc != 0:
            clean = False
            print('COMPILE ERROR', rel)
            for x in [y for y in lines if y.strip('# ').strip()][:8]:
                print('   ', x)
            continue
        ch = object_diff(rel)
        if ch:
            clean = False
            print('BYTES', rel, ', '.join(sorted(ch)[:8]))
        else:
            print('same ', rel)
    print('ALL IDENTICAL' if clean else 'DIFFERENCES')
    return 0 if clean else 1


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0] not in ('base', 'apply', 'check'):
        print(__doc__)
        return 2
    cmd, rest = argv[0], argv[1:]
    if cmd == 'base':
        OS.build_base()
        return 0
    return cmd_apply(rest) if cmd == 'apply' else cmd_check(rest)


if __name__ == '__main__':
    sys.exit(main())
