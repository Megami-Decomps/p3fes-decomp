"""Provisional integer constants: one declaration, its evidence and all written uses.

This is a source index, not the thresholded magic-number census. Include both
preprocessing arms, macro bodies, table initializers and composite expressions.
The provisional spelling must be unique in the tree. Files are read through
transaction overlays so a render or promotion can be checked before writing.
"""
from __future__ import annotations

import bisect
import collections
import re
import subprocess
from dataclasses import dataclass, field

import field_scan as FS
import manifest as MF
import manifest_sites as MS
import provisional as P
import txn

REGISTRY = "config/enum_sources.txt"
INDEX = "docs/provisional-enums.md"
HEADER = ("# NAME value family provisional provisional: <why>; unsure: <tag text>; missing: <what would settle it>\n"
          "# Reviewed promotions retain the same first three fields, followed by inferred inferred: <evidence>.\n")
ID = re.compile(r"\b[A-Za-z_]\w*", re.ASCII)
FAMILY = re.compile(r"[A-Za-z_][\w.-]*")
TAG = re.compile(r"(?:// Provisional name: (?P<line>\S.*)|/\* Provisional name: (?P<block>\S.*?) \*/)[ \t]*$")


@dataclass
class Constant:
    name: str
    value: int
    family: str
    cls: str
    evidence: str
    lineno: int
    declaration: tuple | None = None  # path, line, byte column
    uses: list = field(default_factory=list)

    @property
    def parts(self):
        return P.parse_evidence(self.evidence)

    @property
    def identity(self):
        return f"enum:{self.family}#{self.name}#{self.value:#x}"


def registry_line(name, value, family, why, unsure, missing):
    if not ID.fullmatch(name) or not FAMILY.fullmatch(family):
        raise ValueError(f"invalid constant or family: {name} {family}")
    evidence = P.format_evidence(why, unsure, missing)
    problems = P.part_problems(P.parse_evidence(evidence))
    if problems or P.norm(unsure).endswith("\\"):
        raise ValueError("; ".join(problems) or "a tag cannot end in a line continuation")
    return f"{name} {value:#x} {family} provisional {evidence}"


def registry(tree):
    entries, problems = {}, []
    for n, line in enumerate(tree.text_or(REGISTRY, "").splitlines(), 1):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        try:
            name, value, family, cls, evidence = line.split(None, 4)
            entry = Constant(name, int(value, 0), family, cls, evidence, n)
            if not ID.fullmatch(name) or not FAMILY.fullmatch(family):
                raise ValueError
        except ValueError:
            problems.append((f"{REGISTRY}:{n}", "expected NAME integer family class evidence"))
            continue
        if name in entries:
            problems.append((name, f"{REGISTRY}:{n}: duplicate of line {entries[name].lineno}"))
            continue
        entries[name] = entry
        if cls == P.CLASS:
            if not entry.parts:
                problems.append((name, "expected provisional: <why>; unsure: <doubt>; missing: <evidence>"))
            else:
                problems.extend((name, p) for p in P.part_problems(entry.parts))
        elif cls != "inferred" or not evidence.startswith("inferred: ") or P.weak_text(evidence[10:]):
            problems.append((name, "expected provisional or a reviewed inferred: <reason>"))
    return entries, problems


def definitions(code):
    """Offset, name, value, enum tag (None for macros / anonymous enums).

    Require a provable integer. Use this file's macros and preceding enum
    members, never another unit's same-named macro. Keep offsets through CRLF.
    """
    import magic_dossier as MD
    env = {}
    for m in MD.EnumIndex.DEFINE.finditer(code):
        name, expr = m.groups()
        value = MD.eval_const(expr, env)
        if value is not None:
            env[name] = value
        yield m.start(1), name, value, None
    for m in MD.EnumIndex.ENUM.finditer(code):
        nxt = 0
        for member in re.finditer(r"[^,]+", m[2]):
            mm = re.fullmatch(r"\s*([A-Za-z_]\w*)\s*(?:=\s*(.*?))?\s*", member[0], re.S)
            if not mm:
                nxt = None
                continue
            name, expr = mm.groups()
            value = MD.eval_const(expr, env) if expr is not None else nxt
            nxt = None if value is None else value + 1
            if value is not None:
                env[name] = value
            yield m.start(2) + member.start() + mm.start(1), name, value, m[1] or m[3]


def scan(tree):
    """Return ({name: Constant}, [(name, problem)]). Reject unowned tags both ways."""
    entries, problems = registry(tree)
    data = P.provisional_names(tree.root)
    for sub in ("include", "src"):
        for rel in tree.walk(sub):
            if rel.endswith(".match.c") or rel.split("/")[-1].startswith(".permute_"):
                continue
            text = tree.text(rel)
            tagged = bool(FS.LOOSE_TAG.search(text))
            if not tagged and not any(name in text for name in entries):
                continue
            code = FS.blank_noise(text)
            lines = FS.split_plain(text)
            starts = [0] + [m.end() for m in re.finditer("\n", text)]

            def point(offset):
                n = bisect.bisect_right(starts, offset)
                return rel, n, offset - starts[n-1] + 1

            tags = {}
            if tagged:
                claimed = P.claimed_lines(lines, text, data) | {t["line"] for t in P.scan_tags(lines)}
                for comment in FS.NOISE.finditer(text):
                    if not FS.LOOSE_TAG.match(comment[0]):
                        continue
                    _, n, col = point(comment.start())
                    if n in claimed:
                        continue
                    tag = TAG.fullmatch(lines[n-1][col-1:])
                    if not tag or lines[n-1].rstrip().endswith("\\"):
                        problems.append((f"{rel}:{n}", "malformed trailing // Provisional name: <unsure> tag"))
                    else:
                        tags[n] = P.norm(tag["line"] or tag["block"])
            declared = set()
            for offset, name, value, family in definitions(code):
                pos = point(offset)
                _, n, _ = pos
                # In `A = 1, B = 2, // ...` only B owns the trailing tag.
                rest = code[offset:starts[n] if n < len(starts) else None]
                tag = None if "," in rest.rstrip().rstrip(",") else tags.pop(n, None)
                entry = entries.get(name)
                if tag is not None and (not entry or entry.cls != P.CLASS):
                    problems.append((name, f"{rel}:{n}: tag without a provisional line in {REGISTRY}"))
                if not entry:
                    continue
                declared.add(offset)
                where = f"{rel}:{n}"
                if entry.declaration:
                    problems.append((name, f"{where}: duplicate definition"))
                entry.declaration = pos
                if value != entry.value:
                    problems.append((name, f"{where}: definition value {value} differs from {entry.value:#x}"))
                if family and family != entry.family:
                    problems.append((name, f"{where}: enum {family} differs from registry family {entry.family}"))
                if entry.cls == P.CLASS:
                    if tag is None:
                        problems.append((name, f"{where}: missing trailing // Provisional name: <unsure> tag"))
                    elif entry.parts and tag != entry.parts["unsure"]:
                        problems.append((name, f"{where}: tag differs from registry unsure:"))
            for n in tags:
                problems.append((f"{rel}:{n}", "orphan provisional tag (not a constant declaration)"))
            for token in ID.finditer(code):
                entry = entries.get(token[0])
                if entry and entry.cls == P.CLASS and token.start() not in declared:
                    entry.uses.append(point(token.start()))
    for name, entry in entries.items():
        if not entry.declaration:
            problems.append((name, f"{REGISTRY}:{entry.lineno}: no declaration in include/ or src/"))
    return entries, problems


USES = "enum_provisional"
DEFS = "enum_provisional_defs"


def objects(entries):
    """(category, identity, site): the very same points as the modder index."""
    for e in entries.values():
        if e.cls != P.CLASS or not e.declaration:
            continue
        yield DEFS, e.identity, e.declaration
        for pos in e.uses:
            yield USES, e.identity + "@" + pos[0], pos


def rises(ids, base):
    for cat in (USES, DEFS):
        for ident, (entity, n) in ids.get(cat, {}).items():
            old_entity, old = (base or {}).get(cat, {}).get(ident, (entity, 0))
            extra = n - (old if old_entity == entity else 0)
            if extra > 0:
                yield cat, ident, entity, extra


CASTS = {"u8": 0xff, "u16": 0xffff, "u32": 0xffffffff}
_OFFSET = re.compile(r"(?:0[xX][\da-fA-F]+|\d+)[uU]?")


def _unwrap(tokens):
    """Drop whole-expression parentheses only: `( A )` yes, `( A ) | ( B )` no."""
    while len(tokens) > 2 and tokens[0] == "(" and tokens[-1] == ")":
        depth = 0
        for i, t in enumerate(tokens):
            depth += (t == "(") - (t == ")")
            if depth == 0 and i < len(tokens) - 1:
                return tokens
        tokens = tokens[1:-1]
    return tokens


def narrow_complement(tokens, env):
    """Value of `(u8) ~ X` / `(u16) ~ (A | B)` (optionally parenthesised): `~` then cast to the narrow type, so a
    byte or half-word mask. u32 keeps the older, signed-tolerant path. Names must all be in env; None otherwise."""
    import magic_dossier as MD
    t = _unwrap(list(tokens))
    if len(t) < 5 or t[0] != "(" or t[2] != ")" or t[1] not in ("u8", "u16") or t[3] != "~":
        return None
    operand = t[4:]
    # one name, or one whole parenthesised mask: `(u8)~A | B` is another expression
    if not (len(operand) == 1 and operand[0] in env or operand[0] == "(" and _unwrap(operand) != operand):
        return None
    if not all(x in env or x in ("(", ")", "|") for x in operand):
        return None
    value = MD.eval_const(" ".join(t[4:]), env)
    return None if value is None else ~value & CASTS[t[1]]


def name_offset(tokens, env, left=None, right=None):
    """Value of `NAME + N` / `NAME - N` (N a plain integer literal), else None.

    Unparenthesised, the sum replaces a single literal only where it parses as one operand there: not after
    `+ - * / % ! ~ )` and not before `* / % [ .`; `left` / `right` are the neighbouring tokens (None at an
    unknown edge, which is refused). `(NAME - N)` needs no context."""
    t = list(tokens)
    if _unwrap(t) == t:
        if left is None or right is None or left in ("+", "-", "*", "/", "%", "!", "~", ")") or right in ("*", "/", "%", "[", ".", "->"):
            return None
    t = _unwrap(t)
    if len(t) != 3 or t[0] not in env or t[1] not in ("+", "-") or not _OFFSET.fullmatch(t[2]):
        return None
    n = MF.parse_int(t[2])
    return env[t[0]] + n if t[1] == "+" else env[t[0]] - n


def neighbours(a, i, j, x, y, old):
    """The tokens just left and right of old[x:y] (the changed lines a[i:j]); None where nothing is known."""
    left = old[x-1] if x else next(reversed(MS.Projection._tokens(a, max(0, i-3), i)[1]), None)
    right = old[y] if y < len(old) else next(iter(MS.Projection._tokens(a, j, min(len(a), j+3))[1]), None)
    return left, right


def conversions(before, after, env, lookup=None):
    """Yield (new line, column, name) for actual equal-value literal replacements.

    Reuse verify-sites' changed-line and byte-token alignment. Unlike the AST
    census this includes 0/1, stores and initializers. No credit for an inserted
    statement, changing an existing name, a comment, or dropping a magic key.
    """
    import magic_dossier as MD
    a, b = (MS._lines(FS.blank_noise(t)) for t in (before, after))
    for op, i, j, k, l in MS._diff(a, b):
        if op != "replace":
            continue
        _, old = MS.Projection._tokens(a, i, j)
        pts, new = MS.Projection._tokens(b, k, l)
        for tag, x, y, u, v in MS._diff(old, new):
            if tag != "replace":
                continue
            literal, tokens = "".join(old[x:y]), new[u:v]
            if y-x != 1 + int(old[x] == "-") or not re.fullmatch(r"-?(?:0[xX][\da-fA-F]+|0|[1-9]\d*)[uUlL]*", literal):
                continue
            # Only spellings emitted by enum_sites, not arbitrary C arithmetic.
            names = [t for t in tokens if ID.fullmatch(t) and t not in CASTS]
            if not names or len(set(names)) != len(names) or not any(t in env for t in names):
                continue
            if lookup and "|" in tokens and any(t not in env for t in names):
                lookup()
            number = MF.parse_int(literal)
            exact = narrow_complement(tokens, env) if "~" in tokens else None
            if exact is None and ("+" in tokens or "-" in tokens):
                exact = name_offset(tokens, env, *neighbours(a, i, j, x, y, old))
            if exact is not None:
                # `(u8)~X` and `X - 1` are the spelling of exactly one value: no wrapping slack.
                if exact != number:
                    continue
            else:
                if not all(t in env or t in ("(", ")", "u32", "~", "|", "<", "24") for t in tokens):
                    continue
                if "<" in tokens and tokens.count("<") != 2:
                    continue
                expression = " ".join(tokens).replace("< <", "<<")
                if "<<" in expression and not re.search(r"<< 24(?: \))*$", expression):
                    continue
                value = MD.eval_const(expression, env)
                if value is None or not MS._same_value(number, value):
                    continue
            for off in range(u, v):
                if new[off] in names:
                    yield (*pts[off], new[off])


def credits(tree, entries, ids, base, ref="HEAD", before=None):
    """Additional per-identity caps for this update, never persisted as a pool.

    A new definition is funded only by a conversion that actually used THAT
    constant, even if the header and caller are in different areas. A use is
    charged in its own file. Git is needed only on an increase, not in CI after
    the identities have been lowered or when a constant is promoted.
    """
    import magic_dossier as MD
    import magic_owner as MO
    rises_now = list(rises(ids, base))
    paths = {i.rsplit("@", 1)[1] for cat, i, _, _ in rises_now if cat == USES}
    if not paths:
        return {}
    if before is None:
        before = MS._source_files(tree.root, ref, paths)
        # Never replay already spent credits from an earlier ratchet.
        try:
            data = subprocess.check_output(["git", "show", "--end-of-options", f"{ref}:{MO.IDENTITIES}"], cwd=tree.root)
        except subprocess.CalledProcessError as exc:
            raise ValueError(f"cannot read {ref}:{MO.IDENTITIES}") from exc
        prior, problems = MO.parse(data.decode("utf-8"))
        if problems or any(prior.get(c, {}) != base.get(c, {}) for c in (USES, DEFS)):
            raise ValueError("--enum-base does not carry the current enum identities")
    env = {name: e.value for name, e in entries.items()}
    uses = {(p, n, c, e.name) for e in entries.values() for p, n, c in e.uses if p in paths}
    # Only mixed masks need a lookup of settled names outside the registry.
    loaded = False

    def lookup():
        nonlocal loaded
        if not loaded:
            for name, (v, *_rest) in MD.EnumIndex(tree.root).names.items():
                env.setdefault(name, v)
            loaded = True

    counts = collections.Counter()
    for p in paths:
        for n, c, name in conversions(before[p], tree.text(p), env, lookup):
            if (p, n, c, name) in uses:
                obj = entries[name].identity
                counts[obj + "@" + p] += 1
                counts[obj] = 1
    return {i: min(extra, counts[i]) for _, i, _, extra in rises_now if counts[i]}


def render(entries):
    def link(pos):
        rel, n, col = pos
        return f"[`{rel}:{n}:{col}`](../{rel}#L{n})"

    lines = ["# Provisional enum constants", "",
             "Generated by `python tools/provisional.py enums`. Search for a constant before relying on its meaning.",
             "Uses are written identifiers in C sources and headers, including macro bodies and both preprocessing arms,",
             "not comments, strings or expansions. Locations are file:line:byte-column.", ""]
    for name, entry in sorted(entries.items()):
        if entry.cls != P.CLASS:
            continue
        p = entry.parts
        lines += [f"## `{name}` = `{entry.value:#x}` ({entry.value})", "",
                  f"- `{entry.family}`: {link(entry.declaration)}",
                  "- Why: " + p["why"], "- Unsure: " + p["unsure"], "- Would settle it: " + p["missing"],
                  f"- Uses ({len(entry.uses)}):" if entry.uses else "- Uses (0): none in C"]
        lines.extend("  - " + link(pos) for pos in sorted(entry.uses))
        lines.append("")
    return "\n".join(lines)


def stage_index(tree, entries):
    tree.set_text(INDEX, render(entries))
    return INDEX in tree.changed()


def promote(tree, name, to, evidence, lane, dry_run):
    entries, problems = scan(tree)
    if problems:
        raise ValueError("%s: %s" % problems[0])
    entry = entries[name]
    if entry.cls != P.CLASS:
        raise ValueError(f"{name} is not provisional")
    reason = re.sub(r"^inferred:\s*", "", P.norm(evidence), flags=re.I)
    if to != "inferred" or P.weak_text(reason):
        raise ValueError("a constant needs --to inferred and reviewed --evidence")
    rel, n, _ = entry.declaration
    lines = FS.split_keepends(tree.text(rel))
    lines[n-1] = re.sub(r"[ \t]*(?://|/\*) Provisional name: [^\r\n]*", "", lines[n-1])
    tree.set_text(rel, "".join(lines))
    rows = tree.text(REGISTRY).splitlines(True)
    old = rows[entry.lineno-1]
    before = " ".join(old.split()[:3])
    rows[entry.lineno-1] = f"{before} inferred inferred: {reason}" + (f" ({P.norm(lane)})" if lane else "") + old[len(old.rstrip("\r\n")):]
    tree.set_text(REGISTRY, "".join(rows))
    entry.cls = to
    stage_index(tree, entries)
    tx = txn.Transaction(tree, [REGISTRY, INDEX, rel])
    return list(tx.check()) if dry_run else tx.commit()
