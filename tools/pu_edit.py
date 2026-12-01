"""Editing half of proto_unify: a line-stable model of a source file, and the unification of one function (python tools/proto_unify.py).

`process(name, conflict, args)` edits files in memory: the owner header gets the definition's prototype (an existing compatible header
declaration is reused; with `ret`/`ptypes` in args the definition is retyped to a caller's view and the header declarations follow), every
local declaration of the function in a .c file is deleted, the owner header is included where one was deleted, and the other spellings
of the function (func_XXXX / FUN_XXXX / registry names) become the definition's. Nothing reaches the disk until `File.save`.
"""
import collections, re
from pathlib import Path

import pu_scope as S

PC = S.PC


class File:
    """Lines keep their original numbers during a run: a deletion marks a line dead, an insertion is kept beside its anchor."""

    def __init__(self, rel):
        self.rel = rel
        raw = (S.REPO / rel).read_bytes().decode('latin-1')
        self.orig = raw
        self.eol = chr(13) + chr(10) if (chr(13) + chr(10)) in raw else chr(10)
        self.lines = raw.replace(chr(13) + chr(10), chr(10)).split(chr(10))
        self.dead = set()
        self.after = collections.defaultdict(list)     # original index -> lines inserted after it (-1: at the top)
        self.added_includes = set()
        self.dirty = False

    def live(self):
        return [l for i, l in enumerate(self.lines) if i not in self.dead]

    def kill(self, i, j):
        for k in range(i, j + 1):
            self.dead.add(k)
        self.dirty = True

    def render(self):
        out = list(self.after.get(-1, []))
        for i, l in enumerate(self.lines):
            if i not in self.dead:
                out.append(l)
            out.extend(self.after.get(i, []))
        return self.eol.join(out).encode('latin-1')

    def save(self, force=False):
        if self.dirty or force:
            (S.REPO / self.rel).write_bytes(self.render())

    def snapshot(self):
        return (list(self.lines), set(self.dead), {k: list(v) for k, v in self.after.items()}, set(self.added_includes), self.dirty)

    def restore(self, snap):
        self.lines, self.dead, self.after, self.added_includes, self.dirty = (list(snap[0]), set(snap[1]), collections.defaultdict(list, {k: list(v) for k, v in snap[2].items()}), set(snap[3]), snap[4])


_files = {}


def F(rel):
    if rel not in _files:
        _files[rel] = File(rel)
    return _files[rel]


def def_prototype(row):
    f = F(row['file'])
    i = row['line'] - 1
    out = []
    while i < len(f.lines):
        l = re.sub(r'/\*.*?\*/', '', f.lines[i])
        l = re.sub(r'//.*$', '', l)
        i += 1
        if l.strip().startswith('#') or not l.strip():
            continue
        out.append(l)
        if '{' in l:
            break
    text = ' '.join(x.strip() for x in out)
    text = text.split('{', 1)[0].strip()
    text = re.sub(r'\s+', ' ', text)
    return text + ';'


def owner_header(c, forced=None):
    if forced:
        return forced, True
    hdr = [r for r in c['rows'] if r['file'].startswith('include/') and PC.compatible(c['ref'], r['sig'])]
    if hdr:
        return hdr[0]['file'], False
    d = [r for r in c['rows'] if r['kind'] == 'def']
    if d:
        stem = Path(d[0]['file']).with_suffix('.h')
        cand = Path('include') / Path(*stem.parts[1:])
        if (S.REPO / cand).is_file():
            return cand.as_posix(), True
    return None, True


def include_text(header):
    return '#include "%s"' % header[len('include/'):]


def unit_files(rel):
    return S.unit_files(rel)


def used_in_unit(rel, names):
    pat = re.compile(r'\b(' + '|'.join(map(re.escape, names)) + r')\b')
    return sum(1 for r in unit_files(rel) for l in F(r).live() if pat.search(l))


def has_include(rel, header):
    inc = include_text(header)
    pat = re.compile(r'^\s*#\s*include\s+"%s"' % re.escape(header[len('include/'):]))
    for r in unit_files(rel):
        f = F(r)
        if header in f.added_includes:
            return True
        if any(pat.match(l) for l in f.live()):
            return True
    return False


def add_include(rel, header, before_line):
    f = F(rel)
    idx = [i for i, l in enumerate(f.lines) if re.match(r'\s*#\s*include\s+"', l) and i not in f.dead]
    pos = None
    for i in idx:
        if i < before_line:
            pos = i
    if pos is None:
        pos = idx[0] if idx else -1
    f.after[pos].append(include_text(header))
    f.added_includes.add(header)
    f.dirty = True
    return pos + 1


def add_include_to_header(rel, owner):
    """include the owner header from another header: after its last #include, else after its guard's #define, else first"""
    f = F(rel)
    last = None
    for i, l in enumerate(f.lines):
        if i in f.dead:
            continue
        if re.match(r'\s*#\s*include\s+"', l):
            last = i
    if last is None:
        for i, l in enumerate(f.lines):
            if i not in f.dead and re.match(r'\s*#\s*define\s+\w+\s*$', l):
                last = i
                break
    f.after[last if last is not None else -1].append(include_text(owner))
    f.added_includes.add(owner)
    f.dirty = True


def stmt_span(f, line):
    i = line - 1
    return i, stmt_end(f.lines, i)


# The `// FUN_xxxxxxxx` marker above a definition names the retail function and is read by verify.py: no edit may touch one.
MARKER = re.compile(r'^\s*//\s*FUN_[0-9A-Fa-f]{8}\b')


def marker_lines(lines):
    return [l.strip() for l in lines if MARKER.match(l)]


def rename_in_unit(rel, old_names, new):
    pat = re.compile(r'\b(' + '|'.join(map(re.escape, old_names)) + r')\b')
    n = 0
    for r in unit_files(rel):
        f = F(r)
        for k, l in enumerate(f.lines):
            if k not in f.dead and not MARKER.match(l) and pat.search(l):
                f.lines[k] = pat.sub(new, l)
                f.dirty = True
                n += 1
    return n


def split_params(text):
    out, depth, cur = [], 0, ''
    for ch in text:
        if ch == '(':
            depth += 1
        elif ch == ')':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    out.append(cur.strip())
    return out


def param_type_and_name(p):
    """('unsigned short', 'x') / ('s32', '') for a parameter declaration"""
    p = p.strip()
    m = re.match(r'^(.*?)(\b[A-Za-z_]\w*)\s*(\[[^\]]*\])?$', p)
    if m and m.group(1).strip() and not re.match(r'^(const|volatile|unsigned|signed|struct|union|enum|int|char|short|long|float|double|void)$', m.group(2)):
        return (m.group(1).strip() + (m.group(3) or ''), m.group(2))
    return (p, '')


def retype_def_params(d, ptypes):
    """replace parameter types of the (single-line) definition d in memory: ptypes {index: type text}; error string or None"""
    f = F(d['file'])
    name = d['name']
    for i in range(d['line'] - 1, min(d['line'] + 6, len(f.lines))):
        l = f.lines[i]
        m = re.search(r'\b%s\s*\(' % re.escape(name), l)
        if not m or re.match(r'^\s*(#|//|/\*)', l):
            continue
        start = m.end()
        depth, k = 1, start
        while k < len(l) and depth:
            depth += (l[k] == '(') - (l[k] == ')')
            k += 1
        if depth:
            return 'multi-line definition parameters: manual'
        inner = l[start:k - 1]
        ps = split_params(inner)
        if len(ps) == 1 and ps[0] in ('', 'void'):
            return 'definition has no parameters'
        new = []
        for idx, prm in enumerate(ps):
            if idx in ptypes:
                t, nm = param_type_and_name(prm)
                new.append(ptypes[idx] + (' ' + nm if nm else ''))
            else:
                new.append(prm)
        f.lines[i] = l[:start] + ', '.join(new) + l[k - 1:]
        f.dirty = True
        return None
    return 'definition line not found for the parameters: manual'


def retype_def_return(d, ret):
    """rewrite the return type of the definition d (in memory); returns an error string or None"""
    f = F(d['file'])
    name = d['name']
    pat = re.compile(r'^(\s*)((?:[\w\s\*]*?)\b)(\**\s*)%s\s*\(' % re.escape(name))
    for i in range(d['line'] - 1, min(d['line'] + 6, len(f.lines))):
        m = pat.match(f.lines[i])
        if m and not re.match(r'^\s*(static|inline|#|//|/\*)', f.lines[i]):
            prefix = m.group(2) + m.group(3)
            if re.search(r'\b(static|inline|extern)\b', prefix):
                return 'static/inline/extern definition: manual'
            f.lines[i] = m.group(1) + ret + ' ' + f.lines[i][len(m.group(1)) + len(prefix):].lstrip()
            f.dirty = True
            return None
    return 'definition line not found for the return type: manual'


def strip_local_decls(rel, name):
    """delete the file-scope declarations (not definitions) of `name` in the files of rel's unit; -> number deleted"""
    n = 0
    pat = re.compile(r'^\s*(?:extern\s+)?[A-Za-z_][\w\s\*]*?\b%s\s*\(' % re.escape(name))
    for r in unit_files(rel):
        f = F(r)
        for i, l in enumerate(f.lines):
            if i in f.dead or not pat.match(l) or l.lstrip().startswith(('return', '#', '//', '/*')):
                continue
            j = stmt_end(f.lines, i)
            if j is None:
                continue
            stmt = ' '.join(x.strip() for x in f.lines[i:j + 1])
            if '{' in stmt or stmt.count(';') != 1 or not stmt.rstrip().endswith(';'):
                continue
            f.kill(i, j)
            n += 1
    return n


def given_prototype(text):
    """-> (prototype statement, function name) of a prototype typed on the command line; (None, None) when it has no parameter list"""
    t = re.sub(r'\s+', ' ', text.strip())
    t = re.sub(r'^extern\s+', '', t)
    if not t.endswith(';'):
        t += ';'
    m = re.match(r'^[^()]*?\b(\w+)\s*\(', t)
    if not m or '(' not in t or ')' not in t:
        return None, None
    return t, m.group(1)


def proto_unit(c):
    """a unit that sees the function (the first caller's), for resolving the types of a prototype with no definition"""
    for r in c['rows']:
        if r['file'].startswith('src/') and r['file'].endswith('.c'):
            return r['file']
    for r in c['rows']:
        for u in r.get('units') or ():
            return u
    return None


def process(name, c, args):
    notes = []
    defs = [r for r in c['rows'] if r['kind'] == 'def']
    given = (args.get('proto_for') or {}).get(name)
    if given:
        # a function with no C definition (retail asm, a vendor library): the prototype typed by the user is the reference
        proto, real = given_prototype(given)
        if proto is None:
            return ['--proto has no parameter list: manual']
        if defs:
            return ['--proto is for functions with no C definition (%s defines it): drop --proto: manual' % defs[0]['file']]
        unit = proto_unit(c)
        if unit is None:
            return ['no unit sees the function: manual']
        if not args.get('header'):
            return ['--proto needs --header (the owner header): manual']
        d = {'name': real, 'file': unit, 'line': 0, 'knr': False, 'kind': 'proto'}
    elif not defs:
        return ['no definition: skipped (retail evidence needed)']
    else:
        d = defs[0]
        real = d['name']
        if d['knr']:
            return ['K&R definition: manual']
    if args.get('ret'):
        msg = retype_def_return(d, args['ret'])
        if msg:
            return [msg]
        notes.append('definition return type -> ' + args['ret'])
    if args.get('ptypes'):
        msg = retype_def_params(d, args['ptypes'])
        if msg:
            return [msg]
        notes.append('definition parameter types -> %s' % args['ptypes'])
    if not given:
        proto = def_prototype(d)
    if re.match(r'^(static|inline)\b', proto):
        return ['static definition: manual']
    header, need = owner_header(c, args.get('header'))
    if header is None:
        return ['no owner header found: pass --header']
    if given and any(r['file'] == header for r in c['rows']):
        need = False            # the owner header already declares it: that statement is retyped below, not declared twice
    aliases = S.aliases(name, c) - {real}
    notes.append('owner header %s (%s); real name %s' % (header, 'add prototype' if need else 'existing', real))
    if need:
        hf = F(header)
        k = None
        for q in range(len(hf.lines) - 1, -1, -1):
            if re.match(r'\s*#\s*endif', hf.lines[q]) and q not in hf.dead:
                k = q
                break
        if k is None:
            return notes + ['header has no #endif']
        import pu_types as T
        got = T.proto_type_ids(proto)
        if got is None:
            return notes + ['prototype without a readable parameter list, or a function-pointer parameter: manual']
        ids, tags = got
        try:
            vis, vtags = T.visible_names(header, d['file'])
        except RuntimeError as exc:
            return notes + ['cannot preprocess %s: %s' % (header, exc)]
        fwd = []
        incs = []
        import pu_types as TI
        deffiles = tuple(unit_files(d['file']))
        for t in dict.fromkeys(ids):
            if t in vis or t in T.KEYWORDS:
                continue
            ents = TI.lookup(t, deffiles)
            alias = [e for e in ents if e[0] == 'alias']
            if alias:
                proto = re.sub(r'\b%s\b' % re.escape(t), alias[0][2], proto)
                notes.append('type %s -> %s in the prototype' % (t, alias[0][2]))
                continue
            full = [e for e in ents if e[0] in ('struct', 'union')]
            enums = [e for e in ents if e[0] == 'enum' and e[1].startswith('include/')]
            if full:
                fwd.append('typedef %s %s %s;' % (full[0][0], t, t))
            elif enums:
                incs.append(enums[0][1])
            else:
                hits = [str(q.relative_to(REPO)).replace(chr(92), '/') for q in (S.REPO / 'include').rglob('*.h')
                        if re.search(r'typedef[^;]*\b%s\b' % re.escape(t), q.read_bytes().decode('latin-1'))]
                if len(hits) == 1:
                    incs.append(hits[0])
                else:
                    return notes + ['type %s is not visible in %s (%s): manual' % (t, header, 'unknown' if not hits else 'several headers')]
        for g in dict.fromkeys(incs):
            if g == header:
                continue
            last = None
            for q, l in enumerate(hf.lines):
                if re.match(r'\s*#\s*include\s+"', l) and q not in hf.dead:
                    last = q
            hf.after[last if last is not None else -1].append(include_text(g))
            notes.append('header includes ' + g)
        for t in tags:
            if t not in vtags:
                fwd.append('struct %s;' % t)
        hf.after[k - 1].extend(fwd + [proto, ''])
        hf.dirty = True
        notes.append('header += ' + ' '.join(fwd) + (' ' if fwd else '') + proto[:120])
    todo = collections.defaultdict(list)
    for r in c['rows']:
        if r['kind'] == 'def':
            continue
        if r.get('view'):
            continue            # a caller's evidenced retail view (config/retail_view_allowlist.txt) stays as it is
        variant = bool(args.get('ret') or args.get('ptypes') or given)
        if r['file'] == header and not need and not variant:
            continue
        if r['file'].startswith('include/'):
            if given and r['file'] != header:
                # another header's own copy of the declaration: the owner header has the prototype now, so that header includes it
                f = F(r['file'])
                i, j = stmt_span(f, r['line'])
                if j is None:
                    notes.append('header site %s:%d: statement end not found' % (r['file'], r['line']))
                    continue
                f.kill(i, j)
                f.dirty = True
                if not has_include(r['file'], header):
                    add_include_to_header(r['file'], header)
                notes.append('dropped the declaration in %s:%d (it includes %s)' % (r['file'], r['line'], header))
                continue
            if variant or not PC.compatible(c['ref'], r['sig']):
                f = F(r['file'])
                i, j = stmt_span(f, r['line'])
                if j is None:
                    notes.append('header site %s:%d: statement end not found' % (r['file'], r['line']))
                    continue
                f.kill(i + 1, j)
                f.lines[i] = proto
                f.dirty = True
                notes.append('retyped header %s:%d' % (r['file'], r['line']))
            continue
        if r['block']:
            notes.append('block-scope declaration %s:%d: manual' % (r['file'], r['line']))
            continue
        todo[r['file']].append(r)
    for rel, rows in todo.items():
        f = F(rel)
        first = min(r['line'] for r in rows)
        for r in sorted(rows, key=lambda r: -r['line']):
            i, j = stmt_span(f, r['line'])
            if j is None:
                notes.append('%s:%d: statement end not found' % (rel, r['line']))
                continue
            stmt = ' '.join(x.strip() for x in f.lines[i:j + 1])
            if stmt.count(';') != 1 or re.search(r'\)\s*,\s*\*?\s*\w+\s*\(', stmt):
                notes.append('%s:%d: multi-declarator: manual' % (rel, r['line']))
                continue
            f.kill(i, j)
        used = used_in_unit(rel, aliases | {real})
        if used and not has_include(rel, header):
            at = add_include(rel, header, first - 1)
            notes.append('%s: include added at line %d' % (rel, at + 1))
        if aliases and used:
            n = rename_in_unit(rel, aliases, real)
            if n:
                notes.append('%s: %d line(s) renamed to %s' % (rel, n, real))
    return notes


def stmt_end(lines, i):
    """index of the last line of the declaration statement that starts at lines[i] (0-based), or None"""
    depth = 0
    seen = False
    j = i
    while j < len(lines) and j < i + 12:
        for ch in lines[j]:
            if ch == '(':
                depth += 1
                seen = True
            elif ch == ')':
                depth -= 1
        if seen and depth == 0 and ';' in lines[j]:
            return j
        j += 1
    return None
