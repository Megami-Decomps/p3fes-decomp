#!/usr/bin/env python3
"""Ratchet IDENTITY: who owns a magic-number key, and which object is which (speedrev 3B, "ratchet identity" and "no interchangeable credits").

Two defects of the old ratchet, one remedy.

1. KEY OWNER. `readability.py` attributed a magic key (`A:datScriptRunFormula:0`) to "the first sorted file that writes it", `magic_dossier.py` to "the unit
   with the most sites": 144 keys differed by unit and 84 by area at gate 591, and removing the one literal `14` at btlSupport.c:443 moved the key
   `A:datScriptRunFormula:0` (the other sites: 3 / 2 / 15 / 16 in datCalc.c) from the Battle area to Main/Battle/Data: an area RISE with no new key.
   Here the owner is ANCHORED to where the key is declared or defined, never to which literals survive:

     F:Struct.field        the file that defines `Struct` (the first, sorted, of its definitions)
     A:callee:N / C:callee the file that defines the callee (else its first declaration); the callee is identified by its GUEST ADDRESS when the registry
                           knows it, so a rename of the function changes nothing (`A:@001a41b0:0`)
     L:function:local      the file that defines the function (same identification by address)
     G:name                the file that defines the global (identified by address when it has one)

   The owners are PERSISTED in `config/readability_identities.txt` (category `magic_key`: `identity <TAB> owner entity <TAB> sites`) when a key is first
   adopted (`readability.py --init` / `--update`); the persisted owner wins over a re-derived one (a header split or a moved definition does not move the key's
   debt), the difference is reported as DRIFT, and moving an owner is an explicit migration (`readability.py --migrate-owners`, with its proof: the multiset of
   sites and every global total are identical before and after). `readability.py` and `magic_dossier.py` both call `owner_map()`: one rule.

2. CONVERSION CREDITS. A provisional name may only replace a placeholder (CONVERTS in readability.py), but the credit was an aggregate: "5 placeholders left, so
   5 provisional names may appear" (r4-uicalpers-notes: 33 already-named fields rode under a net decrease). The same file records, per OBJECT, what it was
   at the last baseline (`fn_placeholder fn:001a41b0 <entity> <count>`, `field_unk_touched field:Struct+0x18 ...`, `prov_known_wrong fn:...`), and the gate
   accepts a provisional object only through an old -> new transition of THE SAME identity in the SAME area: a placeholder / address-named object that left
   its category, or a reviewed wrong / partly verdict at the same address that is retired by the replacement (`prov_known_wrong` falls at that address). Each
   credit is spent once, by its own object. Nothing borrows another object's placeholder.

3. HOST-INDEPENDENT SPELLING. libclang names a record that has no tag by where it is written, with the ABSOLUTE path of the header as the host opened it
   (`(anonymous at C:\\Users\\...\\include\\Yajima\\y_misc_internal.h:295:5)` on the PC, `/work/include/...` in the CI image): the keys of the fields of such a record
   (`F:YUnitWork::(anonymous at ...).unitIndex`) differed per machine and gate 593 stopped on it. `portable_spelling()` makes every such path repo-relative with
   forward slashes (`(anonymous at include/Yajima/y_misc_internal.h:295:5)`); `readability.py` applies it wherever it builds a key or a type name, to a census
   loaded from disk (`portable_raw`), and `parse()` reports any persisted identity that still names a host (`host_problem`), so `--gate` fails on it.
   Since rtools5 the census no longer writes a line at all: such a record is `Owner::(anonymous:<member path>)` (`Walker.anon_label`: the member's name, else its ordinal
   among the member-less anonymous records of the parent, `/`-joined for nesting); the line spelling remains readable here for older census files and manifests.

Identity strings: `fn:<addr8>` / `data:<addr8>` (registry or the address in the name; else `fn:name:<name>`), `field:<Struct>+0x<offset>` (the compiler's offset;
`field:<Struct>.<name>` when it has none), magic keys as above.
"""
from __future__ import annotations

import collections
import posixpath
import re
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
IDENTITIES = "config/readability_identities.txt"
#: categories whose objects are tracked by identity (the sources of a conversion, the converted, the verdicts) and the magic keys
OBJECT_CATEGORIES = ("fn_placeholder", "fn_addr_named", "fn_provisional", "data_placeholder", "data_addr_named", "data_provisional",
                     "field_unk_touched", "field_unk_untouched", "field_pad_touched", "field_provisional", "prov_known_wrong",
                     "enum_provisional", "enum_provisional_defs")
#: provisional category -> (its source categories, whether a retired known-wrong verdict at the address is a credit too)
CONVERTS_FROM = {"fn_provisional": (("fn_placeholder", "fn_addr_named"), True),
                 "data_provisional": (("data_placeholder", "data_addr_named"), True),
                 "field_provisional": (("field_unk_touched", "field_unk_untouched", "field_pad_touched"), False)}
HEADER = [
    "# Readability identities (tools/magic_owner.py, tools/readability.py): `category <TAB> identity <TAB> owner entity <TAB> count`, sorted.",
    "# magic_key: the PERSISTED owner of each flagged magic key and its site count (anchored to the declaration / definition; moving an owner is `readability.py --migrate-owners`).",
    "# The other categories record, per object, what it was at the last baseline (placeholder / address-named / provisional / known wrong): a provisional name is",
    "# accepted only through its own object's old -> new transition in the same area. For constants (enum:family#NAME#value), the transition is a literal",
    "# converted to that name (per source path for uses). `readability.py --update` lowers this file together with the baseline.",
]


# ------------------------------------------------------------------------------------------------------------- host-independent spelling
#: Where the CI image mounts the tree (`podman run -v <tree>:/work`). The first owner migration (gate 592, run in the image) persisted spellings that carry it.
CONTAINER_ROOTS = ("/work",)
#: libclang names a record that has no tag by where it is written: `(anonymous at <path>:<line>:<col>)`, `(unnamed at ...)`, and with a kind word in newer
#: versions (`(anonymous struct at ...)`). The path is the one the file was OPENED by: absolute, in the host's own spelling (<local checkout>
#: on Windows, `/work/include/X.h` in the image, `/home/u/p3/include/X.h` on a bare checkout). A key built from it differs per host.
_ANON_AT = re.compile(r"\((anonymous|unnamed)((?: (?:struct|union|enum|class))?) at (.+?):(\d+):(\d+)\)")
_WIN_ABS = re.compile(r"^[A-Za-z]:/")
_WIN_ABS_ANY = re.compile(r"(?<![A-Za-z0-9_])[A-Za-z]:[\\/]")


def _below(path, root):
    """The part of `path` under `root` (both with forward slashes), or None. A Windows drive letter compares without case (`c:/x` is `C:/x`)."""
    root = root.rstrip("/")
    if _WIN_ABS.match(root) or _WIN_ABS.match(path):
        lp, lr = path.lower(), root.lower()
    else:
        lp, lr = path, root
    return path[len(root) + 1:] if root and lp.startswith(lr + "/") else None


def portable_path(path, root=None):
    """A path of the tree as `include/Yajima/y_misc_internal.h`: repo-relative, forward slashes, whatever the host spelled it as.

    The root is, in order: the checkout this module lives in (or `root`), the image's mount point, and for a path under neither (a spelling made on another
    checkout, kept in a cache or a note) the leftmost `include/` or `src/` component from which a file of this tree starts. A path that is not
    under the tree at all is returned with forward slashes only (`host_problem` then names it)."""
    p = path.replace("\\", "/")
    if p.startswith(("/", "//")) or _WIN_ABS.match(p):
        p = posixpath.normpath(p)
    base = Path(root) if root else REPO
    for r in (str(base).replace("\\", "/"),) + CONTAINER_ROOTS:
        rest = _below(p, r)
        if rest:
            return rest
    parts = p.split("/")
    starts = [i for i, c in enumerate(parts) if c in ("include", "src") and i + 1 < len(parts)]
    for i in starts:
        if (base / "/".join(parts[i:])).is_file():
            return "/".join(parts[i:])
    if starts and (p.startswith("/") or _WIN_ABS.match(p)):
        return "/".join(parts[starts[0]:])
    return p


def portable_spelling(text, root=None):
    """`text` (a type spelling, a census key, an owner name) with every `(anonymous at <path>:L:C)` / `(unnamed at ...)` path made repo-relative.
    Text without one is returned as it is; the function is idempotent, and two hosts' spellings of one record give the same string."""
    if text is None or " at " not in text:
        return text
    return _ANON_AT.sub(lambda m: "(%s%s at %s:%s:%s)" % (m.group(1), m.group(2), portable_path(m.group(3), root), m.group(4), m.group(5)), text)


def split_field_key(key):
    """`F:Owner.field` -> (Owner, field), split at the LAST `.`: an owner spelled with a path (`Struct::(anonymous at include/X.h:3:5)`, keys
    made before the member-path spelling) contains dots, a field name never does. A trailing `[]` stays on the field."""
    owner, _dot, field = key[2:].rpartition(".")
    return owner, field


def named_owner(owner):
    """The nearest named record of an `Owner` text of a field key: `Struct::(anonymous:unit)` -> `Struct`, `Struct` -> `Struct`."""
    return owner.split("::(", 1)[0]


def host_problem(text):
    """Why `text` (an identity, an owner entity, a key pattern) names the host it was made on, or None: an absolute path in an anonymous record
    spelling, a drive letter path, a backslash. Persisted keys must read the same on every machine."""
    for m in _ANON_AT.finditer(text):
        p = m.group(3)
        if p.startswith("/") or "\\" in p or _WIN_ABS.match(p):
            return "an absolute path in `%s` (spell it repo-relative: `%s`)" % (m.group(0), portable_spelling(m.group(0)))
    if "\\" in text:
        return "a backslash (a Windows path?)"
    if _WIN_ABS_ANY.search(text):
        return "a drive letter path"
    return None


# ------------------------------------------------------------------------------------------------------------- identities
_ADDR_TAIL = re.compile(r"((?:00|01)[0-9a-fA-F]{6})(?:_\w+)?$")
_PH_FN = re.compile(r"^(?:FUN|func)_([0-9A-Fa-f]{8})")
_PH_DATA = re.compile(r"^(?:DAT|D)_([0-9A-Fa-f]{8})")


class Resolver:
    """name -> 8 hex digits of the guest address, from the registry rows `(name, addr, ...)` and the address spelled in the name; None when unknown."""

    def __init__(self, sources=()):
        self.by_name = {}
        for row in sources:
            name, addr = row[0], row[1]
            if re.fullmatch(r"[0-9a-fA-F]{8}", str(addr)):
                self.by_name.setdefault(name, str(addr).lower())

    def addr(self, name):
        if name in self.by_name:
            return self.by_name[name]
        for rx in (_PH_FN, _PH_DATA):
            m = rx.match(name)
            if m:
                return m.group(1).lower()
        m = _ADDR_TAIL.search(name)
        return m.group(1).lower() if m else None

    def fn(self, name):
        a = self.addr(name)
        return "fn:%s" % a if a else "fn:name:%s" % name

    def data(self, name):
        a = self.addr(name)
        return "data:%s" % a if a else "data:name:%s" % name


def key_identity(key, res):
    """The persisted identity of a census key: callee / function / global spelled by guest address when known (`A:@001a41b0:0`)."""
    t = key[0]
    suffix = "[]" if key.endswith("[]") else ""
    body = key[2:-2] if suffix else key[2:]
    if t == "A":
        callee, pos = body.rsplit(":", 1)
        a = res.addr(callee)
        return "A:%s:%s%s" % ("@" + a if a else callee, pos, suffix)
    if t == "C":
        a = res.addr(body)
        return "C:%s%s" % ("@" + a if a else body, suffix)
    if t == "L":
        fn, _, local = body.partition(":")
        a = res.addr(fn)
        return "L:%s:%s%s" % ("@" + a if a else fn, local, suffix)
    if t == "G":
        a = res.addr(body)
        return "G:%s%s" % ("@" + a if a else body, suffix)
    return key


# ------------------------------------------------------------------------------------------------------------- anchors
def build_anchors(raw, resolver=None):
    """Deterministic anchor tables of a census: struct -> defining file, function -> (definition, else declaration) file, global -> file.
    The first file in sorted order wins, so a table never depends on the order the census was merged in."""
    structs, fn_def, fn_decl, data_def, data_decl = {}, {}, {}, {}, {}
    by_addr = {}

    def put(table, name, rel):
        if name not in table or rel < table[name]:
            table[name] = rel
        a = resolver.addr(name) if resolver is not None and any(table is t for t in (fn_def, fn_decl, data_def, data_decl)) else None
        if a:                                           # the same object under another spelling (placeholder / registry name) has the same anchor
            k = (id(table), a)
            if k not in by_addr or rel < by_addr[k]:
                by_addr[k] = rel

    for rec in raw.get("field", ()):
        put(structs, rec[3], rec[0])
    for rec in raw.get("fn_def", ()):
        put(fn_def, rec[3], rec[0])
    for rec in raw.get("fn_decl", ()):
        put(fn_decl, rec[3], rec[0])
    for rec in raw.get("data_decl", ()):
        (put(data_def, rec[3], rec[0]) if rec[4] == "def" else put(data_decl, rec[3], rec[0]))
    return {"struct": structs, "fn_def": fn_def, "fn_decl": fn_decl, "data_def": data_def, "data_decl": data_decl, "_by_addr": by_addr, "_resolver": resolver,
            "_ids": {"fn_def": id(fn_def), "fn_decl": id(fn_decl), "data_def": id(data_def), "data_decl": id(data_decl)}}


def anchor_file(key, anchors):
    """The file a key is declared / defined in, or None (no anchor: the caller falls back to the first site, recorded as such)."""
    t = key[0]
    body = key[2:-2] if key.endswith("[]") else key[2:]
    res, by_addr, ids = anchors.get("_resolver"), anchors.get("_by_addr", {}), anchors.get("_ids", {})

    def look(name, *tables):
        for tab in tables:
            if name in anchors[tab]:
                return anchors[tab][name]
        a = res.addr(name) if res is not None else None
        if a:
            for tab in tables:
                hit = by_addr.get((ids.get(tab), a))
                if hit:
                    return hit
        return None

    if t == "F":
        return anchors["struct"].get(named_owner(split_field_key("F:" + body)[0]))
    if t in ("A", "C"):
        return look(body.rsplit(":", 1)[0] if t == "A" else body, "fn_def", "fn_decl")
    if t == "L":
        return look(body.split(":", 1)[0], "fn_def", "fn_decl")
    if t == "G":
        return look(body, "data_def", "data_decl")
    return None


def owner_map(raw, entity_of, persisted=None, resolver=None, rule="anchor", min_sites=3, keys=None):
    """{key: {"identity", "entity", "derived", "persisted", "drift", "anchor": file|None}} for the keys of the census `magic` records.

    rule "anchor" (the shared rule): persisted owner of the identity if there is one, else the entity of the anchor file, else of the first site.
    rule "first-site" (the OLD rule of readability.py, kept for the migration proof): the entity of the first sorted site. `keys`: only these keys."""
    resolver = resolver or Resolver()
    persisted = persisted or {}
    anchors = build_anchors(raw, resolver)
    first = {}
    sites = collections.Counter()
    for rel, line, col, key, ctx, val, enum in sorted(raw["magic"]):
        sites[key] += 1
        first.setdefault(key, rel)
    out, by_ident = {}, collections.defaultdict(list)
    for key, n in sorted(sites.items()):
        if keys is not None and key not in keys:
            continue
        if keys is None and n < min_sites:
            continue
        ident = key_identity(key, resolver)
        anchor = anchor_file(key, anchors)
        if rule == "first-site":
            derived = entity_of(first[key])
        else:
            derived = entity_of(anchor or first[key])
        out[key] = {"identity": ident, "entity": derived, "derived": derived, "persisted": False, "drift": False, "anchor": anchor, "sites": n}
        by_ident[ident].append(key)
    if rule == "first-site":
        return out
    for ident, ks in by_ident.items():
        # one identity, one owner: the spellings of one object (a rename in progress) share the entity of the first anchored spelling in sorted order
        anchored = [k for k in ks if out[k]["anchor"]]
        entity = out[(anchored or ks)[0]]["derived"]
        for k in ks:
            out[k]["derived"] = entity
            out[k]["entity"] = persisted.get(ident, entity)
            out[k]["persisted"] = ident in persisted
            out[k]["drift"] = ident in persisted and persisted[ident] != entity
    return out


# ------------------------------------------------------------------------------------------------------------- the file
def parse(text, source=IDENTITIES):
    """-> ({category: {identity: (entity, count)}}, [problems])."""
    out, problems = collections.defaultdict(dict), []
    for n, ln in enumerate(text.splitlines(), 1):
        if not ln.strip() or ln.startswith("#"):
            continue
        p = ln.split("\t")
        if len(p) != 4 or not p[3].isdigit():
            problems.append("%s:%d: want `category<TAB>identity<TAB>entity<TAB>count`" % (source, n))
            continue
        cat, ident, entity, count = p[0], p[1], p[2], int(p[3])
        host = host_problem(ident) or host_problem(entity)
        if host:
            problems.append("%s:%d: %s %s names the host it was made on: %s" % (source, n, cat, ident, host))
        if cat != "magic_key" and cat not in OBJECT_CATEGORIES:
            problems.append("%s:%d: unknown category %s" % (source, n, cat))
        elif ident in out[cat]:
            problems.append("%s:%d: %s %s is listed twice" % (source, n, cat, ident))
        else:
            out[cat][ident] = (entity, count)
    return {k: dict(v) for k, v in out.items()}, problems


def dumps(ids):
    """The file text of {category: {identity: (entity, count)}}: header, then sorted lines (a diff is a line diff)."""
    lines = list(HEADER)
    for cat in sorted(ids):
        for ident, (entity, count) in sorted(ids[cat].items()):
            lines.append("%s\t%s\t%s\t%d" % (cat, ident, entity, count))
    return "\n".join(lines) + "\n"


def portable_ids(ids, root=None):
    """The identities with every host-dependent spelling made repo-relative (the one-time conversion of a file written before the fix, `--check` in
    the tests). -> ({category: {identity: (entity, count)}}, [(old identity, new identity)]). Two identities that become one are an error: their
    counts would have to be added, and nothing here may change a count."""
    out, changed = {}, []
    for cat, rows in ids.items():
        new = {}
        for ident, (entity, count) in rows.items():
            nid, nent = portable_spelling(ident, root), portable_spelling(entity, root)
            if nid != ident:
                changed.append((ident, nid))
            if nid in new:
                raise ValueError("%s: %s and another identity are one identity once the host path is removed" % (cat, nid))
            new[nid] = (nent, count)
        out[cat] = new
    return out, changed


def read(path=None):
    """-> (ids or None when the file is absent, problems)."""
    p = Path(path) if path else REPO / IDENTITIES
    if not p.is_file():
        return None, []
    ids, problems = parse(p.read_bytes().decode("utf-8"), p.name)
    return (ids or None), problems        # a file with no entries (truncated, or only its header) is not an adoption: the ratchet runs on counts


def persisted_owners(ids):
    """{identity: entity} of the magic_key lines."""
    return {i: v[0] for i, v in (ids or {}).get("magic_key", {}).items()}


# ------------------------------------------------------------------------------------------------------------- comparison by identity
def lowered_ids(cur, base):
    """The identities file after `--update`: never adds an object that is not in `base`, drops what is gone, lowers counts; the provisional categories and
    the converted objects follow the current census (a provisional object that passed the gate is the new baseline)."""
    out = {}
    for cat in set(cur) | set(base):
        b, c = base.get(cat, {}), cur.get(cat, {})
        if cat in ("fn_provisional", "data_provisional", "field_provisional", "enum_provisional", "enum_provisional_defs"):
            out[cat] = dict(c)
        elif cat == "magic_key":
            out[cat] = {i: (b[i][0], min(b[i][1], c[i][1])) for i in b if i in c}
        else:
            out[cat] = {i: (b[i][0], min(b[i][1], c[i][1])) for i in b if i in c}
    return {k: v for k, v in out.items() if v}


def object_credits(cur, base, area_of):
    """Per-object transitions of the provisional categories. -> (unbacked {category: [(identity, entity, n, why)]}, spent {category: n}).

    A provisional object `I` may exceed its baseline count only by credits of ITS OWN identity, in the SAME area:
      * sites of `I` that were in a source category at the baseline and are not any more (placeholder / address-named / unk_ / pad_ left),
      * for functions and data: a known-wrong verdict at `I`'s address that was in the baseline and is retired now.
    A credit is spent once (the arithmetic is per identity: the surplus is judged against the credits of that identity only)."""
    unbacked, spent = collections.defaultdict(list), collections.Counter()
    for cat, (sources, wrong_credit) in CONVERTS_FROM.items():
        cur_p, base_p = cur.get(cat, {}), base.get(cat, {})
        for ident, (entity, n) in sorted(cur_p.items()):
            b_entity, b_n = base_p.get(ident, (entity, 0))
            extra = n - b_n
            if extra <= 0:
                continue
            credit, why = 0, []
            for src in sources:
                be, bn = base.get(src, {}).get(ident, (None, 0))
                if bn and area_of(be) == area_of(entity):
                    left = max(0, bn - cur.get(src, {}).get(ident, (None, 0))[1])
                    if left:
                        credit += left
                        why.append("%d %s" % (left, src))
                elif bn:
                    why.append("%s was in %s, now in %s" % (src, area_of(be), area_of(entity)))
            if wrong_credit:
                kw_b = base.get("prov_known_wrong", {}).get(ident)
                if kw_b and area_of(kw_b[0]) == area_of(entity) and ident not in cur.get("prov_known_wrong", {}):
                    credit += 1
                    why.append("a retired known-wrong verdict")
            spent[cat] += min(extra, credit)
            if extra > credit:
                hint = ""
                if not credit:      # an object of the same owner and site count (a source object or this category's own row) that is gone from every category: this object may be it, renamed (a type rename, a gp spelling that got an address)
                    gone = [i for src in tuple(sources) + (cat,) for i, (e, bn) in sorted(base.get(src, {}).items())
                            if i != ident and e == entity and bn == n and not any(i in cur.get(c, {}) for c in OBJECT_CATEGORIES)]
                    if gone:
                        hint = " (a rename of %s? `readability.py --rekey OLD=NEW`)" % (gone[0] if len(gone) == 1 else "one of %s%s" % (", ".join(gone[:3]), ", ..." if len(gone) > 3 else ""))
                unbacked[cat].append((ident, entity, extra - credit, ("; ".join(why) or "no placeholder, address-named or known-wrong state of this object in the baseline") + hint))
    return dict(unbacked), dict(spent)
