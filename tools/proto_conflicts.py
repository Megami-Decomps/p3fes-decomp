#!/usr/bin/env python3
"""One prototype per function: every declaration and definition of a function, as the build sees it, must agree.

mwcc rejects two disagreeing declarations of one function inside a translation unit ("identifier redeclared"), so a conflict
can only exist ACROSS units: `battle.c` declares `void datSetFatigueCounter(s16, s64)` for itself, `g_data.h` says `u16`, the
definition in `g_data.c` says `u16`. Every call site then compiles against its own private idea of the callee (an argument
widened, a return value sign-extended or not), and the matching work quietly depends on it. protos_lint.py finds calls with
NO prototype; this tool finds the prototypes that DISAGREE.

How it works
  1. each first-party unit is preprocessed exactly as the build compiles it (`mwcc ... -E`, the flags of tools/toolchain.py:
     config/compilers.txt, config/cflags.txt, -Iinclude, -DNON_MATCHING), so macros are expanded and the `#if`s the build
     takes are the ones read; the `/* #line */` markers of the output give every token its file;
  2. a small C declaration parser reads the preprocessed text: file-scope declarations and definitions (a K&R definition
     included) and block-scope `extern` declarations inside bodies; typedef names are resolved, parameter names dropped,
     top-level parameter qualifiers dropped (they do not change the type), arrays and functions decayed to pointers,
     qualifiers of pointees kept (`const char*` is not `char*`), K&R definitions promoted (char/short -> int, float -> double);
  3. the signatures of all units are merged by function name (static functions are local and skipped; a header declaration seen
     by two hundred units counts once). A function whose prototyped declarations do not all have one signature is a conflict;
     the reference is the definition's signature (else a first-party header's, else the most common one) and every other site is a
     disagreeing site, with file:line. An unprototyped `int f();` declaration is compatible with any parameter list but not
     with another return type.

    python tools/proto_conflicts.py                  # the summary: counts and the breakdown by directory and by kind
    python tools/proto_conflicts.py --list           # every conflict with file:line of each site, the definition marked
    python tools/proto_conflicts.py --list NAME ...  # these functions only
    python tools/proto_conflicts.py --gate           # exit 1 above config/proto_conflicts_baseline.txt
    python tools/proto_conflicts.py --update         # ratchet the baseline down (refuses to add a line or raise a count)
    python tools/proto_conflicts.py --json OUT       # the conflicts as JSON

config/proto_conflicts_baseline.txt is `function | count` (count = disagreeing sites). It may only shrink: a function that is
not listed, a count above its line, and a stale line (the function agrees now, or the count is lower) fail the gate.

Retail views. A MATCH caller whose retail translation unit visibly saw another declaration of a callee keeps that declaration as a
per-file prototype in its own .c, listed in config/retail_view_allowlist.txt (`function | caller file | the view | evidence`). A listed
declaration is not a disagreeing site. The owner header carries the TRUE type; the view uses the function's one real name and lives in a
.c (never a header); the evidence names BOTH `true:` (what proves the true type: the callee's own body) and `retail:` (the instruction(s)
of that caller that show the other view). The gate fails a malformed or evidence-less line, a view in a header or under a second
spelling, and a stale line (the declaration is gone, the caller now agrees, or no other declaration carries the true type). The list may
only shrink: `--seed-views` writes entries during the one initial conversion, `--close-views` freezes the set in
config/retail_view_seed.txt, and a line whose function and file are not in that set fails.

    python tools/proto_conflicts.py --seed-views NAME... --in src/X.c --evidence "true: ...; retail: ..."   # initial conversion only
    python tools/proto_conflicts.py --close-views          # freeze the seeded set (no entry can be added afterwards)
"""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
import os
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO / "tools"))

BASELINE = REPO / "config" / "proto_conflicts_baseline.txt"
VIEWS = REPO / "config" / "retail_view_allowlist.txt"
VIEW_SEED = REPO / "config" / "retail_view_seed.txt"
CACHE = REPO / "build" / "proto_conflicts"
VENDOR_PREFIXES = ("src/rw/", "src/sce/", "src/cri/", "src/lib/")
VENDOR_HEADERS = ("include/rw/", "include/cri", "include/sce/", "include/lib/", "include/mw_")
VENDOR_FILES = {"src/libc_core.c", "src/crt0.c", "src/libcdvd.c", "src/_divdi3.c", "src/_moddi3.c"}

# ----------------------------------------------------------------------------------------------------------- tokens

MARKER = re.compile(r'^/\* #line (\d+)\t"([^"]*)"\t/\* stack depth (\d+) \*/')
TOKEN = re.compile(r'''
    (?P<ws>[ \t\r]+)
  | (?P<str>"(?:[^"\\\n]|\\.)*")
  | (?P<chr>'(?:[^'\\\n]|\\.)*')
  | (?P<num>0[xX][0-9a-fA-F]+[uUlL]*|\d+\.\d*(?:[eE][+-]?\d+)?[fFlL]?|\.\d+(?:[eE][+-]?\d+)?[fFlL]?|\d+(?:[eE][+-]?\d+)?[uUlLfF]*)
  | (?P<id>[A-Za-z_]\w*)
  | (?P<punct>\.\.\.|->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|[-+*/%&|^~!<>=?:;,.(){}\[\]#])
''', re.X)

STORAGE = {"static", "extern", "typedef", "register", "auto"}
FUNC_SPECS = {"inline", "__inline", "__inline__", "asm", "__asm", "__asm__"}
QUALS = {"const", "volatile", "restrict", "__restrict", "__restrict__"}
TYPE_KW = {"void", "char", "short", "int", "long", "float", "double", "signed", "unsigned", "_Bool"}
ATTR_KW = {"__attribute__", "__attribute"}
MODE_BITS = {"QI": "char", "HI": "short", "SI": "int", "DI": "long long", "TI": "__int128"}


def apply_mode(typ, attrs):
    """`__attribute__((mode(TI)))` on an integer type changes its width (u_long128 is an unsigned 128-bit integer)."""
    mode = re.search(r"mode\s*\(\s*(\w+)\s*\)", attrs or "")
    if mode and typ is not None and typ[0] == "prim":
        width = MODE_BITS.get(mode.group(1).strip("_").upper())
        if width:
            uns = typ[1].startswith("unsigned")
            if width == "__int128":
                return ("prim", "unsigned __int128" if uns else "__int128", typ[2])
            return ("prim", ("unsigned " if uns else "") + width, typ[2])
    return typ


class ParseError(Exception):
    pass


def tokenize(text):
    """-> (tokens, markers): tokens are (kind, text, lineindex); lineindex counts the text's lines (markers excluded)."""
    toks = []
    chunks = []          # (first lineindex, file path as marked, resume line, depth)
    lineindex = 0
    for line in text.split("\n"):
        m = MARKER.match(line)
        if m:
            chunks.append((lineindex, m.group(2), int(m.group(1)), int(m.group(3))))
            continue
        if line.startswith("#"):
            toks.append(("pragma", line, lineindex))
            lineindex += 1
            continue
        pos = 0
        n = len(line)
        while pos < n:
            t = TOKEN.match(line, pos)
            if not t:
                pos += 1
                continue
            pos = t.end()
            kind = t.lastgroup
            if kind != "ws":
                toks.append((kind, t.group(), lineindex))
        lineindex += 1
    return toks, chunks


# ----------------------------------------------------------------------------------------------------------- types
# ('prim', name, quals) | ('ptr', T, quals) | ('arr', T) | ('func', ret, params|None, variadic) | ('tag', 'struct X', quals)


def with_quals(t, quals):
    quals = tuple(sorted(set(quals)))
    if not quals:
        return t
    if t[0] == "prim":
        return ("prim", t[1], tuple(sorted(set(t[2]) | set(quals))))
    if t[0] == "ptr":
        return ("ptr", t[1], tuple(sorted(set(t[2]) | set(quals))))
    if t[0] == "tag":
        return ("tag", t[1], tuple(sorted(set(t[2]) | set(quals))))
    return t


def strip_quals(t):
    if t[0] in ("prim", "tag"):
        return (t[0], t[1], ())
    if t[0] == "ptr":
        return ("ptr", t[1], ())
    return t


def fmt(t):
    k = t[0]
    q = " ".join(t[2]) if k in ("prim", "ptr", "tag") and t[2] else ""
    if k == "prim" or k == "tag":
        return (q + " " + t[1]).strip()
    if k == "ptr":
        inner = fmt(t[1])
        return inner + "*" + (" " + q if q else "")
    if k == "arr":
        return fmt(t[1]) + "[]"
    if k == "func":
        ps = "?" if t[2] is None else ", ".join(fmt(p) for p in t[2]) + (", ..." if t[3] and t[2] else "..." if t[3] else "")
        if t[2] is not None and not t[2] and not t[3]:
            ps = "void"
        return fmt(t[1]) + " (" + ps + ")"
    return "?"


def int_name(words):
    """canonical integer/float name for a bag of specifier keywords."""
    w = list(words)
    longs = w.count("long")
    uns = "unsigned" in w
    sig = "signed" in w
    if "void" in w:
        return "void"
    if "_Bool" in w:
        return "_Bool"
    if "float" in w:
        return "float"
    if "double" in w:
        return "long double" if longs else "double"
    if "char" in w:
        return "unsigned char" if uns else "signed char" if sig else "char"
    if "short" in w:
        return "unsigned short" if uns else "short"
    if longs >= 2:
        return "unsigned long long" if uns else "long long"
    if longs == 1:
        return "unsigned long" if uns else "long"
    return "unsigned int" if uns else "int"


def promote(t):
    """the type a K&R definition's parameter really has."""
    if t[0] == "prim":
        if t[1] in ("char", "signed char", "unsigned char", "short", "unsigned short", "_Bool"):
            return ("prim", "int", ())
        if t[1] == "float":
            return ("prim", "double", ())
    return t


# ----------------------------------------------------------------------------------------------------------- parser


class Parser:
    def __init__(self, toks):
        self.t = toks
        self.i = 0
        self.typedefs = {}
        self.decls = []          # dicts: name, ret, params, variadic, kind, static, block, lineindex, knr
        self.errors = 0
        self.anon = 0
        self.unknown = set()
        self.pending_attrs = ""

    # -- token helpers
    def peek(self, k=0):
        j = self.i + k
        return self.t[j] if j < len(self.t) else ("eof", "", -1)

    def text(self, k=0):
        return self.peek(k)[1]

    def next(self):
        tok = self.peek()
        self.i += 1
        return tok

    def expect(self, s):
        if self.text() != s:
            raise ParseError(f"expected {s!r}, got {self.text()!r} at token {self.i}")
        self.i += 1

    def skip_balanced(self, open_, close):
        """at `open_`: consume through the matching `close`."""
        depth = 0
        while self.i < len(self.t):
            s = self.t[self.i][1]
            kind = self.t[self.i][0]
            self.i += 1
            if kind in ("str", "chr", "pragma"):
                continue
            if s == open_:
                depth += 1
            elif s == close:
                depth -= 1
                if depth == 0:
                    return
        raise ParseError("unbalanced " + open_)

    def skip_attributes(self):
        """consume `__attribute__((...))` groups; -> text of what was inside (for mode())."""
        inner = []
        while self.text() in ATTR_KW:
            self.i += 1
            start = self.i
            self.skip_balanced("(", ")")
            inner.append(" ".join(x[1] for x in self.t[start:self.i]))
        return " ".join(inner)

    # -- specifiers
    def is_typedef_name(self, tok):
        return tok[0] == "id" and tok[1] in self.typedefs

    def parse_specifiers(self):
        """-> dict(storage=set, quals=set, type=T or None, inline=bool, attrs=str)."""
        storage, quals, words = set(), set(), []
        typ = None
        attrs = ""
        seen_type = False
        while True:
            tok = self.peek()
            s = tok[1]
            if tok[0] == "pragma":
                self.i += 1
                continue
            if tok[0] != "id":
                break
            if s in STORAGE:
                storage.add(s)
            elif s in FUNC_SPECS:
                self.i += 1
                if self.text() == "(" and s.startswith("__asm"):
                    self.skip_balanced("(", ")")
                continue
            elif s in QUALS:
                quals.add("restrict" if s.startswith("__restrict") else s)
            elif s in ATTR_KW:
                attrs += " " + self.skip_attributes()
                continue
            elif s in TYPE_KW:
                words.append(s)
                seen_type = True
            elif s in ("struct", "union", "enum"):
                typ = self.parse_tagged(s)
                seen_type = True
                continue
            elif not seen_type and s in self.typedefs:
                typ = self.typedefs[s]
                seen_type = True
            elif not seen_type and not storage - {"extern", "static"} and (self.peek(1)[0] == "id" or self.text(1) == "*")                     and s not in ATTR_KW and s not in FUNC_SPECS:
                # a type name this unit never defined (a declarations-only part compiled alone): an opaque named type
                self.unknown.add(s)
                typ = ("tag", "typedef " + s, ())
                seen_type = True
            else:
                break
            self.i += 1
        if typ is None and words:
            typ = ("prim", int_name(words), ())
        typ = apply_mode(typ, attrs)
        return dict(storage=storage, quals=quals, type=typ, attrs=attrs, seen_type=seen_type)

    def parse_tagged(self, kw):
        self.i += 1
        self.skip_attributes()
        tag = None
        if self.peek()[0] == "id" and self.text() not in ATTR_KW:
            tag = self.text()
            self.i += 1
        self.skip_attributes()
        if self.text() == "{":
            self.skip_balanced("{", "}")
            if tag is None:
                self.anon += 1
                tag = f"<anon{self.anon}>"
        elif tag is None:
            raise ParseError("tag expected")
        self.skip_attributes()
        return ("tag", f"{kw} {tag}", ())

    # -- declarators
    def parse_params(self):
        """at `(`: -> (params|None, variadic, kr_names|None)."""
        self.expect("(")
        if self.text() == ")":
            self.i += 1
            return None, False, None
        params, variadic = [], False
        # K&R identifier list
        first = self.peek()
        if first[0] == "id" and first[1] not in self.typedefs and first[1] not in TYPE_KW and first[1] not in STORAGE \
                and first[1] not in QUALS and first[1] not in ("struct", "union", "enum") and self.text(1) in (",", ")"):
            names = []
            while True:
                tok = self.next()
                if tok[0] != "id":
                    raise ParseError("identifier list")
                names.append(tok[1])
                if self.text() == ",":
                    self.i += 1
                    continue
                self.expect(")")
                break
            return None, False, names
        while True:
            if self.text() == "...":
                self.i += 1
                variadic = True
            else:
                spec = self.parse_specifiers()
                base = spec["type"] or ("prim", "int", ())
                base = with_quals(base, spec["quals"])
                name, wrap, _kr = self.parse_declarator(abstract_ok=True)
                self.skip_attributes()
                ptype = wrap(base)
                if ptype[0] == "arr":
                    ptype = ("ptr", ptype[1], ())
                elif ptype[0] == "func":
                    ptype = ("ptr", ptype, ())
                params.append(strip_quals(ptype))
            if self.text() == ",":
                self.i += 1
                continue
            self.expect(")")
            break
        if len(params) == 1 and params[0] == ("prim", "void", ()) and not variadic:
            params = []
        return params, variadic, None

    def parse_declarator(self, abstract_ok=False):
        """-> (name|None, wrap(base)->type, knr_names|None)."""
        ptrs = []
        while self.text() == "*":
            self.i += 1
            q = set()
            while self.text() in QUALS or self.text() in ATTR_KW:
                if self.text() in ATTR_KW:
                    self.skip_attributes()
                else:
                    q.add("restrict" if self.text().startswith("__restrict") else self.text())
                    self.i += 1
            ptrs.append(tuple(sorted(q)))
        self.skip_attributes()
        name, inner = None, None
        if self.text() == "(" and (self.text(1) in ("*", "(") or (self.peek(1)[0] == "id" and self.text(1) not in self.typedefs
                                                                  and self.text(1) not in TYPE_KW and self.text(1) not in QUALS
                                                                  and self.text(1) not in ("struct", "union", "enum")
                                                                  and self.text(2) in (")", "[", "("))):
            self.i += 1
            iname, iwrap, ikr = self.parse_declarator(abstract_ok)
            self.expect(")")
            name, inner = iname, iwrap
        elif self.peek()[0] == "id" and self.text() not in TYPE_KW and self.text() not in QUALS and not (
                abstract_ok and self.text() in self.typedefs and False):
            name = self.text()
            self.i += 1
        suffixes = []
        knr = None
        while True:
            self.pending_attrs += " " + self.skip_attributes()
            if self.text() == "[":
                self.skip_balanced("[", "]")
                suffixes.append(("arr",))
            elif self.text() == "(":
                params, variadic, names = self.parse_params()
                suffixes.append(("func", params, variadic))
                if names is not None:
                    knr = names
            else:
                break

        def wrap(base, ptrs=ptrs, suffixes=suffixes, inner=inner):
            t = base
            for q in ptrs:
                t = ("ptr", t, q)
            for s in reversed(suffixes):
                if s[0] == "arr":
                    t = ("arr", t)
                else:
                    t = ("func", t, tuple(s[1]) if s[1] is not None else None, s[2])
            return inner(t) if inner else t

        return name, wrap, knr

    # -- declarations
    def parse_declaration(self, block=False):
        """one declaration (through `;` or a function body)."""
        start_line = self.peek()[2]
        spec = self.parse_specifiers()
        if self.text() == ";":
            self.i += 1
            return
        base = spec["type"]
        base_q = with_quals(base or ("prim", "int", ()), spec["quals"])
        first = True
        while True:
            self.pending_attrs = ""
            name, wrap, knr = self.parse_declarator()
            attrs = self.pending_attrs + self.skip_attributes()
            if self.text() in ("__asm__", "__asm", "asm"):
                self.i += 1
                if self.text() == "(":
                    self.skip_balanced("(", ")")
            attrs += self.skip_attributes()
            typ = wrap(base_q)
            if "typedef" in spec["storage"]:
                typ = apply_mode(typ, attrs)
            if "typedef" in spec["storage"]:
                if name:
                    if typ[0] == "tag" and typ[1].startswith("struct <anon") or typ[0] == "tag" and typ[1].startswith(("union <anon", "enum <anon")):
                        typ = ("tag", typ[1].split(" ")[0] + " " + name, typ[2])
                    self.typedefs[name] = typ
            elif name and typ[0] == "func":
                definition = self.text() == "{" or (knr is not None and self.text() not in (";", ",", "="))
                ret, params, variadic = typ[1], typ[2], typ[3]
                decl = dict(name=name, ret=ret, params=params, variadic=variadic, kind="def" if definition else "decl",
                            static="static" in spec["storage"], block=block, lineindex=start_line, knr=knr is not None)
                if definition:
                    if knr is not None:
                        ptypes = {}
                        while self.text() != "{":
                            dspec = self.parse_specifiers()
                            dbase = with_quals(dspec["type"] or ("prim", "int", ()), dspec["quals"])
                            while True:
                                dname, dwrap, _ = self.parse_declarator()
                                dt = dwrap(dbase)
                                if dt[0] == "arr":
                                    dt = ("ptr", dt[1], ())
                                ptypes[dname] = promote(strip_quals(dt))
                                if self.text() == ",":
                                    self.i += 1
                                    continue
                                break
                            self.expect(";")
                        decl["params"] = tuple(ptypes.get(n, ("prim", "int", ())) for n in knr)
                        decl["variadic"] = False
                    self.decls.append(decl)
                    self.scan_body()
                    return
                self.decls.append(decl)
            if self.text() == "=":
                self.i += 1
                depth = 0
                while self.i < len(self.t):
                    s = self.t[self.i][1]
                    kind = self.t[self.i][0]
                    if kind not in ("str", "chr", "pragma"):
                        if s in ("(", "{", "["):
                            depth += 1
                        elif s in (")", "}", "]"):
                            depth -= 1
                        elif depth == 0 and s in (",", ";"):
                            break
                    self.i += 1
            if self.text() == ",":
                self.i += 1
                first = False
                continue
            self.expect(";")
            return

    def scan_body(self):
        """at `{`: skip the body, parsing the block-scope `extern` declarations in it."""
        self.expect("{")
        depth = 1
        prev = "{"
        while self.i < len(self.t) and depth:
            tok = self.t[self.i]
            s = tok[1]
            if tok[0] in ("str", "chr", "pragma"):
                self.i += 1
                prev = ";" if tok[0] == "pragma" else prev
                continue
            if s == "{":
                depth += 1
            elif s == "}":
                depth -= 1
            elif s == "extern" and prev in ("{", ";", "}"):
                save = self.i
                try:
                    self.parse_declaration(block=True)
                    prev = ";"
                    continue
                except ParseError:
                    self.errors += 1
                    self.i = save + 1
                    prev = s
                    continue
            prev = s
            self.i += 1
        if depth:
            raise ParseError("unbalanced function body")

    def parse(self):
        n = len(self.t)
        while self.i < n:
            tok = self.peek()
            if tok[0] == "pragma" or tok[1] == ";":
                self.i += 1
                continue
            save = self.i
            try:
                self.parse_declaration()
            except ParseError:
                self.errors += 1
                self.resync(save)
        return self.decls

    def resync(self, save):
        """skip to the end of the broken declaration: past the next `;` or a balanced `{...}` at depth 0."""
        self.i = max(self.i, save)
        depth = 0
        while self.i < len(self.t):
            tok = self.t[self.i]
            self.i += 1
            if tok[0] in ("str", "chr", "pragma"):
                continue
            if tok[1] in ("(", "["):
                depth += 1
            elif tok[1] in (")", "]"):
                depth = max(0, depth - 1)
            elif tok[1] == "{":
                depth += 1
            elif tok[1] == "}":
                depth = max(0, depth - 1)
                if depth == 0:
                    return
            elif tok[1] == ";" and depth == 0:
                return


# ----------------------------------------------------------------------------------------------------------- files, lines


def resolve_chunks(chunks, main_path, root):
    """-> [(first lineindex, repo-relative file or None, resume line)]. The marker names are basenames; entering a child, the
    include directives of the including file (searched forward from the last one taken) tell which header was meant."""
    root = Path(root)
    rels = {}            # depth -> repo-relative file currently open at that depth
    names = {}
    cursors = {}
    out = []
    texts = {}
    include_re = re.compile(r'^[ 	]*#[ 	]*include[ 	]+"([^"]+)"', re.M)

    def read(rel):
        if rel not in texts:
            try:
                texts[rel] = (root / rel).read_bytes().decode("latin-1")
            except OSError:
                texts[rel] = ""
        return texts[rel]

    prev_depth = -1
    for first, name, line, depth in chunks:
        if depth == 0:
            rel = main_path
        elif depth > prev_depth:                                   # entering a child of rels[depth - 1]
            rel = None
            parent = rels.get(depth - 1)
            if parent and name not in ("(command-line defines)", ""):
                incs = [m.group(1) for m in include_re.finditer(read(parent))]
                for idx in range(cursors.get(parent, 0), len(incs)):
                    if Path(incs[idx]).name == Path(name).name:
                        base = incs[idx].replace("\\", "/")
                        pdir = str(Path(parent).parent).replace("\\", "/")
                        for cand in (f"{pdir}/{base}", f"include/{base}", f"src/{base}"):
                            if (root / cand).is_file():
                                rel = str(Path(cand)).replace("\\", "/")
                                break
                        cursors[parent] = idx + 1
                        break
            if rel is None and name not in ("(command-line defines)", ""):
                for cand in (f"include/{name}", f"src/{name}", name):
                    if (root / cand).is_file():
                        rel = cand
                        break
        else:                                                       # resuming a file that is still open
            rel = rels.get(depth)
        if rel is not None:
            rel = os.path.normpath(rel).replace("\\", "/")
        rels[depth] = rel
        names[depth] = name
        prev_depth = depth
        out.append((first, rel, line))
    return out


def locate(decls, chunks, root, text_cache):
    """fill file and line of every decl: the file from the marker chunk its first token is in, the line by searching the file
    forward from the chunk's resume line for the declaration of that name."""
    root = Path(root)
    firsts = [c[0] for c in chunks]
    import bisect
    cursor = {}
    for d in decls:
        k = bisect.bisect_right(firsts, d["lineindex"]) - 1
        if k < 0:
            d["file"], d["line"] = None, 0
            continue
        first, rel, resume = chunks[k]
        d["file"] = rel
        if rel is None:
            d["line"] = 0
            continue
        if rel not in text_cache:
            try:
                text_cache[rel] = (root / rel).read_bytes().decode("latin-1").replace("\r\n", "\n").split("\n")
            except OSError:
                text_cache[rel] = []
        lines = text_cache[rel]
        key = (rel, k)
        pos = cursor.get(key, max(0, resume - 2))
        pat = re.compile(r"(?<![\w.>])%s\s*\(" % re.escape(d["name"]))
        found = None
        for ln in range(pos, len(lines)):
            text = lines[ln]
            m = pat.search(text)
            if not m:
                continue
            before = text[:m.start()]
            if re.search(r"\b(return|if|while|for|switch|sizeof)\b|[=+\-/<>!|?(,]\s*$", before.rstrip()) and not re.match(r"^\s*(extern|static)", before):
                continue
            found = ln
            break
        if found is None:
            d["line"] = max(1, resume)
            d["approx"] = True
        else:
            d["line"] = found + 1
            cursor[key] = found + 1


# ----------------------------------------------------------------------------------------------------------- units


def preprocess(rel, cfg, link=False):
    import toolchain as TC

    path = REPO / rel
    binary, flags = TC.mwcc_invocation(path, cfg, unit=path, link=link)
    p = subprocess.run([binary, *flags, "-E", str(path)], cwd=str(REPO), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise RuntimeError(f"{rel}: mwcc -E failed: {p.stderr.decode('latin-1')[:300]}")
    return p.stdout.decode("latin-1").replace("\r\n", "\n")


def analyse_text(text, rel, root=REPO):
    """-> (decls, parse_errors) of one preprocessed unit; every decl has name, sig fields, file, line."""
    toks, chunks = tokenize(text)
    chunks = resolve_chunks(chunks, rel, root)
    parser = Parser(toks)
    decls = parser.parse()
    locate(decls, chunks, root, {})
    out = []
    for d in decls:
        if d["static"]:
            continue
        out.append(encode(d, rel))
    return out, parser.errors


def encode(d, unit):
    params = None if d["params"] is None else [fmt(p) for p in d["params"]]
    if d["kind"] == "def" and params is not None:
        pass
    return dict(name=d["name"], ret=fmt(d["ret"]), params=params, variadic=d["variadic"], kind=d["kind"],
                file=(d["file"] or "?"), line=d["line"], unit=unit, block=d["block"], knr=d["knr"],
                approx=bool(d.get("approx")))


PARSER_STAMP = hashlib.sha1(Path(__file__).read_bytes()).hexdigest()   # a parser change invalidates every cached unit


def analyse_unit(args):
    rel, link = args
    import verify

    cfg = verify.load_config()
    CACHE.mkdir(parents=True, exist_ok=True)
    text = preprocess(rel, cfg, link)
    key = hashlib.sha1((rel + str(link)).encode() + text.encode("latin-1") + PARSER_STAMP.encode()).hexdigest()
    cache = CACHE / (rel.replace("/", "_") + ".json")
    try:
        cached = json.loads(cache.read_text())
        if cached.get("key") == key and cached.get("src") == source_stamp(rel, text):
            return rel, cached["decls"], cached["errors"]
    except (OSError, ValueError):
        pass
    decls, errors = analyse_text(text, rel)
    cache.write_text(json.dumps(dict(key=key, src=source_stamp(rel, text), decls=decls, errors=errors)))
    return rel, decls, errors


def source_stamp(rel, text):
    """the files the preprocessed unit came from and their sizes/mtimes: line numbers are only valid for these exact files."""
    files = sorted(set(re.findall(r'^/\* #line \d+\t"([^"]*)"', text, re.M)))
    h = hashlib.sha1()
    # the unit itself by content: its #line markers carry only the basename, which the lookup below never finds, so a
    # comment-only edit (same preprocessed text, shifted lines) used to keep a stale cached line map
    try:
        h.update(rel.encode() + hashlib.sha1((REPO / rel).read_bytes()).digest())
    except OSError:
        pass
    for name in files:
        for base in ("src", "include", ""):
            cand = REPO / base / name
            if cand.is_file():
                st = cand.stat()
                h.update(f"{name}:{st.st_size}:{int(st.st_mtime)}".encode())
                break
    return h.hexdigest()


def units(vendor=False):
    import srcunits as SU
    import toolchain as TC

    out = []
    for p in SU.unit_sources():
        rel = SU.rel(p)
        if not vendor and (rel.startswith(VENDOR_PREFIXES) or rel in VENDOR_FILES):
            continue
        if TC.unit_compiler_id(p) not in ("mwcc-b210", "mwcc-b119"):
            continue
        out.append(rel)
    return sorted(out)


# ----------------------------------------------------------------------------------------------------------- merge


def signature(d):
    """comparable form: (return, params|None, variadic); a K&R definition already carries promoted parameter types."""
    return (d["ret"], None if d["params"] is None else tuple(d["params"]), bool(d["variadic"]))


def compatible(a, b):
    """True when two signatures can be one function: equal, or one is an unprototyped `f()` with the same return type."""
    if a == b:
        return True
    if a[0] != b[0]:
        return False
    return a[1] is None or b[1] is None


def kind_of(a, b):
    """what differs between the reference signature a and the site's b: a short label, the first difference that matters."""
    if a[0] != b[0]:
        return classify(a[0], b[0], "return")
    if a[1] is None or b[1] is None:
        return "unprototyped"
    if len(a[1]) != len(b[1]) or a[2] != b[2]:
        return "arity"
    for x, y in zip(a[1], b[1]):
        if x != y:
            if promoted_name(x) == promoted_name(y):
                return "param K&R promotion"
            return classify(x, y, "param")
    return "other"


PROMOTED = {"char": "int", "signed char": "int", "unsigned char": "int", "short": "int", "unsigned short": "int", "float": "double"}


def promoted_name(t):
    """a parameter type as a K&R definition passes it: char/short -> int, float -> double."""
    return PROMOTED.get(t, t)


def classify(x, y, where):
    def core(t):
        return re.sub(r"\b(const|volatile|restrict)\b\s*", "", t).replace("  ", " ").strip()

    if core(x) == core(y):
        return f"{where} qualifiers"
    px, py = core(x).endswith("*"), core(y).endswith("*")
    if px and py:
        return f"{where} pointee"
    if px != py:
        return f"{where} pointer/int"
    ints = ("char", "short", "int", "long", "long long", "__int128", "unsigned")
    isint = lambda t: any(t.replace("unsigned ", "").replace("signed ", "") == n for n in ints)
    if isint(core(x)) and isint(core(y)):
        sx, sy = core(x).replace("unsigned ", "").replace("signed ", ""), core(y).replace("unsigned ", "").replace("signed ", "")
        return f"{where} signedness" if sx == sy else f"{where} width"
    if core(x).startswith("enum") or core(y).startswith("enum"):
        return f"{where} enum"
    if core(x) in ("float", "double") or core(y) in ("float", "double"):
        return f"{where} float"
    return f"{where} other"


ADDRESS_NAME = re.compile(r"^(?:FUN|func)_([0-9a-fA-F]{8})$")
_REGISTRY = None


def registry_addresses():
    """{name: address} of the functions of config/symbol_addrs.txt and config/symbols_recovered.txt."""
    global _REGISTRY
    if _REGISTRY is None:
        import name_dupes as ND

        _REGISTRY = {}
        for f in ("config/symbol_addrs.txt", "config/symbols_recovered.txt"):
            path = REPO / f
            if path.is_file():
                for line in path.read_text(encoding="latin-1").splitlines():
                    e = ND.parse_entry(line)
                    if e and e[2] == "func":
                        _REGISTRY[e[0]] = e[1]
    return _REGISTRY


def function_key(name):
    """one key per retail function: its address when the name is address-spelled or registered (FUN_00169AE0, func_00169ae0 and
    a name registered for 0x00169ae0 are one function), else the name."""
    m = ADDRESS_NAME.match(name)
    if m:
        return int(m.group(1), 16)
    return registry_addresses().get(name, name)


def display_name(names):
    """the name a report uses for one function (the key of a conflict): a real name beats an address spelling; lowercase func_ beats FUN_.
    A label only: the spelling a source file must use is canonical_name()."""
    real = sorted(n for n in names if not ADDRESS_NAME.match(n))
    if real:
        return real[0]
    return "func_" + ADDRESS_NAME.match(sorted(names)[0]).group(1).lower()


def canonical_name(names, defnames=()):
    """the ONE spelling a source file uses for a function, the rule tools/name_dupes.py applies to the canonical spelling of an address:
    a real name, else the spelling a definition in src/ uses (`defnames`), else a registered spelling (func_ before FUN_), else the
    lowercase `func_` spelling. A retail view declares the function under this name."""
    real = sorted(n for n in names if not ADDRESS_NAME.match(n))
    if real:
        return real[0]
    defined = sorted(n for n in defnames if n in names)
    if defined:
        return defined[0]
    registry = registry_addresses()
    registered = sorted((n for n in names if n in registry), key=lambda n: (not n.startswith("func_"), n))
    if registered:
        return registered[0]
    return "func_" + ADDRESS_NAME.match(sorted(names)[0]).group(1).lower()


def canon(text):
    """a declaration as one comparable string: comments, `extern`, the semicolon and the blanks around punctuation dropped"""
    t = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    t = re.sub(r"//[^\n]*", " ", t)
    t = re.sub(r"\s+", " ", t).strip().rstrip(";").strip()
    t = re.sub(r"^extern\b\s*", "", t)
    return re.sub(r"\s*([(),*])\s*", r"\1", t)


_LINES: dict = {}


def source_lines(rel, root=None):
    key = (str(root or REPO), rel)
    if key not in _LINES:
        try:
            _LINES[key] = (Path(root or REPO) / rel).read_bytes().decode("latin-1").replace("\r\n", "\n").split("\n")
        except OSError:
            _LINES[key] = []
    return _LINES[key]


def declaration_text(rel, line, root=None):
    """the statement that starts at (or a line or two above) the parser's line of a declaration, up to its semicolon"""
    lines = source_lines(rel, root)
    i = max(line - 1, 0)

    def tail(s):                       # the line without its comments
        return re.sub(r"//.*$", "", re.sub(r"/\*.*?\*/", "", s)).rstrip()

    while i > 0 and line - 1 - i < 3 and tail(lines[i - 1]) and not tail(lines[i - 1]).endswith((";", "}", "{")) \
            and not lines[i - 1].lstrip().startswith("#"):
        i -= 1
    out = []
    for j in range(i, min(i + 8, len(lines))):
        out.append(lines[j])
        if ";" in lines[j] or "{" in lines[j]:
            break
    return " ".join(out)


def _reference(rows):
    """-> (ref, bad) of a function's rows (the definition's signature, else the owner header's, else the most common one)"""
    proto = [r for r in rows if r["sig"][1] is not None]
    defs = [r for r in rows if r["kind"] == "def"]
    if defs:
        ref = collections.Counter(r["sig"] for r in defs).most_common(1)[0][0]
        if ref[1] is None and proto:
            ref = collections.Counter(r["sig"] for r in proto).most_common(1)[0][0]
    else:
        pool = proto or rows
        headers = [r for r in pool if r["file"].startswith("include/") and not r["file"].startswith(VENDOR_HEADERS)]
        if headers:                    # the owner header's signature is the reference: the others are fixed to match it
            pool = headers
        count = collections.Counter(r["sig"] for r in pool)
        top = max(count.values())
        tied = sorted(s for s, n in count.items() if n == top)
        ref = tied[0]
    return ref, [r for r in rows if not compatible(ref, r["sig"])]


# ----------------------------------------------------------------------------------------------------------- retail views


def evidence_problem(evidence):
    """why an evidence field is not enough, or None: it must carry a `true:` part (the true type and what proves it) and a `retail:` part
    (the caller's instruction(s) that show the other view), each with words in it"""
    low = evidence.lower()
    marks = sorted((low.find(k), k) for k in ("true:", "retail:") if low.find(k) >= 0)
    if len(marks) < 2:
        return "the evidence needs both a `true:` part (the true type, proved by the callee's body) and a `retail:` part (the caller's instruction)"
    for i, (at, key) in enumerate(marks):
        end = marks[i + 1][0] if i + 1 < len(marks) else len(evidence)
        if len(evidence[at + len(key):end].strip(" ;.,")) < 8:
            return "the `%s` part of the evidence is empty" % key
    return None


def read_views(path=None):
    """-> [dict(function, file, view, evidence, line, error)] of config/retail_view_allowlist.txt (error: why a line is unusable)"""
    path = Path(path or VIEWS)
    if not path.is_file():
        return []
    return read_views_text(path.read_text(encoding="utf-8"))


def read_views_text(text):
    out = []
    for n, raw in enumerate(text.splitlines(), 1):
        if not raw.strip() or raw.lstrip().startswith("#"):
            continue
        parts = [p.strip() for p in raw.split(" | ", 3)]
        e = dict(function=parts[0], file="", view="", evidence="", line=n, error=None)
        if len(parts) != 4 or not all(parts):
            e["error"] = "a line is `function | caller file | view | evidence`, all four non-empty"
            out.append(e)
            continue
        e.update(file=parts[1], view=parts[2], evidence=parts[3])
        if not (e["file"].startswith("src/") and e["file"].endswith(".c")):
            e["error"] = "a view lives in a .c under src/ (never a header)"
        elif evidence_problem(e["evidence"]):
            e["error"] = evidence_problem(e["evidence"])
        elif not re.search(r"\b%s\s*\(" % re.escape(e["function"]), e["view"]):
            e["error"] = "the view does not declare %s" % e["function"]
        out.append(e)
    return out


def read_view_seed(path=None):
    """the frozen set of (function, file) the allowlist may contain; None while seeding is open"""
    path = Path(path or VIEW_SEED)
    if not path.is_file():
        return None
    keys = set()
    for raw in path.read_text(encoding="utf-8").splitlines():
        if raw.strip() and not raw.lstrip().startswith("#") and "|" in raw:
            f, _s, file = raw.partition("|")
            keys.add((f.strip(), file.strip()))
    return keys


def _view_rows(sites, names, views, root=None):
    """{function key: {(file, line, sig, kind) of the rows that ARE the listed views}}"""
    mine = {}
    for e in views:
        if e["error"]:
            continue
        fkey = function_key(e["function"])
        for key, r in sites.get(fkey, {}).items():
            if r["file"] == e["file"] and canon(declaration_text(r["file"], r["line"], root)) == canon(e["view"]):
                mine.setdefault(fkey, {})[key] = e
    return mine


def merge(per_unit, views=None, root=None):
    """-> {name: dict(ref=sig, sites=[...], disagreeing=[...])} for the functions with a disagreement. The declarations listed in
    config/retail_view_allowlist.txt (a caller's retail view of a callee) are rows marked `view` and never disagreeing sites."""
    sites, names = _collect(per_unit)
    views = read_views() if views is None else views
    marked = _view_rows(sites, names, views, root)
    conflicts = {}
    for fkey, found in sorted(sites.items(), key=lambda kv: str(kv[0])):
        name = display_name(names[fkey])
        vkeys = set(marked.get(fkey, {}))
        rows = [r for k, r in found.items() if k not in vkeys]
        view_rows = [dict(r, view=True) for k, r in found.items() if k in vkeys]
        sigs = {r["sig"] for r in rows}
        if len(sigs) < 2:
            continue
        ref, bad = _reference(rows)
        if not bad:
            continue
        for r in rows + view_rows:
            r["units"] = sorted(r["units"])
        conflicts[name] = dict(ref=ref, rows=sorted(rows + view_rows, key=lambda r: (r["file"], r["line"])),
                               bad=sorted(bad, key=lambda r: (r["file"], r["line"])),
                               has_def=any(r["kind"] == "def" for r in rows))
    return conflicts


class _Names(collections.defaultdict):
    """function key -> every spelling seen; `.defined` maps the key to the spellings a definition uses"""
    defined = None


def _collect(per_unit):
    sites = collections.defaultdict(dict)       # function key -> {(file, line, sig, kind): site}
    names = _Names(set)
    defnames = collections.defaultdict(set)
    for unit, decls in per_unit:
        for d in decls:
            sig = signature(d)
            fkey = function_key(d["name"])
            names[fkey].add(d["name"])
            if d["kind"] == "def":
                defnames[fkey].add(d["name"])
            key = (d["file"], d["line"], sig, d["kind"])
            sites[fkey].setdefault(key, dict(file=d["file"], line=d["line"], sig=sig, kind=d["kind"], block=d["block"],
                                             units={unit}, name=d["name"], knr=d["knr"], approx=d.get("approx", False)))
            sites[fkey][key]["units"].add(unit)
    names.defined = defnames                     # the spellings a definition uses, by function key
    return sites, names


def view_problems(per_unit, views=None, seed=None, root=None):
    """-> problem strings of config/retail_view_allowlist.txt: a malformed line, a missing or insufficient evidence, a header, a second
    spelling, a stale line (the declaration is gone, the caller now agrees with the true type, or nothing else carries the true
    type) and a line outside the frozen seed set"""
    views = read_views() if views is None else views
    seed = read_view_seed() if seed is None else seed
    sites, names = _collect(per_unit)
    marked = _view_rows(sites, names, views, root)
    problems = []
    seen = set()
    for e in views:
        where = "retail_view_allowlist.txt:%d %s | %s" % (e["line"], e["function"], e["file"])
        if e["error"]:
            problems.append("%s: %s" % (where, e["error"]))
            continue
        if (e["function"], e["file"]) in seen:
            problems.append("%s: listed twice" % where)
            continue
        seen.add((e["function"], e["file"]))
        if seed is not None and (e["function"], e["file"]) not in seed:
            problems.append("%s: added after the seeding closed (config/retail_view_seed.txt): the list may only shrink" % where)
        fkey = function_key(e["function"])
        found = [(k, r) for k, r in marked.get(fkey, {}).items() if marked[fkey][k] is e]
        if not found:
            problems.append("%s: stale, the declaration is gone from %s (or reads differently): delete the line" % (where, e["file"]))
            continue
        all_names = set(names[fkey])
        real = canonical_name(all_names, names.defined.get(fkey, ()))
        if e["function"] != real:
            problems.append("%s: the function's one real name is %s" % (where, real))
        for k, r in [(k, sites[fkey][k]) for k, _e in found]:
            if r["name"] != real:
                problems.append("%s: the view declares it as %s, the one real name is %s (no second spelling)" % (where, r["name"], real))
        core = [r for k, r in sites[fkey].items() if k not in marked.get(fkey, {})]
        if not core:
            problems.append("%s: stale, no other declaration carries the true type (declare it in the owner header)" % where)
            continue
        ref, _bad = _reference(core)
        for k, _e in found:
            if compatible(ref, sites[fkey][k]["sig"]):
                problems.append("%s: stale, the caller's declaration agrees with the true type now: delete the line" % where)
                break
    return problems


def counts(conflicts):
    return {name: len(c["bad"]) for name, c in conflicts.items()}


# ----------------------------------------------------------------------------------------------------------- baseline


def read_baseline(path=None):
    path = path or BASELINE
    out = {}
    if Path(path).is_file():
        for raw in Path(path).read_text(encoding="utf-8").splitlines():
            line = raw.split("#", 1)[0].strip() if raw.lstrip().startswith("#") else raw.strip()
            if not line or "|" not in line:
                continue
            name, _sep, n = line.partition("|")
            out[name.strip()] = int(n.strip())
    return out


def write_baseline(current, path=None):
    path = path or BASELINE
    head = ("# Functions whose declarations disagree across translation units (tools/proto_conflicts.py): function | disagreeing sites.\n"
            "# The list may only shrink: `python tools/proto_conflicts.py --update` ratchets it after a fix, and the gate fails on a\n"
            "# function that is not listed, a count above its line, and a stale line (the function agrees now, or fewer sites remain).\n")
    body = "".join(f"{name} | {n}\n" for name, n in sorted(current.items()))
    Path(path).write_text(head + body, encoding="utf-8", newline="\n")


def rel_to_repo(path):
    try:
        return Path(path).relative_to(REPO).as_posix()
    except ValueError:
        return str(path)


def gate(current, baseline):
    """-> list of problem strings."""
    problems = []
    for name, n in sorted(current.items()):
        allowed = baseline.get(name)
        if allowed is None:
            problems.append(f"{name}: {n} disagreeing site(s), not in the baseline")
        elif n > allowed:
            problems.append(f"{name}: {n} disagreeing site(s), the baseline allows {allowed}")
        elif n < allowed:
            problems.append(f"{name}: stale baseline line ({allowed}), {n} site(s) left: run --update")
    for name in sorted(set(baseline) - set(current)):
        problems.append(f"{name}: stale baseline line, the declarations agree now: run --update")
    return problems


# ----------------------------------------------------------------------------------------------------------- report


def bucket(path):
    """the directory a site is fixed in: src/Main/Battle for src/Main/Battle/Cmd/bp_rush.c, include/Battle for headers."""
    parts = path.split("/")
    if parts[0] == "src" and len(parts) > 2:
        deep = 3 if parts[1] == "Main" and len(parts) > 3 else 2
        return "/".join(parts[:deep])
    if parts[0] == "include" and len(parts) > 2:
        deep = 3 if parts[1] == "Main" and len(parts) > 3 else 2
        return "/".join(parts[:deep])
    return "/".join(parts[:2]) if len(parts) > 1 else path


def summary(conflicts, errors, nunits, out=None):
    out = out or sys.stdout
    n_sites = sum(len(c["bad"]) for c in conflicts.values())
    out.write(f"proto conflicts: {len(conflicts)} function(s) with disagreeing declarations, {n_sites} disagreeing site(s), "
              f"{nunits} unit(s), {errors} parse error(s)\n")
    by_dir = collections.Counter()
    fn_dir = collections.defaultdict(set)
    kinds = collections.Counter()
    for name, c in conflicts.items():
        for r in c["bad"]:
            b = bucket(r["file"])
            by_dir[b] += 1
            fn_dir[b].add(name)
            kinds[kind_of(c["ref"], r["sig"])] += 1
    out.write("by directory of the disagreeing site (sites / functions):\n")
    for b, n in sorted(by_dir.items(), key=lambda kv: -kv[1]):
        out.write(f"  {b:<32} {n:>5} {len(fn_dir[b]):>5}\n")
    out.write("by kind of difference from the reference (definition, else the most common declaration):\n")
    for k, n in sorted(kinds.items(), key=lambda kv: -kv[1]):
        out.write(f"  {k:<24} {n:>5}\n")
    approx = sum(1 for c in conflicts.values() for r in c["bad"] if r.get("approx"))
    if approx:
        out.write(f"{approx} disagreeing site(s) have an approximate line (a macro-generated declaration)" + chr(10))
    nodef = sum(1 for c in conflicts.values() if not c["has_def"])
    out.write(f"{nodef} of the functions have no definition in the scanned units (the reference is the most common declaration)\n")


def split(conflicts, parts):
    """-> [[(directory, sites)]]: the directories of the disagreeing sites dealt out to `parts` workers, biggest first, each to the
    lightest worker (a directory is never cut: its sites are fixed together)."""
    by_dir = collections.Counter()
    for c in conflicts.values():
        for r in c["bad"]:
            by_dir[bucket(r["file"])] += 1
    groups = [[0, []] for _ in range(parts)]
    for b, n in sorted(by_dir.items(), key=lambda kv: (-kv[1], kv[0])):
        g = min(groups, key=lambda g: g[0])
        g[0] += n
        g[1].append((b, n))
    return [g[1] for g in groups]


def print_conflict(name, c, out=None):
    out = out or sys.stdout
    out.write(f"{name}: reference {sig_text(c['ref'])}{'' if c['has_def'] else '  (no definition scanned)'}\n")
    for r in c["rows"]:
        mark = "def" if r["kind"] == "def" else "   "
        flag = " " if compatible(c["ref"], r["sig"]) else "!"
        out.write(f"  {flag} {mark} {r['file']}:{r['line']}  {sig_text(r['sig'])}{'  [block scope]' if r['block'] else ''}\n")


def sig_text(sig):
    ret, params, variadic = sig
    if params is None:
        return f"{ret} (?)"
    ps = list(params) + (["..."] if variadic else [])
    return f"{ret} ({', '.join(ps) if ps else 'void'})"


def collect(vendor=False, link=False, jobs=6, only=None):
    """-> ([(unit, decls)], parse errors, unit count): the declarations of every unit, merged by nobody yet."""
    names = only or units(vendor)
    work = [(u, link) for u in names]
    results, errors = [], 0
    if jobs > 1:
        with ProcessPoolExecutor(max_workers=jobs) as ex:
            for rel, decls, err in ex.map(analyse_unit, work, chunksize=2):
                results.append((rel, decls))
                errors += err
    else:
        for w in work:
            rel, decls, err = analyse_unit(w)
            results.append((rel, decls))
            errors += err
    return results, errors, len(names)


def run(vendor=False, link=False, jobs=6, only=None):
    results, errors, n = collect(vendor, link, jobs, only)
    return merge(results), errors, n


# ----------------------------------------------------------------------------------------------------------- dead prototypes

def dead_prototypes(results, root=REPO):
    """-> [(file, line, name)]: function declarations of .c files (block scope excluded) that nothing in their unit mentions again.
    `results` is [(unit, decls)] as collect() returns it; a unit's mentions are counted in the text of the unit and its parts
    (comments blanked) against the declaration sites the parser recorded there, and a name a header of the unit mentions is kept."""
    import name_dupes as D

    root = Path(root)
    texts, units = D.translation_units(root)
    unit_of = {f: u for u, fs in units.items() for f in fs}
    sites = collections.defaultdict(set)
    for _unit, decls in results:
        for d in decls:
            if d["file"] in unit_of:
                sites[(unit_of[d["file"]], d["name"])].add((d["file"], d["line"]))
    cache = {}
    found = []
    seen = set()
    for _unit, decls in results:
        for d in decls:
            f = d["file"]
            if d["kind"] != "decl" or d["block"] or f not in unit_of or not f.startswith("src/") or (f, d["line"], d["name"]) in seen:
                continue
            seen.add((f, d["line"], d["name"]))
            u = unit_of[f]
            if u not in cache:
                cache[u] = ("\n".join(D._blank_comments(texts[x]) for x in units[u]),
                            "\n".join(D._blank_comments(t) for t in D._header_closure(root, texts, units[u]).values()))
            code, hdr = cache[u]
            pat = re.compile(r"\b%s\b" % re.escape(d["name"]))
            if len(pat.findall(code)) <= len(sites[(u, d["name"])]) and not pat.search(hdr):
                found.append((f, d["line"], d["name"]))
    return sorted(found)


def print_dead_prototypes(found, out=None):
    out = out or sys.stdout
    for f, line, name in found:
        out.write(f"{f}:{line}: prototype of `{name}` is mentioned by nothing else in its unit\n")
    out.write(f"dead-prototype gate: {len(found)} function prototype(s) nothing in their unit mentions again\n")


def seed_views(results, names, in_file, evidence):
    """the initial conversion: list the declarations of NAME... in IN_FILE as retail views (refused once the seed set is frozen)"""
    if read_view_seed() is not None:
        print("refusing: the retail-view seeding is closed (config/retail_view_seed.txt); the list may only shrink")
        return 2
    if not names or not in_file or not evidence:
        print("--seed-views needs NAME..., --in FILE and --evidence 'true: ...; retail: ...'")
        return 2
    if not (in_file.startswith("src/") and in_file.endswith(".c")):
        print("a view lives in a .c under src/ (never a header): %s" % in_file)
        return 2
    why = evidence_problem(evidence)
    if why:
        print(why)
        return 2
    sites, nm = _collect(results)
    have = read_views()
    keys = {(e["function"], e["file"]) for e in have}
    add = []
    for name in names:
        fkey = function_key(name)
        real = canonical_name(nm[fkey], nm.defined.get(fkey, ())) if fkey in nm else name
        rows = [r for r in sites.get(fkey, {}).values() if r["file"] == in_file and r["kind"] != "def"]
        if not rows:
            print("%s: no declaration in %s" % (name, in_file))
            return 2
        if (real, in_file) in keys:
            print("%s | %s: already listed" % (real, in_file))
            continue
        raw = declaration_text(in_file, rows[0]["line"])
        raw = re.sub(r"/\*.*?\*/", " ", raw, flags=re.S)
        raw = re.sub(r"//[^\n]*", " ", raw)
        parts = [p for p in re.split(r"[;{}]", raw) if re.search(r"\b%s\s*\(" % re.escape(rows[0]["name"]), p)]
        text = " ".join((parts[-1] if parts else raw).split()).strip()
        if not text.endswith(";"):
            text += ";"
        if rows[0]["name"] != real:
            print("%s: the declaration spells it %s, the one real name is %s: rename it first (no second spelling)" % (name, rows[0]["name"], real))
            return 2
        add.append((real, in_file, re.sub(r"^extern\s+", "", text), evidence))
    path = VIEWS
    head = ("# Retail views: a MATCH caller whose retail translation unit visibly saw another declaration of a callee keeps that declaration\n"
            "# as a per-file prototype in its own .c. function | caller file | the view (as declared there) | evidence.\n"
            "# The evidence names BOTH `true:` (the true type and what proves it: the callee's own body) and `retail:` (the instruction(s) of\n"
            "# that caller showing the other view). The owner header carries the true type; the view uses the one real name. The list may only\n"
            "# shrink: a stale line (declaration gone, caller agrees now) fails the gate, `--close-views` freezes the seeded set.\n")
    lines = [raw for raw in (path.read_text(encoding="utf-8").splitlines() if path.is_file() else []) if raw.strip() and not raw.lstrip().startswith("#")]
    lines += ["%s | %s | %s | %s" % x for x in add]
    path.write_text(head + "".join(l + "\n" for l in sorted(lines)), encoding="utf-8", newline="\n")
    print("wrote %s: %d view(s) (+%d)" % (rel_to_repo(path), len(lines), len(add)))
    return 0


def close_views():
    """freeze the seeded set: only these (function, file) pairs may stay in the allowlist, which can then only shrink"""
    if read_view_seed() is not None:
        print("already closed")
        return 2
    bad = [e for e in read_views() if e["error"]]
    if bad:
        print("refusing to close: %d malformed line(s), e.g. line %d: %s" % (len(bad), bad[0]["line"], bad[0]["error"]))
        return 2
    keys = sorted({(e["function"], e["file"]) for e in read_views()})
    VIEW_SEED.write_text("# The retail views allowed in config/retail_view_allowlist.txt (function | file), frozen by --close-views.\n"
                         "# A line of the allowlist that is not here fails the gate: the list may only shrink.\n"
                         + "".join("%s | %s\n" % k for k in keys), encoding="utf-8", newline="\n")
    print("wrote %s: %d key(s)" % (rel_to_repo(VIEW_SEED), len(keys)))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("names", nargs="*", help="with --list: these functions only")
    ap.add_argument("--gate", action="store_true", help="exit 1 above config/proto_conflicts_baseline.txt")
    ap.add_argument("--update", action="store_true", help="ratchet the baseline down; refuses to add a line or raise a count")
    ap.add_argument("--init", action="store_true", help="with --update: write the baseline from scratch (first creation only)")
    ap.add_argument("--list", action="store_true", help="print every conflict with the file:line of each site")
    ap.add_argument("--json", type=Path, help="write the conflicts as JSON")
    ap.add_argument("--dead", action="store_true", help="also list the function prototypes nothing in their unit mentions again (--gate fails on them)")
    ap.add_argument("--split", type=int, metavar="N", help="deal the directories out to N workers by disagreeing sites")
    ap.add_argument("--lint", action="store_true", help="with --gate: also run tools/protos_lint.py --gate (calls with no prototype), as `ninja protos` does")
    ap.add_argument("--vendor", action="store_true", help="also preprocess the vendor trees (src/rw, src/sce, ...)")
    ap.add_argument("--link", action="store_true", help="preprocess as the linked object is compiled (without -DNON_MATCHING)")
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--unit", action="append", default=[], help="restrict to these units (repeatable); the report is then partial")
    ap.add_argument("--seed-views", action="store_true", help="initial conversion only: list NAME... (with --in FILE and --evidence TEXT) as retail views")
    ap.add_argument("--close-views", action="store_true", help="freeze the seeded retail views (config/retail_view_seed.txt); no entry can be added afterwards")
    ap.add_argument("--in", dest="in_file", help="with --seed-views: the caller .c whose declaration of NAME is the view")
    ap.add_argument("--evidence", help="with --seed-views: `true: ...; retail: ...`")
    args = ap.parse_args(argv)
    if args.close_views:
        return close_views()

    results, errors, nunits = collect(args.vendor, args.link, args.jobs, [u.replace("\\", "/") for u in args.unit] or None)
    if args.seed_views:
        return seed_views(results, args.names, args.in_file, args.evidence)
    conflicts = merge(results)
    current = counts(conflicts)
    dead = dead_prototypes(results) if (args.gate or args.dead) else []
    if args.list:
        for name, c in conflicts.items():
            if not args.names or name in args.names:
                print_conflict(name, c)
    summary(conflicts, errors, nunits)
    if args.dead or (args.gate and dead):
        print_dead_prototypes(dead)
    if args.split:
        for i, g in enumerate(split(conflicts, args.split), 1):
            print(f"worker {i}: {sum(n for _b, n in g)} site(s): " + ", ".join(f"{b} ({n})" for b, n in g))
    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(json.dumps({n: dict(ref=sig_text(c["ref"]), rows=c["rows"], bad=len(c["bad"])) for n, c in conflicts.items()},
                                        indent=1, default=list))
    if args.update:
        base = read_baseline()
        if not args.init:
            grown = [n for n, k in current.items() if k > base.get(n, 0)]
            if grown:
                print("refusing to raise or add a baseline line (the list may only shrink): " + ", ".join(grown[:10]))
                return 2
        write_baseline(current)
        print(f"wrote {rel_to_repo(BASELINE)}: {len(current)} function(s), {sum(current.values())} site(s)")
        return 0
    if args.gate:
        lint_status = 0
        if args.lint:
            import protos_lint

            lint_status = protos_lint.main(["--gate"])
        problems = gate(current, read_baseline())
        if not args.unit:
            problems += ["VIEW " + x for x in view_problems(results)]
        for p in problems[:40]:
            print("GATE: " + p)
        if len(problems) > 40:
            print(f"GATE: ... {len(problems) - 40} more")
        return 1 if problems or errors or lint_status or dead else 0
    return 0


if __name__ == "__main__":
    sys.exit(main())
