"""Object signatures: per function the text bytes and, for every relocation, its offset, type and target (an address key, so FUN_/func_/registered
spellings of one function compare equal and a call that lands on another function does not), plus a hash of every other section.

    build_base()    compile every unit at the current tree state in BOTH modes and store build/proto_unify/base_sigs.json (the analysis compile
                    `verify.py` uses, -DNON_MATCHING) and base_sigs_link.json (the compile the link takes the C object from, without it).
                    It records the commit and refuses a tree with uncommitted changes in src/, include/ or config/ (signatures taken from
                    a modified tree prove nothing: the change under test would be part of the baseline) in base_meta.json.
    sig(path) -> {'funcs': {name: hash}, 'other': hash}
"""
import hashlib, json, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from elftools.elf.elffile import ELFFile  # noqa: E402
import build as B  # noqa: E402
import proto_conflicts as PC  # noqa: E402
import srcunits as SU  # noqa: E402
import toolchain as TC  # noqa: E402

REPO = B.REPO
D = REPO / 'build' / 'proto_unify'
BASE = D / 'base_sigs.json'
BASE_LINK = D / 'base_sigs_link.json'
META = D / 'base_meta.json'
WATCHED = ('src', 'include', 'config')          # the paths whose bytes decide an object
OBJECT_CONFIG = ('config/cflags.txt', 'config/compilers.txt')   # the only config files that change how a unit compiles


def decides_objects(path):
    return not path.startswith('config/') or path in OBJECT_CONFIG


def base_path(link=False):
    return BASE_LINK if link else BASE


def git(*args):
    p = subprocess.run(['git', *args], cwd=REPO, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
    return p.stdout


def head():
    return git('rev-parse', 'HEAD').strip()


def edited_files():
    """files under src/, include/ and config/ that differ from HEAD (modified, added, deleted or untracked)"""
    out = []
    for line in git('status', '--porcelain', '--untracked-files=all', '--', *WATCHED).splitlines():
        path = line[3:].strip().strip('"')
        if ' -> ' in path:
            path = path.split(' -> ')[1]
        if path and decides_objects(path):
            out.append(path)
    return sorted(set(out))


def meta():
    """the provenance of the stored signatures: {'head': sha, 'dirty': [files]}; None when there is none"""
    try:
        return json.loads(META.read_text())
    except (OSError, ValueError):
        return None


def sig(path):
    with open(path, 'rb') as fh:
        e = ELFFile(fh)
        secs = list(e.iter_sections())
        symtab = e.get_section_by_name('.symtab')
        symbols = list(symtab.iter_symbols())
        by_sec = {}
        for s in symbols:
            if s['st_info']['type'] == 'STT_FUNC':
                by_sec.setdefault(s['st_shndx'], []).append(s.name)
        relocs = {}
        for i, s in enumerate(secs):
            if s['sh_type'] in ('SHT_REL', 'SHT_RELA'):
                relocs.setdefault(s['sh_info'], []).append(s)
        funcs, other = {}, hashlib.sha1()
        for i, s in enumerate(secs):
            if s.name.startswith('.text') and i in by_sec:
                h = hashlib.sha1(s.data())
                for rs in relocs.get(i, []):
                    for r in rs.iter_relocations():
                        sym = symbols[r['r_info_sym']] if r['r_info_sym'] < len(symbols) else None
                        # an extern or a function names its target; a local label (@n, a section) is numbered by the compiler and does not
                        target = sym.name if sym is not None and (sym['st_shndx'] == 0 or sym['st_info']['type'] == 'STT_FUNC') else ''
                        h.update(('%d:%d:%s:%s' % (r['r_offset'], r['r_info_type'], r.entry.get('r_addend', 0), PC.function_key(target) if target else '')).encode())
                for nme in by_sec[i]:
                    funcs[nme] = h.hexdigest()
            elif s.name in ('.symtab', '.strtab', '.shstrtab', '.comment') or s['sh_type'] in ('SHT_REL', 'SHT_RELA') or s.name.startswith('.mwcats'):
                continue
            else:
                other.update(s.name.encode())
                other.update(s.data())
        return {'funcs': funcs, 'other': other.hexdigest()}


def command(rel, out, link=False):
    """the compile command of a unit in one mode; None when the mode does not apply (the link takes an ee-gcc unit's bytes from retail)"""
    src = REPO / rel
    cfg = B.cfg()
    if not link:
        return B.compile_argv(cfg, src, str(out))
    if TC.COMPILERS[TC.unit_compiler_id(src)].kind != 'mwcc':
        return None
    binary, flags = TC.mwcc_invocation(src, cfg, cfg['compile_flags'], src, link=True)
    return [binary, *flags, '-c', str(src), '-o', str(out)]


def compile_unit(rel, outdir, link=False):
    out = outdir / (rel.replace('/', '_') + '.o')
    outdir.mkdir(parents=True, exist_ok=True)
    if out.exists():
        out.unlink()
    argv = command(rel, out, link)
    if argv is None:
        return rel, None, out
    p = subprocess.run(argv, cwd=B.REPO, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    return rel, p.returncode, out


def build_base(force=False, only=None):
    """compile the units (all, or the `only` list rebuilt into the stored signatures) in both modes; refuses a modified tree unless force"""
    dirty = edited_files()
    if dirty and not force:
        raise SystemExit('proto_unify base: the tree has uncommitted changes in src/, include/ or config/ (%s%s): a baseline taken from it would '
                         'contain them. Commit them (or pass --force to take the baseline anyway, which proves nothing).'
                         % (', '.join(dirty[:4]), ' ...' if len(dirty) > 4 else ''))
    units = []
    for p in SU.unit_sources():
        rel = Path(p).resolve().relative_to(REPO).as_posix()
        if rel.startswith(('src/cri', 'src/lib/')):
            continue
        if only is None or rel in only:
            units.append(rel)
    for link in (False, True):
        sigs = {} if only is None else json.loads(base_path(link).read_text())
        with ThreadPoolExecutor(2) as ex:
            for rel, rc, out in ex.map(lambda r: compile_unit(r, D / ('base_link' if link else 'base'), link), units):
                if rc == 0 and out.exists():
                    sigs[rel] = sig(out)
                else:
                    sigs[rel] = None
        base_path(link).write_text(json.dumps(sigs))
        print('base signatures (%s):' % ('link' if link else 'analysis'), sum(1 for v in sigs.values() if v), 'of', len(sigs))
    META.write_text(json.dumps({'head': head(), 'dirty': dirty, 'forced': bool(force and dirty)}))
