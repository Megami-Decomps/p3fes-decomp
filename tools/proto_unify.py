#!/usr/bin/env python3
"""One prototype per function, applied mechanically and kept only when every object stays byte-identical.

    python tools/proto_unify.py base                          # pristine object signatures of every unit (once, on a clean, committed tree)
    python tools/proto_unify.py base --stale                  # after merges: re-take only the units whose sources changed since that commit
    python tools/proto_unify.py apply NAME... --owner PREFIX[,PREFIX]   [--variants] [--measure] [--header H]
    python tools/proto_unify.py apply --owner PREFIX[,PREFIX] --header H --proto "RET NAME(PARAMS);" [--proto "..."]   # functions with no C definition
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
`--proto "<prototype>" --header H` does the same for a function with NO C definition (retail asm, a vendor library): the prototype
typed on the command line is the reference (give one --proto per such function; functions that disagree with each other in the same
files, such as RwStreamOpen/Read/Close, go in ONE run: the name inside each prototype picks the function, no NAME is needed). H gets that prototype (its own declaration of the function is retyped, never declared
twice), every declaration of the function in a .c file is deleted and the units get H included; another spelling of the function is
renamed to the prototype's name. The same both-mode object check keeps or rolls the edit back; the types the prototype names must be
visible in H (or one header that defines them is included).
`--variants` then retypes the DEFINITION to each disagreeing caller's return/parameter types and applies the same test: a type that
satisfies the definition and every caller is the answer, no demotion. `--measure` prints `verify.py`'s normalized diff of the callers
that regress. Edits are made on the working tree; commit what stays, and run the full gates (docs/CONTRIBUTING.md) before you push.

The pristine signatures are compared as they were when `base` ran: a unification that must change a byte is never accepted, which is the
rule for this work (status-identical). That proof needs three things, and `check` and `apply` refuse to run without them:
  * the baseline was taken from a committed tree (base_meta.json records the commit and refuses a modified tree: signatures taken after the
    edit under test are the edit);
  * a unit whose sources changed (committed) after that commit and now differs from the old baseline is not judged (a merge may have changed it):
    `base --stale` re-takes exactly those units; one that still equals the old baseline is identical, whatever was committed meanwhile;
  * every unit the edits can have changed is compiled: `check` adds, to the units named on its command line, every edited unit and every unit that
    includes an edited header (directly or through other headers), `apply` the units that include a header it touched or mention the function.
A unit with no baseline, or that does not compile, or whose compile writes no object, is a failure, never `same`.
`tools/verify.py` stays the authority; this is the quick pre-check.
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
_REV: dict | None = None


# ---------------------------------------------------------------------------------------------------- the checks (replaceable in tests)

def _diagnostics(text):
    return [x for x in text.splitlines() if 'Usage Warning' not in x and 'MWCIncludes' not in x and not x.startswith('### ')]


def compile_unit(rel):
    """-> (rel, return code, diagnostic lines): the unit compiled in BOTH modes into build/proto_unify/: the analysis compile `verify.py` uses
    (-DNON_MATCHING) and the one the link takes the C object from (without it). The return code is the first mode that failed."""
    lines, code = [], 0
    for link in (False, True):
        out = (OS.D / 'link' if link else OS.D) / (rel.replace('/', '_') + '.o')
        out.parent.mkdir(parents=True, exist_ok=True)
        if out.exists():
            out.unlink()
        argv = OS.command(rel, out, link)
        if argv is None:
            continue
        p = subprocess.run(argv, cwd=REPO, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        rc = p.returncode
        extra = []
        if rc == 0 and not out.is_file():
            rc = 1                       # the compiler said yes and wrote nothing: not an identical object
            extra = ['# the compiler returned 0 but wrote no object']
        if rc != 0 and not code:
            code = rc
            lines = (['# (the link compile, without -DNON_MATCHING)'] if link else []) + extra + _diagnostics(p.stdout)
    return rel, code, lines


_BASES: dict = {}


def base_sigs(link=False):
    if link not in _BASES:
        path = OS.base_path(link)
        if not path.is_file():
            raise SystemExit('proto_unify: no pristine signatures (%s); run `python tools/proto_unify.py base` on a clean tree first' % path.name)
        _BASES[link] = json.loads(path.read_text())
    return _BASES[link]


NO_BASELINE = '<no baseline>'
STALE_BASE = '<stale baseline>'
_STALE: set = set()      # units whose sources changed (committed) after the baseline commit; set by guard_base()


def object_diff(rel):
    """names of the functions (and '<data>') whose object code differs from the pristine build in either mode ('link:' marks the link
    compile); [NO_BASELINE] when the unit has no baseline in either mode and [STALE_BASE] when it differs from a baseline that predates a
    committed change of its sources (the difference may be that change, a merge, and not the edit under test): neither can be read as the
    edit's doing. A stale unit whose object still equals the old baseline is identical: nothing has changed its bytes since."""
    changed, have = [], False
    for link in (False, True):
        b = base_sigs(link).get(rel)
        out = (OS.D / 'link' if link else OS.D) / (rel.replace('/', '_') + '.o')
        if not b or not out.is_file():
            continue
        have = True
        a = OS.sig(out)
        pre = 'link:' if link else ''
        changed += [pre + n for n in set(a['funcs']) | set(b['funcs']) if a['funcs'].get(n) != b['funcs'].get(n)]
        if a['other'] != b['other']:
            changed.append(pre + '<data>')
    if not have:
        return [NO_BASELINE]
    if changed and rel in _STALE:
        # the unit's sources changed (committed) after the baseline: a difference may be that change (a merge) and not the edit under test
        return [STALE_BASE]
    return changed


def lint_counts(units=()):
    """{unit: calls with no prototype} from `protos_lint.py` (explicit units: its own parse of each)"""
    p = subprocess.run([sys.executable, 'tools/protos_lint.py', *units], cwd=REPO, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    out = {}
    for x in p.stdout.splitlines():
        m = re.match(r'^(\S+): (\d+) call\(s\) with no prototype', x)
        if m:
            out[m.group(1)] = int(m.group(2))
    return out


def all_units():
    out = [Path(p).resolve().relative_to(REPO).as_posix() for p in SU.unit_sources()]
    return [u for u in out if not u.startswith(('src/cri', 'src/lib/'))]


def lint(units):
    """the units that now have more calls with no prototype than the pristine tree had (protos_lint run on each unit as the applier sees it)"""
    if not units:
        return []
    base_file = OS.D / 'lint_base.json'
    base = json.loads(base_file.read_text()) if base_file.is_file() else {}
    now = lint_counts(units)
    return ['GATE: %s: %d call(s) with no prototype, the pristine tree had %d' % (u, n, base.get(u, 0)) for u, n in sorted(now.items()) if n > base.get(u, 0)]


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
    return sorted({unit_root(x) for x in seen if x.startswith('src/') and x.endswith('.c')} & set(base_sigs(False)))


def units_of_files(files):
    """the units whose object can change when these files change: a .c file's unit, every unit that includes a header, None for config/
    (a flag table decides every unit)"""
    units = set()
    for f in files:
        if f.startswith('config/'):
            if OS.decides_objects(f):
                return None
            continue                              # an allowlist or a baseline does not change an object
        if f.startswith('src/') and f.endswith('.c'):
            try:
                units.add(unit_root(f))
            except (OSError, ValueError, KeyError):
                pass
        elif f.startswith('include/') and f.endswith('.h'):
            units |= set(includers(f))
    return units


def guard_base(trust=False):
    """-> list of reasons the stored signatures cannot prove anything (empty when they can); fills _STALE with the units whose sources
    changed after the baseline commit"""
    _STALE.clear()
    m = OS.meta()
    if m is None:
        return [] if trust else ['the signatures have no provenance (base_meta.json): rebuild them with `base` on a committed tree, or pass --trust-base']
    problems = []
    if m.get('dirty') and not trust:
        problems.append('the baseline was taken from a modified tree (%s): rebuild it with `base` on a committed tree' % ', '.join(m['dirty'][:3]))
    old = m.get('head')
    now = OS.head()
    if old and now and old != now:
        changed = [x for x in OS.git('diff', '--name-only', old, now, '--', *OS.WATCHED).split() if x]
        if changed:
            units = units_of_files(changed)
            if units is None:
                units = set(base_sigs(False))
            _STALE.update(units)
    return problems


def edited_units():
    """the units the uncommitted edits can have changed"""
    files = OS.edited_files()
    units = units_of_files(files)
    return sorted(set(base_sigs(False)) if units is None else units)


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
    and a touched header compiles alone. -> (ok, message, names applied)

    Whatever goes wrong, including an exception in the editing half, leaves every file as it was before the call."""
    T._vis_cache.clear()
    snap = snapshot_all()
    try:
        return _attempt(n, c, d, args, extra, strips, snap)
    except Exception as exc:  # noqa: BLE001 - a function the editor cannot handle is reported, not left half edited
        restore_all(snap)
        return False, 'internal error, rolled back: %s: %s' % (type(exc).__name__, exc), []
    except BaseException:
        restore_all(snap)
        raise


def _attempt(n, c, d, args, extra, strips, snap):
    names = [n]
    notes = UN.process(n, c, args)
    for x in extra:
        cx = _CS.get(x)
        if cx is not None:
            notes += UN.process(x, cx, {k: v for k, v in args.items() if k not in ('ret', 'ptypes')})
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
    for rel in touched:       # a `// FUN_xxxxxxxx` marker is read by verify.py: no edit may change one
        f = UN._files[rel]
        now = f.render().decode('latin-1').replace(chr(13) + chr(10), chr(10)).split(chr(10))
        before = f.orig.replace(chr(13) + chr(10), chr(10)).split(chr(10))
        if UN.marker_lines(now) != UN.marker_lines(before):
            restore_all(snap)
            return False, '%s: a // FUN_ marker comment would change' % rel, []
    for rel in touched:
        UN._files[rel].save()
    units = units_to_check(touched, d[0]['file'])
    if any(rel.startswith('include/') for rel in touched):
        # a new or changed prototype reaches every unit that calls the function, with a prototype of its own or through an implicit one
        # (a call with no declaration takes the header's types once the unit includes the header, however it includes it)
        al = set()
        for nm in names:
            al |= S.aliases(nm, _CS[nm]) if nm in _CS else {nm}
        units = sorted(set(units) | set(units_mentioning(al)))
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
                if ch == [NO_BASELINE] or ch == [STALE_BASE]:
                    bad.append((rel, ['%s: the pristine signatures cannot prove this unit identical (%s); run `base --stale` on a committed tree' % (rel, ch[0].strip('<>'))]))
                else:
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

def parse_apply_args(argv):
    """-> (args, names, variants, owner); a name written with a trailing CR (a names list with CRLF line ends) is a name"""
    args, names, variants, owner = {}, [], False, []
    i = 0
    while i < len(argv):
        a = argv[i]
        if a == '--header':
            args['header'] = argv[i + 1].strip()
            i += 2
        elif a == '--owner':
            owner = [x.strip() for x in argv[i + 1].split(',') if x.strip()]
            i += 2
        elif a == '--proto':
            args.setdefault('protos', []).append(argv[i + 1].strip())     # one per function with no definition; the name inside picks it
            args['allow_retype'] = True          # the typed prototype retypes the header's declaration
            i += 2
        elif a == '--trust-base':
            args['trust_base'] = True
            i += 1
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
            if a.strip():
                names.append(a.strip())
            i += 1
    return args, names, variants, owner


def cmd_apply(argv):
    args, names, variants, owner = parse_apply_args(argv)
    problems = guard_base(bool(args.get('trust_base')))
    if problems:
        for x in problems:
            print('NOT PROVEN:', x)
        return 2
    S.set_owner(owner)
    cs = load_conflicts()
    proto_for = {}
    for text in args.get('protos', ()):
        stmt, fname = UN.given_prototype(text)
        if stmt is None:
            print('XX', text, '--proto has no parameter list')
            return 1
        proto_for[_AMAP.get(fname, fname)] = text
        if fname not in names and _AMAP.get(fname, fname) not in names:
            names.append(fname)
    args['proto_for'] = proto_for
    ok, failed = [], []
    for n in names:
        if n in ok:
            continue
        n = _AMAP.get(n, n)
        c = cs.get(n)
        if c is None:
            print('--', n, ': no conflict')
            continue
        d = [r for r in c['rows'] if r['kind'] == 'def']
        if proto_for.get(n) and not d:
            d = [{'name': n, 'file': UN.proto_unit(c) or '', 'line': 0, 'kind': 'proto', 'knr': False}]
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
            print('XX', n, msg[:700])
    touched = sorted(rel for rel, f in UN._files.items() if f.dirty)
    print('ok %d, failed %d; files changed: %s' % (len(ok), len(failed), ' '.join(touched)))
    return 0


def cmd_check(argv):
    units, names, i, trust = [], [], 0, False
    while i < len(argv):
        if argv[i] == '--names':
            names = [x.strip() for x in argv[i + 1].split(',') if x.strip()]
            i += 2
        elif argv[i] == '--trust-base':
            trust = True
            i += 1
        elif argv[i].strip():
            units.append(argv[i].strip())
            i += 1
        else:
            i += 1
    problems = guard_base(trust)
    if problems:
        for x in problems:
            print('NOT PROVEN:', x)
        return 2
    units = {unit_root(u) for u in units}                 # a part of a unity unit is compiled through its root
    edited = set(edited_units())                          # whatever is edited is checked, whether or not it was named
    units |= edited
    if names:
        units |= set(units_mentioning(names))
    units = sorted(units)
    m = OS.meta() or {}
    print('baseline: commit %s%s; %d unit(s) to compile (%d from uncommitted edits); %d stale' %
          ((m.get('head') or '?')[:9], ' (taken from a modified tree)' if m.get('dirty') else '', len(units), len(edited), len(_STALE & set(units))))
    if not units:
        print('nothing to check: no edited unit and none named')
        return 0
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
        if ch == [NO_BASELINE]:
            clean = False
            print('NO BASELINE', rel, '(it did not compile when `base` ran, or is new): rebuild with `base --stale`')
        elif ch == [STALE_BASE]:
            clean = False
            print('STALE BASELINE', rel, '(differs from a baseline older than a committed change of its sources: that change or the edit?): rebuild with `base --stale`')
        elif ch:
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
        only = None
        if '--stale' in rest:
            problems = guard_base(True)
            only = sorted(_STALE)
            print('re-taking %d stale unit(s)' % len(only))
            if not only:
                return 0
        OS.build_base(force='--force' in rest, only=only)
        (OS.D / 'lint_base.json').write_text(json.dumps(lint_counts(all_units())))
        return 0
    return cmd_apply(rest) if cmd == 'apply' else cmd_check(rest)


if __name__ == '__main__':
    sys.exit(main())
