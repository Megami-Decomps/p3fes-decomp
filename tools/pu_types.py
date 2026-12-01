"""Type names for owner-header prototypes: where a typedef is defined (index over include/ and src/), what a header makes visible
(mwcc -E), which type names a prototype uses, and whether a header compiles alone."""
import re, subprocess, sys, os
from pathlib import Path
import build as B  # noqa: E402
import toolchain as TC  # noqa: E402

REPO = B.REPO
PROBE = REPO / 'build' / 'proto_unify' / 'probe.c'
_vis_cache = {}
KEYWORDS = {'const', 'volatile', 'struct', 'union', 'enum', 'unsigned', 'signed', 'void', 'int', 'char', 'short', 'long', 'float',
            'double', 'register', 'extern', 'static', 'inline'}
NL = chr(10)


def preprocess(text, unit_rel):
    PROBE.parent.mkdir(parents=True, exist_ok=True)
    PROBE.write_text(text)
    cfg = B.cfg()
    binary, flags = TC.mwcc_invocation(PROBE, cfg, unit=REPO / unit_rel)
    p = subprocess.run([binary, *flags, '-E', str(PROBE)], cwd=str(REPO), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise RuntimeError('mwcc -E failed: ' + p.stderr.decode('latin-1')[:300])
    return p.stdout.decode('latin-1').replace(chr(13) + NL, NL)


def visible_names(header_rel, unit_rel):
    """(typedef names, tags) that including the header (alone) brings in; read from the header files as they are on disk."""
    key = (header_rel, unit_rel)
    if key not in _vis_cache:
        text = preprocess('#include "' + header_rel[len('include/'):] + '"' + NL, unit_rel)
        names = set(re.findall(r'[}]\s*(\w+)\s*;', text))
        for m in re.finditer(r'typedef([^;{}]*);', text):
            ids = re.findall(r'[A-Za-z_]\w*', m.group(1))
            if ids:
                names.add(ids[-1])
        tags = set(re.findall(r'struct\s+(\w+)', text)) | set(re.findall(r'union\s+(\w+)', text)) | set(re.findall(r'enum\s+(\w+)', text))
        _vis_cache[key] = (names, tags)
    return _vis_cache[key]


def proto_type_ids(proto):
    """(typedef-style type names, struct tags) a prototype uses in its return and parameter types; None if it has a function-pointer parameter."""
    p = proto.strip().rstrip(';')
    if '(' not in p or ')' not in p[p.index('('):]:
        return None                                 # no parameter list to read (a macro, a split signature): the caller reports it
    open_ = p.index('(')
    head, rest = p[:open_], p[open_ + 1:p.rindex(')')]
    tags = set(re.findall(r'(?:struct|union|enum)\s+(\w+)', p))
    ids = [t for t in re.findall(r'[A-Za-z_]\w*', head) if t not in KEYWORDS]
    out = ids[:-1]                                  # the last identifier of the head is the function name
    depth, cur, params = 0, '', []
    for ch in rest:
        if ch == '(':
            depth += 1
        elif ch == ')':
            depth -= 1
        if ch == ',' and depth == 0:
            params.append(cur)
            cur = ''
        else:
            cur += ch
    params.append(cur)
    for prm in params:
        if '(' in prm:
            return None
        toks = [t for t in re.findall(r'[A-Za-z_]\w*', prm) if t not in KEYWORDS]
        out.extend(toks[:-1])
    out = [t for t in out if t not in tags]
    return out, sorted(tags)


def header_probe_errors(header_rel, unit_rel):
    """compile a unit that includes only the header: [] when it is self-sufficient, else the diagnostics."""
    PROBE.parent.mkdir(parents=True, exist_ok=True)
    PROBE.write_text('#include "' + header_rel[len('include/'):] + '"' + NL + 'int proto_unify_probe_end;' + NL)
    cfg = B.cfg()
    argv = TC.compile_command(PROBE, cfg, REPO / 'build' / 'proto_unify' / 'probe.o', unit=REPO / unit_rel)
    p = subprocess.run(argv, cwd=str(REPO), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if p.returncode == 0:
        return []
    return [l for l in p.stdout.splitlines() if 'Usage Warning' not in l and 'MWCIncludes' not in l and not l.startswith('### ')]


# ---- where a typedef name is defined
_INDEX = None
FWD = re.compile(r'typedef\s+(struct|union|enum)\s+(\w+)\s+(\w+)\s*;')
ALIAS = re.compile(r'typedef\s+((?:const\s+|unsigned\s+|signed\s+|volatile\s+)*(?:u8|u16|u32|u64|s8|s16|s32|s64|f32|f64|int|char|short|long|float|double|void)(?:\s+(?:int|long|char|short))*)\s+(\w+)\s*;')
CLOSE = re.compile(r'\}\s*(\w+)\s*;')


def scan(rel, text, out):
    for m in FWD.finditer(text):
        out.setdefault(m.group(3), []).append((m.group(1), rel, 'forward'))
    for m in ALIAS.finditer(text):
        out.setdefault(m.group(2), []).append(('alias', rel, m.group(1).strip()))
    for m in CLOSE.finditer(text):
        depth, i = 0, m.start()
        while i >= 0:
            c = text[i]
            if c == '}':
                depth += 1
            elif c == '{':
                depth -= 1
                if depth == 0:
                    break
            i -= 1
        head = text[max(0, i - 120):i]
        kw = re.findall(r'typedef\s+(struct|enum|union)\b', head)
        if kw:
            out.setdefault(m.group(1), []).append((kw[-1], rel, 'full'))


def index():
    global _INDEX
    if _INDEX is None:
        out = {}
        for base in ('include', 'src'):
            for p in sorted((REPO / base).rglob('*')):
                if p.suffix in ('.h', '.c') and p.is_file():
                    rel = p.relative_to(REPO).as_posix()
                    if rel.startswith(('src/rw/', 'src/sce/', 'src/cri/', 'src/lib/')) or rel.startswith('include/rw/') and False:
                        continue
                    try:
                        scan(rel, p.read_bytes().decode('latin-1'), out)
                    except Exception:
                        pass
        _INDEX = out
    return _INDEX


def lookup(name, prefer_files=()):
    ents = index().get(name, [])
    pref = [e for e in ents if e[1] in prefer_files]
    return (pref or ents)


if __name__ == '__main__':
    for n in sys.argv[1:]:
        print(n, lookup(n))
