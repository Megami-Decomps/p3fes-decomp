#!/usr/bin/env python3
"""Stale-name gate: an identifier renamed away must not survive in prose, templates, tool docstrings or comments.

config/rename_history.tsv lists old -> new identifier pairs (`old<TAB>new<TAB>since`, `-` when nothing replaced it). `--check` fails
when an OLD name that no longer exists as an identifier is written in

  * docs/**/*.md (not docs/notes/, which stays as written), README.md, AGENTS.md,
  * config/data_tables/*.md.in,
  * the comments and docstrings of tools/**/*.py,
  * the comments of src/**/*.c, include/**/*.h and the other C headers,

unless the line says it is history (formerly, previously, renamed, old name, upstream name, the proposed name ...) or
config/stale_names_allow.txt lists it (`path-glob | name-or-* | reason`: a dated history doc, an example of a name class, a
narrative of a past mismatch). A name still spelled by code (an identifier of src/ or include/, a registered symbol, a Python
name in tools/, a file name or stem) is not stale, whatever the history says.

The history file records `# mined-through: REV`. `--check` also mines every rename made after REV (a word diff of src/ and include/
against the working tree, so an uncommitted rename counts), restricted to names that were code identifiers at REV: a lane cannot
leave stale prose by forgetting to record its renames. When REV is not in the clone the pending mining is skipped with a note.

  python tools/stale_names.py --check                     the gate (exit 1 on a finding)
  python tools/stale_names.py --list                      the same findings, always exit 0
  python tools/stale_names.py --mine BASE [--write]       mine pairs from `git diff BASE..HEAD` (word diff of src/ and include/);
                                                          --write merges them into the history file (never overwrites a row) and
                                                          moves `mined-through` to HEAD (--through REV to pick another)
  python tools/stale_names.py --add OLD NEW [--since L]   append one pair by hand (a rename the word diff cannot see)

After a rename lane, run `--mine <the gate it started from> --write`, then `--check`, and fix the findings by respelling the
prose (never by deleting the history row).
"""
import argparse
import fnmatch
import io
import os
import re
import subprocess
import sys
import tokenize
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HISTORY = 'config/rename_history.tsv'
ALLOW = 'config/stale_names_allow.txt'

TOKEN = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
# Same comment / string stripper as tools/gen_data_tables_doc.py: quoted strings never start comments.
NON_CODE = re.compile(r'''//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*' ''', re.S | re.X)
# A line that talks about the old name on purpose.
HISTORY_WORDS = re.compile(
    r'\b(formerly|previously|renamed|old name|older name|the old|its old|their old|was named|was called|were called|used to be|'
    r'the proposed|upstream (?:map )?(?:name|called|named)|upstream called|former|originally)\b|\bex-', re.I)
SKIP_DIRS = {'.git', 'build', '__pycache__', '.pytest_cache', 'node_modules', 'asm', 'assets'}
# Names that carry no meaning without their owner (hex fragments, generic parameter names): never recorded.
GENERIC = re.compile(r'^(?:x[0-9a-fA-F]+|param\d+|temp_\d+|var_\w+|arg\d+|FUN_[0-9a-fA-F]+)$')


def specific(name):
    """True for an identifier that cannot be an ordinary word: long enough and camelCase, snake_case or with a digit."""
    return len(name) >= 6 and bool(re.search(r'[A-Z]', name[1:]) or '_' in name or re.search(r'\d', name)) \
        and not GENERIC.match(name)


# ---- the two committed files -------------------------------------------------------------------------------------

def load_history(root):
    """old -> (new, since) from config/rename_history.tsv ('#' lines and blanks ignored)."""
    out = {}
    path = Path(root) / HISTORY
    if not path.is_file():
        return out
    for n, line in enumerate(path.read_text(encoding='utf-8').splitlines(), 1):
        if not line.strip() or line.startswith('#'):
            continue
        cols = line.split('\t')
        if len(cols) < 2 or not TOKEN.fullmatch(cols[0]):
            raise ValueError(f'{HISTORY}:{n}: expected old<TAB>new[<TAB>since]')
        out.setdefault(cols[0], (cols[1], cols[2] if len(cols) > 2 else ''))
    return out


def load_allow(root):
    """[(path glob, name or '*', reason)] from config/stale_names_allow.txt (`path | name | reason`)."""
    out = []
    path = Path(root) / ALLOW
    if not path.is_file():
        return out
    for n, line in enumerate(path.read_text(encoding='utf-8').splitlines(), 1):
        if not line.strip() or line.startswith('#'):
            continue
        cols = [c.strip() for c in line.split('|')]
        if len(cols) != 3 or not all(cols):
            raise ValueError(f'{ALLOW}:{n}: expected `path-glob | name-or-* | reason`')
        out.append((cols[0], cols[1], cols[2]))
    return out


# ---- what still exists ---------------------------------------------------------------------------------------------

def walk(root, subdirs, suffixes):
    for sub in subdirs:
        base = Path(root) / sub
        if not base.is_dir():
            continue
        for dirpath, dirnames, filenames in os.walk(base):
            dirnames[:] = sorted(d for d in dirnames if d not in SKIP_DIRS)
            for name in sorted(filenames):
                if name.endswith(suffixes):
                    yield Path(dirpath) / name


def read(path):
    return path.read_bytes().decode('latin-1')


def python_code_names(text):
    """NAME tokens of Python code (no comments or strings)."""
    names = set()
    try:
        for tok in tokenize.generate_tokens(io.StringIO(text).readline):
            if tok.type == tokenize.NAME:
                names.add(tok.string)
    except (tokenize.TokenError, IndentationError, SyntaxError):
        names.update(TOKEN.findall(text))
    return names


def current_names(root):
    """Every spelling that still exists: C identifiers, registered symbols, Python names of tools/, file names and stems."""
    root = Path(root)
    names = set()
    for path in walk(root, ('src', 'include'), ('.c', '.h')):
        names.update(TOKEN.findall(NON_CODE.sub(' ', read(path))))
    for reg in ('config/symbol_addrs.txt', 'config/symbols_recovered.txt', 'config/symbol_aliases.txt'):
        path = root / reg
        if path.is_file():
            for line in read(path).splitlines():
                m = re.match(r'\s*([A-Za-z_][A-Za-z0-9_]*)\s*=', line)
                if m:
                    names.add(m.group(1))
    for path in walk(root, ('tools', 'tests'), ('.py',)):
        names.update(python_code_names(read(path)))
    for sub in ('src', 'include', 'docs', 'tools', 'tests', 'config'):
        base = root / sub
        if not base.is_dir():
            continue
        for dirpath, dirnames, filenames in os.walk(base):
            dirnames[:] = [d for d in dirnames if d not in SKIP_DIRS]
            for name in filenames:
                names.add(name)
                names.add(name.split('.')[0])
    return names


# ---- the prose that is scanned ------------------------------------------------------------------------------------

def doc_files(root):
    root = Path(root)
    for path in walk(root, ('docs',), ('.md',)):
        rel = path.relative_to(root).as_posix()
        if not rel.startswith('docs/notes/'):
            yield path, 'doc'
    for name in ('README.md', 'AGENTS.md'):
        if (root / name).is_file():
            yield root / name, 'doc'
    for path in walk(root, ('config/data_tables',), ('.in',)):
        yield path, 'doc'


def c_comment_lines(text):
    """(line number, comment text) for every line of every C comment."""
    for m in NON_CODE.finditer(text):
        s = m.group(0)
        if not s.startswith(('//', '/*')):
            continue
        first = text.count('\n', 0, m.start()) + 1
        for i, line in enumerate(s.split('\n')):
            yield first + i, line


def python_comment_lines(text):
    """(line number, text) of the comments and docstrings of a Python file."""
    try:
        toks = list(tokenize.generate_tokens(io.StringIO(text).readline))
    except (tokenize.TokenError, IndentationError, SyntaxError):
        return
    prev = None
    for tok in toks:
        if tok.type == tokenize.COMMENT:
            yield tok.start[0], tok.string
        elif tok.type == tokenize.STRING and prev in (None, tokenize.NEWLINE, tokenize.INDENT, tokenize.DEDENT, tokenize.NL):
            if tok.string.lstrip('rbfuRBFU').startswith(('"""', "'''")):
                for i, line in enumerate(tok.string.split('\n')):
                    yield tok.start[0] + i, line
        if tok.type not in (tokenize.NL, tokenize.COMMENT):
            prev = tok.type


def prose_lines(root):
    """(relative path, line number, text) of every scanned line."""
    root = Path(root)
    for path, _ in doc_files(root):
        rel = path.relative_to(root).as_posix()
        for n, line in enumerate(path.read_bytes().decode('utf-8', 'replace').split('\n'), 1):
            yield rel, n, line
    for path in walk(root, ('src', 'include'), ('.c', '.h')):
        rel = path.relative_to(root).as_posix()
        for n, line in c_comment_lines(read(path)):
            yield rel, n, line
    for path in walk(root, ('tools',), ('.py',)):
        rel = path.relative_to(root).as_posix()
        for n, line in python_comment_lines(path.read_bytes().decode('utf-8', 'replace')):
            yield rel, n, line


def check(root=ROOT, pending=False):
    """[(path, line, old, new, since, text)] for every stale spelling (pending: also the renames since mined-through)."""
    root = Path(root)
    history = load_history(root)
    if pending:
        for old, row in pending_renames(root).items():
            history.setdefault(old, row)
    allow = load_allow(root)
    alive = current_names(root)
    stale = {old: v for old, v in history.items() if old not in alive}
    if not stale:
        return []
    findings = []
    keys = frozenset(stale)
    for rel, n, text in prose_lines(root):
        words = keys.intersection(TOKEN.findall(text))
        if not words or HISTORY_WORDS.search(text):
            continue
        for old in sorted(words):
            if any(fnmatch.fnmatch(rel, glob) and name in ('*', old) for glob, name, _ in allow):
                continue
            new, since = stale[old]
            findings.append((rel, n, old, new, since, text.strip()))
    return findings


# ---- mining ---------------------------------------------------------------------------------------------------------

def parse_word_diff(text):
    """Pair removed and added identifier words of one change (equal-length runs). Returns {(old, new): count}."""
    pairs = {}
    removed, added = [], []

    def flush():
        nonlocal removed, added
        if removed and added and len(removed) == len(added):
            for o, n in zip(removed, added):
                if o != n and TOKEN.fullmatch(o) and TOKEN.fullmatch(n):
                    pairs[(o, n)] = pairs.get((o, n), 0) + 1
        removed, added = [], []

    for line in text.split('\n'):
        if line.startswith(('diff --git', '@@')):
            flush()
        elif line.startswith(('--- ', '+++ ', 'index ')):
            continue
        elif line.startswith('-'):
            if added:
                flush()
            removed.append(line[1:])
        elif line.startswith('+'):
            added.append(line[1:])
        else:
            flush()
    flush()
    return pairs


def code_names_at(rev, root=ROOT):
    """Identifiers of the C code (comments and strings stripped) of src/ and include/ at a revision."""
    root = str(root)
    ls = subprocess.run(['git', '-C', root, 'ls-tree', '-r', rev, '--', 'src', 'include'],
                        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=True).stdout.decode('latin-1')
    shas = [line.split('\t', 1)[0].split()[2] for line in ls.splitlines() if line.split('\t', 1)[1].endswith(('.c', '.h'))]
    proc = subprocess.Popen(['git', '-C', root, 'cat-file', '--batch'], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    names = set()
    for sha in shas:
        proc.stdin.write(sha.encode() + b'\n')
        proc.stdin.flush()
        size = int(proc.stdout.readline().split()[2])
        data = proc.stdout.read(size)
        proc.stdout.read(1)
        names.update(TOKEN.findall(NON_CODE.sub(' ', data.decode('latin-1'))))
    proc.stdin.close()
    proc.stdout.close()
    proc.wait()
    return names


def mine(base, root=ROOT, head='HEAD'):
    """{old: (new, count)}: identifiers of the code at BASE replaced by the word diff to HEAD (None = the working tree)
    that no longer exist anywhere."""
    cmd = ['git', '-C', str(root), 'diff', '-U0', '--word-diff=porcelain', r'--word-diff-regex=[A-Za-z_][A-Za-z0-9_]*',
           '--diff-filter=M', '--no-renames', base] + ([head] if head else []) + ['--', 'src', 'include']
    out = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=True).stdout.decode('latin-1')
    was = code_names_at(base, root)
    alive = current_names(root)
    best = {}
    for (old, new), count in parse_word_diff(out).items():
        if not specific(old) or old in alive or old not in was:
            continue
        if old not in best or (new in alive, count) > (best[old][0] in alive, best[old][1]):
            best[old] = (new, count)
    return best


def mined_through(root):
    """The revision the history file is complete up to ('# mined-through: REV'), or None."""
    path = Path(root) / HISTORY
    if path.is_file():
        for line in path.read_text(encoding='utf-8').splitlines():
            m = re.match(r'#\s*mined-through:\s*([0-9a-fA-F]{7,40})\b', line)
            if m:
                return m.group(1)
    return None


def pending_renames(root):
    """Renames made after the recorded revision (including uncommitted ones): {old: (new, 'pending')}, {} when git or the
    revision is unavailable."""
    rev = mined_through(root)
    if not rev:
        return {}
    try:
        return {old: (new, 'pending') for old, (new, _) in mine(rev, root, None).items()}
    except (subprocess.CalledProcessError, OSError):
        print(f'stale names: revision {rev} is not in this clone, pending renames not checked', file=sys.stderr)
        return {}


def write_history(root, rows, since, through=None):
    """Merge {old: new} into the history file; an existing row is kept. Returns the number of rows added."""
    path = Path(root) / HISTORY
    have = load_history(root)
    header = [
        '# Renamed identifiers: old<TAB>new<TAB>since. tools/stale_names.py --check fails when an old name that no longer exists',
        '# in code is written in docs, templates, tool docstrings or comments. `-` = nothing replaced it. Append with',
        '# `python tools/stale_names.py --mine BASE --write` after a rename lane; never delete a row to silence the gate.',
    ]
    if path.is_file():
        lines = path.read_text(encoding='utf-8').splitlines()
    else:
        lines = list(header)
    if through:
        lines = [l for l in lines if not l.startswith('# mined-through:')]
        at = max((i + 1 for i, l in enumerate(lines) if l.startswith('#')), default=0)
        lines.insert(at, f'# mined-through: {through}')
    added = 0
    for old in sorted(rows):
        if old in have:
            continue
        lines.append(f'{old}\t{rows[old]}\t{since}')
        added += 1
    path.write_text('\n'.join(lines) + '\n', encoding='utf-8', newline='\n')
    return added


# ---- command line ---------------------------------------------------------------------------------------------------

def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument('--check', action='store_true', help='fail on a stale name')
    mode.add_argument('--list', action='store_true', help='list the findings, exit 0')
    mode.add_argument('--mine', metavar='BASE', help='mine renames from git diff BASE..HEAD')
    mode.add_argument('--add', nargs=2, metavar=('OLD', 'NEW'), help='append one pair')
    ap.add_argument('--write', action='store_true', help='with --mine: merge into config/rename_history.tsv')
    ap.add_argument('--since', default='', help='label stored with new rows (default: the BASE rev)')
    ap.add_argument('--through', default='', help='with --mine --write: record `mined-through: REV` (default: HEAD)')
    ap.add_argument('--no-pending', action='store_true', help='with --check/--list: skip the renames since mined-through')
    ap.add_argument('--root', default=str(ROOT), help=argparse.SUPPRESS)
    args = ap.parse_args(argv)
    root = Path(args.root)
    if args.add:
        old, new = args.add
        if not TOKEN.fullmatch(old):
            ap.error('OLD must be an identifier')
        print(f'{write_history(root, {old: new}, args.since or "manual")} row(s) added')
        return 0
    if args.mine:
        rows = mine(args.mine, root)
        if args.write:
            through = args.through or subprocess.run(['git', '-C', str(root), 'rev-parse', '--short=10', 'HEAD'],
                                                     stdout=subprocess.PIPE, check=True).stdout.decode().strip()
            added = write_history(root, {o: n for o, (n, _) in rows.items()}, args.since or args.mine[:10], through)
            print(f'{added} row(s) added of {len(rows)} mined; mined-through {through}')
        else:
            for old, (new, count) in sorted(rows.items()):
                print(f'{old}\t{new}\t{count}')
            print(f'{len(rows)} renamed identifiers (use --write to record them)', file=sys.stderr)
        return 0
    findings = check(root, pending=not args.no_pending)
    for rel, n, old, new, since, text in findings:
        hint = f'use {new}' if new != '-' else 'no replacement recorded'
        print(f'{rel}:{n}: stale name {old} ({hint}; renamed {since or "earlier"}): {text[:110]}')
    history = load_history(root)
    print(f'stale names: {len(findings)} finding(s), {len(history)} renamed identifiers on record', file=sys.stderr)
    return 1 if findings and args.check else 0


if __name__ == '__main__':
    sys.exit(main())
