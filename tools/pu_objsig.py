"""Object signatures: per function the text bytes and the relocation (offset, type) list, plus a hash of every other section.

    build_base()    compile every unit at the current tree state and store build/proto_unify/base_sigs.json
    sig(path) -> {'funcs': {name: hash}, 'other': hash}
"""
import hashlib, json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from elftools.elf.elffile import ELFFile  # noqa: E402
import build as B  # noqa: E402
import srcunits as SU  # noqa: E402
import toolchain as TC  # noqa: E402

REPO = B.REPO
D = REPO / 'build' / 'proto_unify'
BASE = D / 'base_sigs.json'


def sig(path):
    with open(path, 'rb') as fh:
        e = ELFFile(fh)
        secs = list(e.iter_sections())
        symtab = e.get_section_by_name('.symtab')
        by_sec = {}
        for s in symtab.iter_symbols():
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
                        h.update(('%d:%d:%s' % (r['r_offset'], r['r_info_type'], r.entry.get('r_addend', 0))).encode())
                for nme in by_sec[i]:
                    funcs[nme] = h.hexdigest()
            elif s.name in ('.symtab', '.strtab', '.shstrtab', '.comment') or s['sh_type'] in ('SHT_REL', 'SHT_RELA') or s.name.startswith('.mwcats'):
                continue
            else:
                other.update(s.name.encode())
                other.update(s.data())
        return {'funcs': funcs, 'other': other.hexdigest()}


def compile_unit(rel, outdir):
    src = REPO / rel
    out = outdir / (rel.replace('/', '_') + '.o')
    outdir.mkdir(parents=True, exist_ok=True)
    if out.exists():
        out.unlink()
    argv = B.compile_argv(B.cfg(), src, str(out))
    p = subprocess.run(argv, cwd=B.REPO, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    return rel, p.returncode, out


def build_base():
    units = []
    for p in SU.unit_sources():
        rel = Path(p).resolve().relative_to(REPO).as_posix()
        if rel.startswith(('src/cri', 'src/lib/')):
            continue
        units.append(rel)
    sigs = {}
    with ThreadPoolExecutor(2) as ex:
        for rel, rc, out in ex.map(lambda r: compile_unit(r, D / 'base'), units):
            if rc == 0 and out.exists():
                sigs[rel] = sig(out)
            else:
                sigs[rel] = None
    BASE.write_text(json.dumps(sigs))
    print('base signatures:', sum(1 for v in sigs.values() if v), 'of', len(sigs))
