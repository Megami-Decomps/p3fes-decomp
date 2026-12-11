#!/usr/bin/env python3
"""Struct bodies of C source text, read without a compiler: who owns which member, on which line, with which trailing tag.

The gate of provisional struct fields (docs/naming.md, "Provisional names": `tools/provisional.py`) has to find, for a registry line
`Struct 0xOFF name provisional ...`, the declaration of `name` inside every definition of `Struct` and read the trailing
`// Provisional name: <what is unsure>` comment on it. `name_audit.py --gate` runs where libclang is not installed, so this is a text scan:
comments, strings and character constants are blanked, preprocessor lines are set aside, and braces / semicolons / parentheses give the
structure. What it understands is what the headers of this tree use:

* `struct` / `union` definitions, tagged or anonymous, `typedef`ed or not, nested to any depth (a member of an anonymous nested record
  belongs to the nearest enclosing record that has a name: tag first, else the first typedef name; the same owner rule as
  `tools/readability.py`, which takes it from libclang);
* members: `T a;`, `T a, *b;`, `T a[4][N];`, `T a : 3;`, `void (*cb)(int);`, `struct S s;`, a nested record's declarator (`} inner;`);
* a field list in a `#define` (the `Y_UNIT_WORK_FIELDS` pattern): its body is scanned as a record named after the macro (kind `macro`), and
  every record whose statements name the macro includes those members (`members_with_macros`).

What it does not read: members written inside a macro invocation's arguments (`M(u8 a; u8 b;)`), `enum` bodies, and conditional
compilation (both arms of an `#if` are scanned: a struct defined twice is two bodies, which are the copies a tag has to go on).

    python tools/field_scan.py FILE.h [Owner]        # list the bodies (and their members, with any tag) of a file
"""
from __future__ import annotations

import bisect
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

#: a trailing field tag: the LAST comment of the member's line. `//` runs to the end of the line; `/* .. */` may be followed by the `\`
#: of a macro body line. The text is what the tag says is unsure.
LINE_TAG = re.compile(r"//[ \t]*Provisional name:[ \t]*(?P<text>\S.*?)[ \t]*$")
BLOCK_TAG = re.compile(r"/\*[ \t]*Provisional name:[ \t]*(?P<text>\S.*?)[ \t]*\*/[ \t]*(?:\\[ \t]*)?$")
#: anything that looks like an attempt at a tag (a wrong case, no colon): reported instead of ignored
LOOSE_TAG = re.compile(r"(?://+|/\*+)[ \t]*provisional[ \t]+name\b", re.I)
NOISE = re.compile(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", re.S)
STRUCTURE = re.compile(r"[{}();]")
HEADER_RECORD = re.compile(r"\b(struct|union|enum)\b[ \t\r\n]*(\w+)?[ \t\r\n]*$")
FN_POINTER = re.compile(r"\(\s*\*+\s*(?:(?:const|volatile)\s+)*([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*\)\s*[\(\[]")     # `void (*cb)(int)`, `char (*rows)[0x20]`
ATTRIBUTE = re.compile(r"__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)")
IDENT = re.compile(r"[A-Za-z_]\w*")
NOT_A_NAME = {"struct", "union", "enum", "unsigned", "signed", "int", "char", "short", "long", "float", "double", "void", "const",
              "volatile", "static", "extern", "register", "typedef", "inline"}
MACRO_PREFIX = "__macro_"


@dataclass
class Member:
    name: str
    line: int                       # 1-based line of the name token
    macro: str | None = None        # the #define this member is written in (None: in the record's own text)


@dataclass
class Body:
    """One definition of a record (or one `#define` field list)."""
    file: str
    line: int                       # the line of the `{`
    end: int                        # the line of the `}`
    kind: str                       # struct / union / macro
    tag: str | None
    typedefs: list = field(default_factory=list)
    members: list = field(default_factory=list)         # [Member]: the members of nested anonymous records included
    idents: set = field(default_factory=set)            # every identifier of the record's statements (a macro invocation is one of them)

    @property
    def owner(self):
        """The name a registry line uses: the tag, else the first typedef name (what libclang calls the record)."""
        return self.tag or (self.typedefs[0] if self.typedefs else None)


@dataclass
class _Frame:
    kind: str                       # file / struct / union / enum / other
    tag: str | None = None
    typedef: bool = False
    last: int = 0                   # index after the last boundary at this level
    paren: int = 0
    members: list = field(default_factory=list)
    idents: set = field(default_factory=set)
    pending: "_Frame | None" = None  # a record that just closed here: the text up to the next `;` declares its typedef names / members
    line: int = 0
    end: int = 0


def split_keepends(text: str) -> list:
    """The lines of a TEXT the way every line number of this module counts them: split at `\\n` only (`str.splitlines` also splits at
    form feeds and at 0x85 / 0x1c-0x1e, bytes that occur in the Shift-JIS strings of latin-1-decoded sources), endings kept."""
    return re.findall(r"[^\n]*\n|[^\n]+$", text)


def split_plain(text: str) -> list:
    """The same lines without their ending (`\\r\\n` or `\\n`)."""
    return [ln[:-1].rstrip("\r") if ln.endswith("\n") else ln for ln in split_keepends(text)]


def blank_noise(text: str) -> str:
    """The text with comments, strings and character constants replaced by spaces (newlines kept): offsets and lines stay valid."""
    return NOISE.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), text)


def split_directives(code: str):
    """-> (the code with every preprocessor line blanked, [(first line, directive text with its newlines, `\\` continuations as spaces)])."""
    lines = code.split("\n")
    out, dirs, i = [], [], 0
    while i < len(lines):
        ln = lines[i]
        if re.match(r"[ \t]*#", ln):
            j, parts = i, [ln]
            while parts[-1].rstrip().endswith("\\") and j + 1 < len(lines):
                j += 1
                parts.append(lines[j])
            dirs.append((i + 1, "\n".join(re.sub(r"\\[ \t\r]*$", " ", p) for p in parts)))
            out.extend([""] * len(parts))
            i = j + 1
            continue
        out.append(ln)
        i += 1
    return "\n".join(out), dirs


def declarator_names(stmt: str, member: bool = True):
    """The names one declaration statement (no trailing `;`) declares: [(name, offset of the name in stmt)]. `member`: the statement is a
    record member (a lone word is a macro invocation without parentheses, a call with parentheses is no declaration); False: the
    declarators after a record's `}` (`Name, *PName`)."""
    stmt = ATTRIBUTE.sub(lambda m: " " * len(m.group(0)), stmt)       # `T x __attribute__((aligned(16)))`: the offsets stay
    for fp in FN_POINTER.finditer(stmt):
        if stmt[:fp.start()].count("(") == stmt[:fp.start()].count(")"):      # not a parameter of a prototype: `void f(void (*cb)(int))`
            return [(fp.group(1), fp.start(1))]
    text = stmt
    for _ in range(4):               # bracket groups hide array bounds (and macro-spelled ones); blank them, the offsets stay
        new = re.sub(r"\[[^\[\]]*\]", lambda m: " " * len(m.group(0)), text)
        if new == text:
            break
        text = new
    if "(" in text or ")" in text:
        return []
    out, pos = [], 0
    for n, piece in enumerate(text.split(",")):
        decl = piece.split(":", 1)[0].split("=", 1)[0]
        idents = list(IDENT.finditer(decl))
        found = [m for m in idents if m.group(0) not in NOT_A_NAME]
        if found and not (member and n == 0 and len(idents) < 2):
            out.append((found[-1].group(0), pos + found[-1].start()))
        pos += len(piece) + 1
    return out


def scan_text(text: str, file: str = "") -> list:
    """The record bodies (and `#define` field lists) of one file's TEXT, in source order of their closing brace."""
    code, dirs = split_directives(blank_noise(text))
    newline = [i for i, ch in enumerate(code) if ch == "\n"]
    bodies = []
    _scan_code(code, lambda idx: bisect.bisect_left(newline, idx) + 1, file, bodies)
    for first, body in dirs:
        m = re.match(r"[ \t]*#[ \t]*define[ \t]+(\w+)(\([^)]*\))?(.*)$", body, re.S)
        if not m or ";" not in m.group(3):
            continue
        wrapped = "\n" * (first - 1) + "struct %s%s {" % (MACRO_PREFIX, m.group(1)) + m.group(3) + "\n};"
        sub = []
        wnl = [i for i, ch in enumerate(wrapped) if ch == "\n"]
        _scan_code(wrapped, lambda idx, nl=wnl: bisect.bisect_left(nl, idx) + 1, file, sub)
        for b in sub:
            if b.tag == MACRO_PREFIX + m.group(1):
                b.kind, b.tag = "macro", m.group(1)
                for mem in b.members:
                    mem.macro = m.group(1)
                bodies.append(b)
    return bodies


def _scan_code(code, line_of, file, bodies):
    stack = [_Frame("file")]
    for tok in STRUCTURE.finditer(code):
        ch, pos = tok.group(0), tok.start()
        top = stack[-1]
        if ch == "(":
            top.paren += 1
        elif ch == ")":
            top.paren = max(0, top.paren - 1)
        elif ch == ";":
            if top.paren:
                continue
            stmt = code[top.last:pos]
            if top.pending is not None:
                _close_record(top, top.pending, stmt, top.last, line_of, file, bodies)
                top.pending = None
            elif top.kind in ("struct", "union"):
                _members(top, stmt, top.last, line_of)
            top.last = pos + 1
        elif ch == "{":
            if top.paren:
                stack.append(_Frame("other", last=pos + 1))
                continue
            top.pending = None
            header = code[top.last:pos]
            m = HEADER_RECORD.search(header)
            if m:
                if m.group(1) != "enum" and top.kind in ("struct", "union"):
                    top.idents.update(IDENT.findall(header))
                stack.append(_Frame(m.group(1), tag=m.group(2), typedef=bool(re.search(r"\btypedef\b", header)), last=pos + 1,
                                    line=line_of(pos)))
            else:
                stack.append(_Frame("other", last=pos + 1))
        elif ch == "}":
            if len(stack) == 1:
                continue
            frame = stack.pop()
            top = stack[-1]
            frame.end = line_of(pos)
            if frame.kind in ("struct", "union") and code[frame.last:pos].strip():
                _members(frame, code[frame.last:pos], frame.last, line_of)      # a last member without its `;` (a macro field list)
            top.pending = frame if frame.kind in ("struct", "union", "enum") else None
            top.last = pos + 1


MACRO_CALL = re.compile(r"[ \t\r\n]*[A-Z_][A-Z0-9_]*[ \t]*\(")


def blank_leading_macro_calls(stmt: str) -> str:
    """The statement with every macro invocation at its start (`FIELDS(u8 a;)`, upper-case name and balanced parentheses) replaced by
    spaces: a record may list `M(..)` and go on with members, no `;` in between. Offsets are kept."""
    while True:
        m = MACRO_CALL.match(stmt)
        if not m:
            return stmt
        depth, i = 1, m.end()
        while i < len(stmt) and depth:
            depth += {"(": 1, ")": -1}.get(stmt[i], 0)
            i += 1
        if depth:
            return stmt
        stmt = " " * i + stmt[i:]


def _members(frame, stmt, start, line_of):
    frame.idents.update(IDENT.findall(stmt))
    for name, off in declarator_names(blank_leading_macro_calls(stmt)):
        frame.members.append(Member(name, line_of(start + off)))


def _close_record(parent, frame, stmt, start, line_of, file, bodies):
    """`frame` closed in `parent` and `stmt` (up to the next `;`) follows its `}`: typedef names, or declarators that are members of the parent."""
    if frame.kind == "enum":
        return
    names = declarator_names(stmt, member=False) if stmt.strip() else []
    nested = parent.kind in ("struct", "union")
    typedefs = [n for n, _o in names] if frame.typedef else []
    if nested and not frame.typedef:
        parent.members.extend(Member(n, line_of(start + off)) for n, off in names)
    if frame.tag is None and not typedefs:
        if nested:                   # an anonymous nested record: its members are the nearest named record's
            parent.members.extend(frame.members)
            parent.idents.update(frame.idents)
        return
    bodies.append(Body(file=file, line=frame.line, end=frame.end, kind=frame.kind, tag=frame.tag, typedefs=typedefs,
                       members=list(frame.members), idents=set(frame.idents)))


@dataclass
class Decl:
    """A file-scope declaration of one data object."""
    name: str
    line: int                       # the line of the name token (a provisional tag goes on the line directly above)
    extern: bool
    static: bool
    initialised: bool
    file: str = ""


def file_scope_declarations(text: str, file: str = "") -> list:
    """Every data object a file's TEXT declares at file scope: `extern T x;`, `T x;`, `static T x[] = {..};`, `T a, b;`. Function
    prototypes and definitions, typedefs and record definitions declare no object (a record definition with declarators, `struct A {..} x;`,
    is not read)."""
    code, _dirs = split_directives(blank_noise(text))
    newline = [i for i, ch in enumerate(code) if ch == "\n"]
    out = []

    kr = []                          # [index into out where the parameter declarations of a K&R definition start]

    def analyze(stmt, base):
        head = stmt.split("{", 1)[0]
        head = re.split(r"(?<![=!<>])=(?!=)", head, maxsplit=1)[0]
        if not head.strip() or re.search(r"\btypedef\b", head):
            return
        if HEADER_RECORD.search(head):
            # `struct A { .. } x, *p;`: the declarators after the closing brace are objects
            if "}" in stmt:
                cut = stmt.rindex("}") + 1
                for name, off in declarator_names(stmt[cut:], member=False):
                    out.append(Decl(name, bisect.bisect_left(newline, base + cut + off) + 1, False, bool(re.search(r"\bstatic\b", head)), False, file))
            return
        if not kr and re.search(r"\)\s*[A-Za-z_]", ATTRIBUTE.sub("", head)) and "=" not in head:
            kr.append(len(out))      # `void f(a, b) T a;`: this and the next statements up to the `{` declare parameters, not objects
        for name, off in declarator_names(head):
            out.append(Decl(name, bisect.bisect_left(newline, base + off) + 1, bool(re.search(r"\bextern\b", head)),
                            bool(re.search(r"\bstatic\b", head)), "=" in stmt.split("{", 1)[0] or "{" in stmt, file))

    depth, paren, start, keep = 0, 0, 0, False
    for tok in STRUCTURE.finditer(code):
        ch, pos = tok.group(0), tok.start()
        if depth:
            if ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0 and not keep:
                    start = pos + 1
                    kr.clear()
            continue
        if ch == "(":
            paren += 1
        elif ch == ")":
            paren = max(0, paren - 1)
        elif ch == ";" and not paren:
            analyze(code[start:pos], start)
            start = pos + 1
        elif ch == "{" and not paren:
            if kr:
                del out[kr[0]:]
                kr.clear()
            header = code[start:pos]
            keep = bool(re.search(r"(?<![=!<>])=(?!=)", header)) or bool(HEADER_RECORD.search(header))
            depth = 1
        elif ch == "{":
            depth = 1
            keep = True
    return out


def members_with_macros(body: Body, macros: dict) -> list:
    """The members of a record: its own, and those of every `#define` field list its statements name (`macros`: {name: Body of kind macro})."""
    out = list(body.members)
    for name in sorted(body.idents & set(macros)):
        out.extend(macros[name].members)
    return out


def tag_of_line(raw_line: str):
    """-> (text, None) for a well-formed trailing tag, (None, message) for a tag-like comment that is not, (None, None) for no tag."""
    line = raw_line.rstrip("\r\n")
    m = LINE_TAG.search(line) or BLOCK_TAG.search(line)
    if m:
        return m.group("text"), None
    if LOOSE_TAG.search(line):
        return None, "malformed tag, write exactly `// Provisional name: <what is unsure>`"
    return None, None


def read_bodies(path, root=None):
    path = Path(path)
    raw = path.read_bytes().decode("latin-1")
    rel = path.relative_to(root).as_posix() if root else str(path)
    return scan_text(raw, rel), split_plain(raw)


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv:
        print(__doc__)
        return 2
    want = argv[1] if len(argv) > 1 else None
    bodies, lines = read_bodies(argv[0])
    for b in bodies:
        if want and want not in ([b.tag] + b.typedefs):
            continue
        print("%s:%d-%d %s %s%s" % (b.file, b.line, b.end, b.kind, b.owner, (" (typedef %s)" % ", ".join(b.typedefs)) if b.typedefs else ""))
        for m in b.members:
            text, bad = tag_of_line(lines[m.line - 1]) if 0 < m.line <= len(lines) else (None, None)
            print("    %5d %s%s%s" % (m.line, m.name, (" [macro %s]" % m.macro) if m.macro else "", ("  TAG: " + text) if text else (("  " + bad) if bad else "")))
    return 0


if __name__ == "__main__":
    sys.exit(main())
