#!/usr/bin/env python3
"""Readability census and ratchet for the Persona 3 FES decompilation (docs/readability.md).

The goal behind it: the decomp must be COMPLETELY READABLE before anything (a mod API, the Orpheus port) is built on
its source. "Matches the bytes" is the other half of the project's goal; this tool measures how much of the
matching source still reads like decompiler output, per category, per source unit and per module, with exact
definitions (below), and keeps the counts from rising (`config/readability_baseline.json`).

Scope. First-party code only: every compiled unit under `src/` (a `.c` and the `.c` parts it includes) except the
vendor trees (`src/rw`, `src/sce`, `src/cri`, `src/lib`, `src/libc_core.c`, `src/libcdvd.c`, `src/crt0.c`,
`src/_divdi3.c`, `src/_moddi3.c`: tools/progress.py's list), plus the first-party headers of `include/`. Vendor code is
counted nowhere in the goal; `--write-docs` reports their placeholder-name counts apart (`--no-vendor` skips that).

Method. The AST of every unit is read with libclang (`pip install libclang==18.1.1`; `--target=mipsel-unknown-elf
-mabi=32 -std=gnu89`, the unit parsed with and without `-DNON_MATCHING`, as the fields lanes did, so both arms of every
`#ifdef NON_MATCHING` are seen). A site is attributed to the file where it is WRITTEN (the use site of a macro, not the
macro body); sites seen in several translation units (a header, an inline helper) count once. The text of the name
registry (`config/name_sources.txt`) and the baselines of the other gates are read as they are.

Categories (the key is what `--gate` ratchets; every one is a count of sites unless it says "objects"):

  names
   fn_placeholder    function DEFINITIONS named FUN_xxxxxxxx / func_xxxxxxxx (or a derived spelling of one: `_typed`, `_abs`)
   fn_provisional    function definitions whose registry class is `provisional` (docs/naming.md): a reviewed MEDIUM name, applied for
                     readability, with its doubt in the registry, in a `// Provisional name:` tag and in the ledger. They are real names
                     (counted in `fn_named`, no longer in `fn_placeholder`) but not settled ones. RATCHET: unlike every other category the
                     count may RISE, only by converting placeholders or address-named functions (it may not exceed the baseline plus the functions that left
                     `fn_placeholder` and `fn_addr_named` in the same total / area / unit), and it falls when a later lane promotes a name to HIGH
                     (tools/provisional.py promote: registry class change + tag removal). `fn_placeholder` itself may only fall.
   fn_addr_named     function definitions named <module words><own 8 hex digit address> (`bpRoot001ff350`): a module claim, no meaning
   fn_ph_refs        references (calls, address-of) to a placeholder function
   data_provisional  data objects (declaration sites) whose registry class is `provisional` (docs/naming.md): a reviewed MEDIUM name applied for
                     readability, its doubt in the registry, in a `// Provisional name:` tag above one declaration and in the ledger. Real names
                     (counted in `data_named`), not settled ones. RATCHET like `fn_provisional`: it may rise only by converting placeholders or
                     address-named objects (baseline + the sites that left `data_placeholder` and `data_addr_named`), and falls on promotion.
   data_placeholder  data objects named D_/DAT_/gp-based (`iGpffffb668`, `pbGpffffabe8`: one to three type letters + `Gp` + the gp offset)/PTR_, per declaration site
   data_ph_refs      references to those objects
   data_addr_named   data objects named <words><address> (`s_evtMenu_0069ea10`)
   type_addr_named   struct/union/enum/typedef names with an address suffix (`BtlUnitPacket00284f50`)
  structs
   field_provisional   struct fields (declaration sites: every copy of a struct counts) whose `Struct name` has a `provisional` line in
                       config/field_sources.txt (docs/naming.md): a reviewed MEDIUM name, applied for readability, with its doubt in that registry
                       and in a trailing `// Provisional name:` tag on the declaration. Named fields (in `fields_named`), not settled ones.
                       RATCHET like `fn_provisional`: it may rise only by converting `unk_`/`pad` fields (baseline + the fields that left
                       `field_unk_touched`, `field_unk_untouched` and `field_pad_touched`), and falls on promotion. The registry's offset is
                       checked against libclang's (`--gate` fails on a differing one).
   field_unk_touched   `unk_xx` fields (also unk, unknown, gap, dummy, reserved, spare) that some first-party code reads or writes
   field_unk_untouched the same, never touched by code (a layout gap)
   field_pad_touched   `pad_xx`/`pad`/`_pad`/`padding` and `raw_XXXX` (the raw view of a union slot whose typed views are named) fields that code READS
                       (padding is only padding while nothing reads it; a field that is only written, or copied as part of a whole-struct copy, is not read)
   field_pad_untouched padding fields no code reads (legitimate padding: reported, not ratcheted)
   field_unused_touched   `unusedXXXX` fields (docs/naming.md, "Fields nothing reads") that code READS as a named member: a field named unused is not read
   field_unused_untouched `unusedXXXX` fields no code reads: written only (the comment names the writer) or part of a whole-struct / save-image copy
                       (resolved, reported, not ratcheted)
                       An `unk_` field that nothing reads, converted to `pad_XXXX` (a layout gap) or `unusedXXXX` (XXXX: the hex offset, two or more digits), is
                       RESOLVED: it leaves `field_unk_untouched` / `field_unk_touched` (which may only fall), is not a name to settle (`field_provisional` is for
                       names of fields that are read) and is counted in the two informational categories above. A READ is any member reference except the
                       target of a plain assignment (`p->f = v`, `p->f[i] = v` of an array member, `p->f.x = v` of a struct-valued member; not `*p->f = v`,
                       which reads the pointer f); for the unknown categories any member reference is a touch.
  parameters and locals
   param_ph_def     placeholder parameters (param_N, arg0, a0..a3, var1, iVar..) of function definitions
   local_ph_def     placeholder locals of function definitions (local_10, iVar1, uStack, var1, tmp1)
   param_ph_proto   placeholder parameter names in prototypes (header or source declarations)
   param_unnamed_proto  unnamed parameters of prototypes of defined functions (`int f(int, void *)`)
  untyped data
   untyped_decl     DISTINCT declarations (field, parameter, local, global) of type `void *` / an integer that some use site views
                    as a struct pointer: `(T *)x` with x a void*/integer entity, `T *p = voidExpr`, or (void* PARAMETERS) every
                    caller passes the same struct pointer. The payload parameter of a function whose address is taken (a task
                    callback, a table slot) is `untyped_callback_param` instead: its signature is the callback type's (reported,
                    not ratcheted). `untyped_views` counts the use sites.
  magic numbers
   magic_site       integer literals (|value| > 1; masks include 1, `0xFF..` truncation masks excluded) written where a name belongs:
                    `expr == K`, `switch (expr) case K`, `expr & K`, `expr < K` (not of a local: a loop bound), `f(.., K, ..)` for an
                    integer parameter (not the line/size arguments of K_Assert, memcpy and the like), when the same expression key
                    (a field `BtlUnit.charId`, a global, a callee argument position, a function's local) has >= 3 such literal sites
                    tree-wide. A literal that comes from a macro or an enumerator is a name, counted in `named_sites` (what is already
                    good). `magic_with_name_peer` = the same key also has named sites (an enumerator/macro exists: renaming is
                    mechanical).
   magic_key        the keys themselves: the number of constant sets to write
   magic_accepted_site / magic_accepted_key   INFORMATIONAL (not ratcheted): the sites and keys of the magic keys the owner listed in
                    config/magic_accepted.txt as numeric on purpose (coordinates, colours, frame counts, sprite indices: `KEY | reason |
                    reviewer`, one per line; `*` globs). A listed key's sites leave `magic_site` / `magic_key` and are counted here instead;
                    the file ships EMPTY, so nothing moves until the owner decides (docs/readability.md "Accepting a key as numeric").
  raw offsets
   raw_byte_offset  pointer arithmetic with a literal offset on a byte-sized pointee (u8/char/void): `(u8 *)p + 0x18`, `p += 8`
   raw_cast_offset  pointer arithmetic with a literal on a cast result: `((T *)x) + 4`
   raw_int_sum_cast `(T *)(intExpr + 0x18)`: an integer sum with a literal turned into an address
   raw_byte_index   `((u8 *)typed)[0x17]`: a literal subscript over a byte cast of a typed object
   raw_literal_ptr  `(T *)0x0083aa98`: an image address written as a literal
  functions and units
   fn_nocomment     function definitions of >= N lines (default 25) with no comment inside, none in the comment block above
                    (the `// FUN_xxxxxxxx` marker is not a comment)
   unit_findings    `unit` + `outlier` lines of config/name_truth_baseline.txt: names whose retail unit disagrees with the file
   grandfathered    lines of config/plausibility_grandfathered.txt
  provenance (of config/name_sources.txt)
   prov_inferred_weak   `inferred` names with no reason, a forwarding reason (`forwards to X`), or "no function-level reason recorded"
   prov_upstream_unreviewed `upstream-map` names (somebody else's naming) with no `right` verdict in config/name_reviewed.txt
   prov_known_wrong     names that ledger judges `wrong` or `partly` and that are still in the tree

  provisional constants (config/enum_sources.txt, docs/provisional-enums.md)
   enum_provisional       identifier uses outside comments and strings, counted per constant and file
   enum_provisional_defs  definitions; one per constant, including object-like macros
   Both may rise only by converting literals to those very names (against --enum-base, default HEAD).

Informational, not ratcheted: the tables the C defines for a retail address (`data_table`: `static T x[] = {..}; // 006a99d0`), the bytes
of `unk_`/`pad` fields, the inferred names by evidence kind, the retail source files no file of ours carries (needs P3_RETAIL_ELF).

Usage:
    python tools/readability.py                      # census, per-category totals and the worst units
    python tools/readability.py --write-docs         # regenerate docs/readability.md
    python tools/readability.py --gate               # exit 1 when a count rose above config/readability_baseline.json
    python tools/readability.py --update             # ratchet the baseline DOWN (never raises a count)
    python tools/readability.py --init               # (re)write the baseline from the current counts (first time only)
    python tools/readability.py --unit src/Battle/btlMain.c   # one unit's counts and sites
    python tools/readability.py --list CATEGORY      # the sites of one category
    python tools/readability.py --accepted           # config/magic_accepted.txt: each listed key, its reason, reviewer and live site count
    python tools/readability.py --raw census.json    # save the census WITH its stamp (src / include hashes, census code, both arms, libclang); --from-raw refuses a stale one
    python tools/readability.py --from-raw census.json --migrate-owners   # the one-time migration of the magic-key owners (tools/magic_owner.py), with its proof
    python tools/readability.py --migrate-census     # once, on the tree the baseline was lowered on: the gp-spelling census correction (proof printed)
    python tools/readability.py --rekey OLD=NEW [--rekey ...]   # a renamed magic key / struct type / gp placeholder keeps its rows in config/readability_identities.txt (proof printed)

Ratchet identity (tools/magic_owner.py, config/readability_identities.txt): a magic key belongs to the file that DECLARES it (a struct's definition, a callee's or
function's definition, a global's definition), identified by guest address where there is one, persisted when first adopted; the gate also diffs by identity (a
key that is not in the baseline, or that gained sites, fails whatever fell elsewhere) and accepts a provisional name only through the old -> new transition of its
OWN object in the same area (a placeholder / address-named / unk_ object that left its category, or a known-wrong verdict at its address that is retired).

Needs python `clang` (libclang 18). `--gate` without it fails with the install line: a ratchet that silently skips is no gate.
"""
from __future__ import annotations

import argparse
import collections
import contextlib
import hashlib
import json
import multiprocessing as mp
import os
import re
import sys
import time
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
REPO = TOOLS.parent
sys.path.insert(0, str(TOOLS))
import magic_owner as MO  # noqa: E402
sys.path.insert(0, str(TOOLS))
import srcunits as SU  # noqa: E402
import provisional as PV  # noqa: E402
import provisional_enums as PE  # noqa: E402
import txn  # noqa: E402

BASELINE = REPO / "config" / "readability_baseline.json"
REVIEWED = REPO / "config" / "name_reviewed.txt"
SOURCES = REPO / "config" / "name_sources.txt"
TRUTH_BASELINE = REPO / "config" / "name_truth_baseline.txt"
GRANDFATHERED = REPO / "config" / "plausibility_grandfathered.txt"
MAGIC_ACCEPTED = "config/magic_accepted.txt"       # repo-relative; read through `REPO` at call time
DOC = REPO / "docs" / "readability.md"
CLANG_PIN = "18.1.1"
MIN_FN_LINES = 25

# vendor = tools/progress.py VENDOR_PREFIXES; headers: tools/name_dupes.py VENDOR_INCLUDE + the compat headers
VENDOR_SRC = ("src/cri", "src/rw", "src/sce", "src/lib/", "src/libc_core", "src/libcdvd", "src/_moddi3", "src/_divdi3", "src/crt0")
VENDOR_INC = ("include/rw/", "include/sce/", "include/cri/", "include/cri_", "include/libm.h", "include/mw_harvest_compat.h",
              "include/rw", "include/libc.h")

BASE_ARGS = ["--target=mipsel-unknown-elf", "-mabi=32", "-std=gnu89", "-fms-extensions", "-fno-builtin", "-w", "-ferror-limit=0"]

# ---------------------------------------------------------------------------------------------- name shapes
# kept in step with tools/name_audit.py PLACEHOLDER (tests/test_readability.py compares the two on every name of the registry)
#: A gp-relative object the decompiler could not address: `gp0xffffaa08`, or a type letter + `Gp` + the gp offset (`iGpffffb668`, `uGp..`, `fGp..`, `sGp..`, and the
#: pointer / byte / long / char forms `pbGpffffabe8`, `psGpffffabf0`, `puGp..`, `pcGp..`, `piGp..`, `bGp..`, `lGp..`, `cGp..`): one to three lower-case letters.
_GP_PLACEHOLDER = r"^(?:gp0x|[a-z]{1,3}Gp)[0-9A-Fa-f]+(?:_\w+)?$"
#: The rule of gate 593, which knew only `iGp|uGp|fGp|sGp`: `--migrate-census` recounts a tree under it (see migrate_census).
_GP_PLACEHOLDER_GATE593 = r"^(?:gp0x|iGp|uGp|fGp|sGp)[0-9A-Fa-f]+(?:_\w+)?$"


def _placeholder_patterns(gp):
    return [
        re.compile(r"^(?:FUN|func)_[0-9A-Fa-f]{8}(?:_\w+)?$"),
        re.compile(r"^(?:DAT|D|d)_[0-9A-Fa-f]{8}(?:_\w+)?$"),
        re.compile(r"^PTR_(?:\w+_)?[0-9A-Fa-f]{8}(?:_\w+)?$"),
        re.compile(gp),
        re.compile(r"^(?:sub|loc|unk|byte|word|dword|qword|flt|off|instr|j)_[0-9A-Fa-f]{4,8}(?:_\w+)?$"),
        re.compile(r"^[a-z]_[\w]*[0-9A-Fa-f]{6,8}(?:_\w+)?$"),
        re.compile(r"^_(?:gp|sp|ra|s\d|f\d+|a\d|v\d|t\d)$"),
        re.compile(r"^(?:uVar|iVar|fVar|sVar|lVar|pVar|cVar|bVar|uStack|iStack|sStack|fStack|"
                   r"auStack|asStack|aiStack|afStack|aGp|uGp|iGp)\w*$"),
    ]


PLACEHOLDER = _placeholder_patterns(_GP_PLACEHOLDER)
PLACEHOLDER_GATE593 = _placeholder_patterns(_GP_PLACEHOLDER_GATE593)
ADDR_SUFFIX = re.compile(r"^[A-Za-z_]\w*?(?:00|01)[0-9A-Fa-f]{6}(?:_\w+)?$")
#: Ghidra / m2c variable spellings (parameters and locals)
PH_VAR = re.compile(r"^(?:param_?\d+|arg_?\d+|var_?\d+|local_?[0-9a-fA-F]+|[iufscpbl]Var\d+|[a-z]{1,2}Stack_?\w*|"
                    r"a[0-3]|temp\d+|tmp\d+|unk\d+)$")
FIELD_UNK = re.compile(r"^(?:unk|unknown|gap|dummy|reserved|spare|undefined)(?:_?[0-9a-fA-F]+)?$|^unk_\w+$", re.I)
#: padding, and `raw_XXXX` (the raw view of a union slot whose typed views are named: nothing reads the raw view as a member; XXXX the hex offset)
FIELD_PAD = re.compile(r"^(?:_?pad|padding)(?:_?[0-9a-fA-F]+)?$|^_?pad_\w+$|^raw_[0-9a-fA-F]{1,8}$", re.I)
#: `unusedXXXX` (or `unused_XXXX`, bare `unused`): a field that is part of a whole-struct copy and that nothing reads; XXXX is the byte offset in hex
FIELD_UNUSED = re.compile(r"^unused$|^unused_?[0-9a-fA-F]{1,8}$|^unused_\w+$")
#: what follows a member reference when the member is only WRITTEN: `= value` (plain assignment), possibly after `.member` chains (a struct-valued member) and,
#: for an array member, index groups (`p->f[i] = v`, `p->f[i].x = v`); `->` is a pointer dereference, which READS the member
WRITE_AFTER = re.compile(r"^\s*(?:\.\s*[A-Za-z_]\w*\s*)*=(?!=)")
WRITE_AFTER_ARRAY = re.compile(r"^\s*(?:(?:\.\s*[A-Za-z_]\w*|\[[^\[\]]*\])\s*)*=(?!=)")
FORWARD_REASON = re.compile(
    r"^(?:inferred:\s*)?(?:(?:just |simply |only )?(?:forwards?|calls|delegates|jumps|tail-calls|wraps)\b(?: to)?\s+"
    r"[\w:+.\-]+|(?:thin |trivial )?wrapper (?:for|of|around)\s+[\w:+.\-]+)\s*\.?\s*$", re.I)
MARKER = re.compile(r"^\s*//\s*FUN_[0-9A-Fa-f]{8}\b")


def is_placeholder(name: str) -> bool:
    if not name:
        return True
    return any(rx.match(name) for rx in PLACEHOLDER)


_PROV_FIELDS = None


def prov_field_keys():
    """{(struct, name): registry offset} of the `provisional` lines of config/field_sources.txt (read once per process)."""
    global _PROV_FIELDS
    if _PROV_FIELDS is None:
        _PROV_FIELDS = {(e.struct, e.name): e.offset for e in PV.read_field_registry()[0] if e.cls == PV.CLASS}
    return _PROV_FIELDS


def is_addr_named(name: str) -> bool:
    return bool(ADDR_SUFFIX.match(name)) and not is_placeholder(name)


def is_vendor_src(rel: str) -> bool:
    return rel.startswith(VENDOR_SRC)


def is_vendor_inc(rel: str) -> bool:
    return rel.startswith(VENDOR_INC)


# ---------------------------------------------------------------------------------------------- extraction (libclang)
CATS_SITE = (
    "fn_def", "fn_decl", "fn_ph_ref", "data_decl", "data_ph_ref", "type_name", "field", "field_touch", "field_read",
    "param_ph_def", "local_ph_def", "param_ph_proto", "param_unnamed_proto", "untyped_view", "voidparam_pass",
    "fn_addr", "data_table", "magic", "named", "field_offset", "raw_byte_offset", "raw_cast_offset", "raw_int_sum_cast", "raw_byte_index", "raw_literal_ptr",
)


def _need_clang():
    try:
        import clang.cindex as ci  # noqa: F401
    except ImportError:
        sys.exit("readability: python `clang` is missing: pip install libclang==%s" % CLANG_PIN)


def tagless(spelling):
    """True for libclang's spelling of a record with no tag (`struct (unnamed at <path>:L:C)`, `Owner::(anonymous at ...)`)."""
    return "unnamed" in spelling or "anonymous" in spelling


class Walker:
    """One translation-unit walk. Results are sets of tuples keyed by category (merged across units later)."""

    def __init__(self, path: str, arm: bool, lines_cache: dict, vendor: bool = False):
        import clang.cindex as ci
        import ctypes
        self.ci = ci
        self.K = ci.CursorKind
        self.T = ci.TypeKind
        self.ctypes = ctypes
        self.path = path
        self.arm = arm
        self.vendor = vendor          # walk the vendor trees instead (light: names, fields, locals only)
        self.lines = lines_cache
        self.rec = {c: set() for c in CATS_SITE}
        self._rel = {}
        self._tok = {}
        lib = ci.conf.lib
        self._spell = lib.clang_getSpellingLocation
        self._spell.argtypes = [ci.SourceLocation, ctypes.POINTER(ci.c_object_p), ctypes.POINTER(ctypes.c_uint),
                                ctypes.POINTER(ctypes.c_uint), ctypes.POINTER(ctypes.c_uint)]
        self._spell.restype = None
        self._fnames = {}
        self._callees = set()

    # -- files
    def relfile(self, name):
        r = self._rel.get(name, 0)
        if r != 0:
            return r
        p = os.path.abspath(name).replace("\\", "/")
        root = str(REPO).replace("\\", "/")
        r = p[len(root) + 1:] if p.startswith(root + "/") else None
        if r is not None:
            if r.startswith("src/"):
                if is_vendor_src(r) != self.vendor:
                    r = None
            elif r.startswith("include/"):
                if is_vendor_inc(r) != self.vendor:
                    r = None
            else:
                r = None
        self._rel[name] = r
        return r

    def pos(self, c):
        loc = c.location
        f = loc.file
        if f is None:
            return None
        r = self.relfile(f.name)
        if r is None:
            return None
        return (r, loc.line, loc.column)

    def in_define(self, c, text=None):
        """True when the literal `c` is NOT written at its own location: it comes from a macro body (a name, not a literal written
        here). libclang places an expression inside a macro expansion at the use site of the macro, so the source text there is the
        macro's name and not the literal's spelling."""
        loc = c.location
        f = loc.file
        if f is None:
            return False
        lines = self.lines.get(f.name)
        if lines is None:
            try:
                lines = open(f.name, "r", encoding="latin-1", newline="").read().splitlines()
            except OSError:
                lines = []
            self.lines[f.name] = lines
        if text is None:
            text = self.tok0(c)
        if not text or loc.line < 1 or loc.line > len(lines):
            return False
        return not lines[loc.line - 1].startswith(text, loc.column - 1)

    # -- expressions
    def kids(self, c):
        return list(c.get_children())

    def strip(self, c, casts=False):
        K = self.K
        while True:
            k = c.kind
            if k in (K.UNEXPOSED_EXPR, K.PAREN_EXPR) or (casts and k == K.CSTYLE_CAST_EXPR):
                ch = self.kids(c)
                if not ch:
                    return c
                c = ch[-1]
                continue
            return c

    def tok0(self, c):
        for t in c.get_tokens():
            return t.spelling
        return ""

    def int_value(self, c):
        """(value, from_macro_body) of an INTEGER_LITERAL (or a negated one), else None."""
        K = self.K
        neg = False
        e = self.strip(c)
        if e.kind == K.UNARY_OPERATOR:
            ch = self.kids(e)
            if len(ch) == 1:
                inner = self.strip(ch[0])
                if inner.kind == K.INTEGER_LITERAL and self.tok0(e) == "-":
                    neg, e = True, inner
        if e.kind != K.INTEGER_LITERAL:
            return None
        spelling = self.tok0(e)
        s = spelling.rstrip("uUlL")
        try:
            if re.fullmatch(r"0[0-7]+", s):
                v = int(s, 8)
            else:
                v = int(s, 0)
        except ValueError:
            return None
        return (-v if neg else v), self.in_define(e, spelling)

    def tkind(self, t):
        return t.get_canonical().kind

    def is_int(self, t):
        T = self.T
        return self.tkind(t) in (T.INT, T.UINT, T.LONG, T.ULONG, T.SHORT, T.USHORT, T.CHAR_S, T.CHAR_U, T.SCHAR, T.UCHAR,
                                 T.LONGLONG, T.ULONGLONG, T.ENUM, T.BOOL)

    def is_ptr(self, t):
        return self.tkind(t) == self.T.POINTER

    def pointee_kind(self, t):
        c = t.get_canonical()
        if c.kind != self.T.POINTER:
            return None
        return c.get_pointee().get_canonical().kind

    def byteish_ptr(self, t):
        T = self.T
        k = self.pointee_kind(t)
        return k in (T.CHAR_S, T.CHAR_U, T.SCHAR, T.UCHAR, T.VOID)

    def record_ptr_name(self, t):
        c = t.get_canonical()
        if c.kind != self.T.POINTER:
            return None
        p = c.get_pointee().get_canonical()
        if p.kind == self.T.RECORD:
            label = self.anon_label(p.get_declaration()) if tagless(p.spelling) else None
            if label:       # keep the qualifiers of the spelling (`const Owner::(anonymous:x)`): only the line-based part is replaced
                return re.match(r"(?:(?:const|volatile) )*", p.spelling)[0] + label
            return MO.portable_spelling(p.spelling, REPO).replace("struct ", "").replace("union ", "")
        return None

    def anon_label(self, rec):
        """`Owner::(anonymous:path)` for the record `rec` that has no tag, or None when it cannot be placed.

        `Owner` is the nearest enclosing record with a name. `path` has one `/`-joined segment per anonymous level, outermost first: the member's
        own name when the record is the type of a named member (`struct { ... } unit;` -> `unit`), else its 1-based ordinal among the member-less
        anonymous records of the same parent (`struct { ... };` -> `1`; an identifier never starts with a digit, so the two cannot collide).
        Nothing in it depends on a line, a column or the checkout."""
        K = self.K
        records = (K.STRUCT_DECL, K.UNION_DECL)
        segments, cur = [], rec
        while cur is not None and cur.kind in records and tagless(cur.type.spelling):
            parent = cur.semantic_parent
            if parent is None or parent.kind not in records:
                return None
            segment = self.member_segment(parent, cur)
            if segment is None:
                return None
            segments.append(segment)
            cur = parent
        if not segments or cur is None or cur.kind not in records:
            return None
        owner = cur.type.spelling
        for pre in ("struct ", "union "):
            if owner.startswith(pre):
                owner = owner[len(pre):]
        return "%s::(anonymous:%s)" % (owner, "/".join(reversed(segments)))

    def member_segment(self, parent, rec):
        """The name of the member of `parent` whose type is the anonymous record `rec` (through arrays and pointers), else its ordinal among the
        member-less anonymous records of `parent`; None when `rec` is not a member of it."""
        K, T = self.K, self.T
        records = (K.STRUCT_DECL, K.UNION_DECL)
        children = self.kids(parent)
        declared = {}
        for ch in children:
            if ch.kind != K.FIELD_DECL or not ch.spelling:
                continue
            ty = ch.type.get_canonical()
            while ty.kind in (T.CONSTANTARRAY, T.INCOMPLETEARRAY, T.VARIABLEARRAY, T.POINTER):
                ty = ty.get_pointee().get_canonical() if ty.kind == T.POINTER else ty.element_type.get_canonical()
            decl = ty.get_declaration()
            if decl is not None and decl.kind in records:
                declared.setdefault(decl.hash, ch.spelling)
        if rec.hash in declared:
            return declared[rec.hash]
        ordinal = 0
        for ch in children:
            if ch.kind in records and tagless(ch.type.spelling) and ch.hash not in declared:
                ordinal += 1
                if ch == rec:
                    return str(ordinal)
        return None

    def inner_type(self, c):
        """The type of an expression BEFORE implicit conversions (the unexposed wrappers hold the converted type)."""
        K = self.K
        while c.kind in (K.UNEXPOSED_EXPR, K.PAREN_EXPR):
            ch = self.kids(c)
            if len(ch) != 1:
                break
            c = ch[0]
        return c.type, c

    def ekey(self, c, fn):
        """A stable identity for the expression a literal is compared with, or None."""
        K = self.K
        e = self.strip(c, casts=True)
        k = e.kind
        if k == K.MEMBER_REF_EXPR:
            ref = e.referenced
            if ref is None:
                return None
            own = ref.semantic_parent
            oname = own.type.spelling if own is not None else "?"
            for pre in ("struct ", "union "):
                if oname.startswith(pre):
                    oname = oname[len(pre):]
            # a record with no tag is keyed by WHERE it sits in its named record (`Struct::(anonymous:unit)`, `Struct::(anonymous:1/2)`), never by the
            # line it is written on; a record that cannot be placed keeps libclang's spelling, repo-relative here (the path is the host's own)
            label = self.anon_label(own) if own is not None and tagless(oname) else None
            return "F:%s.%s" % (label or MO.portable_spelling(oname, REPO), ref.spelling)
        if k == K.DECL_REF_EXPR:
            ref = e.referenced
            if ref is None:
                return None
            if ref.kind == K.VAR_DECL:
                sp = ref.semantic_parent
                if sp is not None and sp.kind == K.TRANSLATION_UNIT:
                    return "G:%s" % ref.spelling
                return "L:%s:%s" % (fn or "?", ref.spelling)
            if ref.kind == K.PARM_DECL:
                return "L:%s:%s" % (fn or "?", ref.spelling)
            return None
        if k == K.CALL_EXPR:
            ref = e.referenced
            return "C:%s" % ref.spelling if ref is not None else None
        if k == K.ARRAY_SUBSCRIPT_EXPR:
            ch = self.kids(e)
            base = self.ekey(ch[0], fn) if ch else None
            return base + "[]" if base else None
        return None

    def named_const(self, c):
        """True when the expression is a name for an integer: an enumerator, or a literal that comes from a macro body."""
        K = self.K
        e = self.strip(c)
        if e.kind == K.DECL_REF_EXPR:
            ref = e.referenced
            return ref is not None and ref.kind == K.ENUM_CONSTANT_DECL
        if e.kind == K.INTEGER_LITERAL:
            return self.in_define(e)
        return False

    # -- the walk
    def run(self, owned_headers):
        ci, K = self.ci, self.K
        idx = ci.Index.create()
        args = BASE_ARGS + ["-I" + str(REPO / "include"), "-I" + str(REPO / "src")] + (["-DNON_MATCHING"] if self.arm else [])
        try:
            tu = idx.parse(self.path, args=args)
        except ci.TranslationUnitLoadError as exc:
            return {"error": str(exc)}
        stack = []
        for c in tu.cursor.get_children():
            f = c.location.file
            if f is None:
                continue
            r = self.relfile(f.name)
            if r is None:
                continue
            if r.startswith("include/") and r not in owned_headers:
                continue
            stack.append((c, None))
        while stack:
            c, fn = stack.pop()
            k = c.kind
            if k == K.FUNCTION_DECL:
                self.function(c, stack)
            elif k == K.VAR_DECL:
                self.variable(c, fn, stack)
            elif k in (K.STRUCT_DECL, K.UNION_DECL):
                self.record(c, stack)
            elif k == K.FIELD_DECL:
                self.field(c)
            elif k in (K.ENUM_DECL, K.TYPEDEF_DECL):
                self.type_name(c)
                if k == K.ENUM_DECL:
                    continue
            elif k == K.MEMBER_REF_EXPR:
                self.member_ref(c)
                stack.extend((x, fn) for x in self.kids(c))
            elif k == K.DECL_REF_EXPR:
                self.decl_ref(c)
            elif self.vendor and k in (K.CALL_EXPR, K.BINARY_OPERATOR, K.COMPOUND_ASSIGNMENT_OPERATOR, K.SWITCH_STMT,
                                       K.CSTYLE_CAST_EXPR, K.ARRAY_SUBSCRIPT_EXPR):
                stack.extend((x, fn) for x in self.kids(c))
            elif k == K.CALL_EXPR:
                self.call(c, fn)
                stack.extend((x, fn) for x in self.kids(c))
            elif k == K.BINARY_OPERATOR:
                self.binary(c, fn)
                stack.extend((x, fn) for x in self.kids(c))
            elif k == K.COMPOUND_ASSIGNMENT_OPERATOR:
                self.compound(c, fn)
                stack.extend((x, fn) for x in self.kids(c))
            elif k == K.SWITCH_STMT:
                self.switch(c, fn)
                stack.extend((x, fn) for x in self.kids(c))
            elif k == K.CSTYLE_CAST_EXPR:
                self.cast(c, fn)
                stack.extend((x, fn) for x in self.kids(c))
            elif k == K.ARRAY_SUBSCRIPT_EXPR:
                self.subscript(c, fn)
                stack.extend((x, fn) for x in self.kids(c))
            else:
                stack.extend((x, fn) for x in self.kids(c))
        return {k: sorted(v) for k, v in self.rec.items() if v}

    # handlers ---------------------------------------------------------------------------------------------
    def function(self, c, stack):
        K = self.K
        p = self.pos(c)
        if p is None:
            return
        name = c.spelling
        kids = self.kids(c)
        params = [x for x in kids if x.kind == K.PARM_DECL]
        if c.is_definition():
            e = c.extent
            a, b = e.start.line, e.end.line
            sp = self.pos(c)
            self.rec["fn_def"].add((p[0], p[1], p[2], name, a, b, _documented(self.lines, p[0], a, b)))
            for q in params:
                nm = q.spelling
                if nm and PH_VAR.match(nm):
                    qp = self.pos(q)
                    if qp:
                        self.rec["param_ph_def"].add((qp[0], qp[1], qp[2], nm))
            for ch in kids:
                if ch.kind == K.COMPOUND_STMT:
                    stack.append((ch, name))
        else:
            self.rec["fn_decl"].add((p[0], p[1], p[2], name))
            for q in params:
                nm = q.spelling
                qp = self.pos(q)
                if qp is None:
                    continue
                if not nm:
                    if SDK_NAME.match(c.spelling):
                        continue
                    self.rec["param_unnamed_proto"].add((qp[0], qp[1], qp[2], c.spelling))
                elif PH_VAR.match(nm):
                    self.rec["param_ph_proto"].add((qp[0], qp[1], qp[2], nm))

    def variable(self, c, fn, stack):
        K = self.K
        p = self.pos(c)
        if p is None:
            return
        sp = c.semantic_parent
        name = c.spelling
        if sp is not None and sp.kind == K.TRANSLATION_UNIT:
            is_extern = c.storage_class == self.ci.StorageClass.EXTERN
            self.rec["data_decl"].add((p[0], p[1], p[2], name, "extern" if is_extern else "def"))
            if not is_extern and c.is_definition():
                self.data_table(c, p, name)
        elif name and PH_VAR.match(name) and fn is not None:
            self.rec["local_ph_def"].add((p[0], p[1], p[2], name))
        # an initialiser can hold casts and implicit void* conversions
        ch = self.kids(c)
        if ch:
            self.var_init(c, ch, fn)
            stack.extend((x, fn) for x in ch)

    def data_table(self, c, p, name):
        """A table the C defines for a retail address (`static T x[] = {...}; // 006a99d0`): its address and size."""
        f = c.location.file
        lines = self.lines.get(f.name) if f is not None else None
        if lines is None and f is not None:
            try:
                lines = open(f.name, "r", encoding="latin-1", newline="").read().splitlines()
            except OSError:
                lines = []
            self.lines[f.name] = lines
        if not lines or not (1 <= p[1] <= len(lines)):
            return
        m = re.search(r"//\s*(?:0x)?([0-9A-Fa-f]{6,8})\b", lines[p[1] - 1])
        if not m:
            return
        addr = int(m.group(1), 16)
        try:
            size = c.type.get_size()
        except Exception:
            size = 0
        if 0x100000 <= addr < 0x1000000 and size > 0:
            self.rec["data_table"].add((p[0], p[1], p[2], name, addr, size))

    def var_init(self, c, kids, fn):
        K = self.K
        if not kids:
            return
        tgt = self.record_ptr_name(c.type)
        if tgt is None:
            return
        init = kids[-1]
        if init.kind in (K.TYPE_REF, K.INIT_LIST_EXPR):
            return
        it, ie = self.inner_type(init)
        if self.pointee_kind(it) == self.T.VOID and self.record_ptr_name(it) is None:
            self.note_untyped(ie, tgt, fn, "init")

    def record(self, c, stack):
        K = self.K
        nm = c.spelling
        if nm and "unnamed" not in nm and "anonymous" not in nm:
            self.type_name(c)
        stack.extend((x, None) for x in self.kids(c) if x.kind in (K.FIELD_DECL, K.STRUCT_DECL, K.UNION_DECL))

    def type_name(self, c):
        p = self.pos(c)
        nm = c.spelling
        if p is None or not nm or "unnamed" in nm or "anonymous" in nm:
            return
        self.rec["type_name"].add((p[0], p[1], p[2], nm))

    def owner_name(self, f):
        K = self.K
        cur = f.semantic_parent
        while cur is not None and cur.kind in (K.STRUCT_DECL, K.UNION_DECL):
            nm = cur.type.spelling
            for pre in ("struct ", "union "):
                if nm.startswith(pre):
                    nm = nm[len(pre):]
            if nm and "unnamed" not in nm and "anonymous" not in nm:
                return nm
            cur = cur.semantic_parent
        return "?"

    def field(self, c):
        p = self.pos(c)
        if p is None:
            return
        nm = c.spelling
        try:
            size = c.type.get_size()
        except Exception:
            size = 0
        if size < 0:
            size = 0
        owner = self.owner_name(c)
        self.rec["field"].add((p[0], p[1], p[2], owner, nm, size))
        if (owner, nm) in prov_field_keys() or FIELD_UNK.match(nm) or FIELD_PAD.match(nm) or FIELD_UNUSED.match(nm):
            self.rec["field_offset"].add((p[0], p[1], p[2], owner, nm, self.field_offset(c, nm)))

    def field_offset(self, f, name):
        """The byte offset of the member `name` in the nearest named record above the FIELD_DECL `f`; -1 when libclang cannot say."""
        K = self.K
        cur = f.semantic_parent
        while cur is not None and cur.kind in (K.STRUCT_DECL, K.UNION_DECL):
            nm = cur.type.spelling
            if nm and "unnamed" not in nm and "anonymous" not in nm:
                try:
                    bits = cur.type.get_offset(name)
                except Exception:
                    return -1
                return bits // 8 if bits >= 0 else -1
            cur = cur.semantic_parent
        return -1

    def member_ref(self, c):
        ref = c.referenced
        if ref is None or ref.kind != self.K.FIELD_DECL:
            return
        nm = ref.spelling
        if not (FIELD_UNK.match(nm) or FIELD_PAD.match(nm) or FIELD_UNUSED.match(nm)):
            return
        p = self.pos(ref)
        if p is None:
            return
        key = (p[0], p[1], p[2], self.owner_name(ref), nm)
        self.rec["field_touch"].add(key)
        if not self.is_plain_write(c):
            self.rec["field_read"].add(key)

    def is_plain_write(self, c):
        """True when the member reference `c` is the target of a plain assignment (`p->f = v;`, `p->f[i] = v;`, `p->f.x = v;`): the member is written, not
        read. A compound assignment (`|=`, `++`), a comparison, an operand, an address-of, a dereference (`*p->f = v` reads the pointer `f`), an index
        of a pointer member or a reference inside a macro expansion is a read."""
        end = c.extent.end
        f = end.file
        if f is None:
            return False
        lines = self.lines.get(f.name)
        if lines is None:
            try:
                lines = open(f.name, "r", encoding="latin-1", newline="").read().splitlines()
            except OSError:
                lines = []
            self.lines[f.name] = lines
        n = end.line
        if not 1 <= n <= len(lines):
            return False
        rest = lines[n - 1][end.column - 1:]
        while not rest.strip() and n < len(lines) and n - end.line < 2:
            n += 1
            rest = lines[n - 1]
        start = c.extent.start
        if start.file is not None and start.file.name == f.name and 1 <= start.line <= len(lines) and \
                lines[start.line - 1][:max(0, start.column - 1)].rstrip().endswith("*"):
            return False                  # `*p->f = v`: the member is the pointer that is dereferenced
        array = c.type.kind in (self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY, self.T.VARIABLEARRAY)
        return bool((WRITE_AFTER_ARRAY if array else WRITE_AFTER).match(rest))

    def decl_ref(self, c):
        K = self.K
        nm = c.spelling
        if not nm:
            return
        ph = is_placeholder(nm)
        p = self.pos(c)
        if p is None:
            return
        if not ph:
            ref = c.referenced
            if ref is not None and ref.kind == K.FUNCTION_DECL and p not in self._callees:
                self.rec["fn_addr"].add((nm,))      # a function used as a value: a callback, a table slot
            return
        ref = c.referenced
        if ref is None:
            return
        if ref.kind == K.FUNCTION_DECL:
            if p not in self._callees:
                self.rec["fn_addr"].add((nm,))
            self.rec["fn_ph_ref"].add((p[0], p[1], p[2], nm))
        elif ref.kind == K.VAR_DECL:
            sp = ref.semantic_parent
            if sp is not None and sp.kind == K.TRANSLATION_UNIT:       # a data object, not a local that is named like one
                self.rec["data_ph_ref"].add((p[0], p[1], p[2], nm))

    # -- untyped views
    def note_untyped(self, e, target, fn, how):
        """`e` (stripped, no implicit casts) is a void*/integer entity viewed as a pointer to struct `target`."""
        K = self.K
        e = self.strip(e)
        pp = self.pos(e) or self.pos(e)
        if pp is None:
            return
        ref = e.referenced if e.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR) else None
        if ref is None or ref.kind not in (K.VAR_DECL, K.PARM_DECL, K.FIELD_DECL):
            self.rec["untyped_view"].add((pp[0], pp[1], pp[2], "expr:" + e.kind.name, "", "", target, how))
            return
        dp = self.pos(ref)
        if dp is None:
            return
        if ref.kind == K.FIELD_DECL:
            key = "F:%s.%s" % (self.owner_name(ref), ref.spelling)
        elif ref.kind == K.PARM_DECL:
            key = "P:%s:%s:%d" % (fn, ref.spelling, dp[1])
        else:
            sp = ref.semantic_parent
            if sp is not None and sp.kind == K.TRANSLATION_UNIT:
                key = "G:%s" % ref.spelling
            else:
                key = "L:%s:%s:%d" % (fn, ref.spelling, dp[1])
        self.rec["untyped_view"].add((pp[0], pp[1], pp[2], key, "%s:%d" % (dp[0], dp[1]), MO.portable_spelling(ref.type.spelling, REPO), target, how))

    def cast(self, c, fn):
        K, T = self.K, self.T
        ch = self.kids(c)
        if not ch:
            return
        operand = ch[-1]
        tt = c.type
        if not self.is_ptr(tt):
            return
        p = self.pos(c)
        if p is None:
            return
        o = self.strip(operand)
        ot = o.type
        tgt = self.record_ptr_name(tt)
        # (a) a struct view of a void* / integer entity
        if tgt is not None:
            if self.pointee_kind(ot) == T.VOID and self.record_ptr_name(ot) is None:
                self.note_untyped(o, tgt, fn, "cast")
            elif self.is_int(ot) and o.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR):
                self.note_untyped(o, tgt, fn, "cast-int")
        # (b) (T *)(int + literal)
        if self.is_int(ot) and o.kind == K.BINARY_OPERATOR:
            oc = self.kids(o)
            if len(oc) == 2 and self.tok_op(o, oc[0], oc[1]) in ("+", "-"):
                lits = [self.int_value(x) for x in oc]
                if any(v is not None and not v[1] and v[0] not in (0,) for v in lits) and not all(v is not None for v in lits):
                    self.rec["raw_int_sum_cast"].add((p[0], p[1], p[2]))
        # (d) (T *)0x0083aa98
        v = self.int_value(o) if o.kind in (K.INTEGER_LITERAL, K.UNARY_OPERATOR) else None
        if v is not None and not v[1] and (v[0] >> 28) in (0, 2, 3) and 0x100000 <= (v[0] & 0x0FFFFFFF) < 0x02000000:
            self.rec["raw_literal_ptr"].add((p[0], p[1], p[2]))    # an image address (RAM and its aliases), not a register or a small number

    def tok_op(self, node, lhs, rhs):
        """The operator spelling of a binary/compound-assignment node: the first punctuation between its operands
        (only that gap is tokenised: a node with a thousand-term chain would be quadratic otherwise)."""
        ci = self.ci
        try:
            rng = ci.SourceRange.from_locations(lhs.extent.end, rhs.extent.start)
            for t in node.translation_unit.get_tokens(extent=rng):
                if t.kind.name == "PUNCTUATION" and t.spelling not in (")", "("):
                    return t.spelling
        except Exception:
            return ""
        return ""

    def literal_site(self, ctx, e, other, fn, enum_hint=False, extra=""):
        """Record `other` (the compared/switched/called expression) against the literal expression `e`."""
        v = self.int_value(e)
        p = self.pos(e)
        if p is None:
            return
        key = self.ekey(other, fn) if not isinstance(other, str) else other
        if key is None or (ctx == "ord" and key.startswith("L:")):
            return          # an ordering test of a local is a loop bound or a range, not a state/id
        if v is not None:
            val, from_macro = v
            if ctx == "mask" and val > 3 and (val & (val + 1)) == 0:
                return          # 0xFF / 0xFFFF / 0x7FFFFFFF: a truncation or field-width mask, not a flag
            if from_macro:
                self.rec["named"].add((p[0], p[1], p[2], key, ctx, "macro"))
            elif abs(val) > 1 or ctx == "mask" and val not in (0,):
                self.rec["magic"].add((p[0], p[1], p[2], key, ctx, val, 1 if enum_hint else 0))
        elif self.named_const(e):
            self.rec["named"].add((p[0], p[1], p[2], key, ctx, "enum"))

    def binary(self, c, fn):
        K, T = self.K, self.T
        ch = self.kids(c)
        if len(ch) != 2:
            return
        lhs, rhs = ch
        ls, rs = self.strip(lhs), self.strip(rhs)
        lit_l = ls.kind in (K.INTEGER_LITERAL, K.UNARY_OPERATOR) and self.int_value(lhs) is not None
        lit_r = rs.kind in (K.INTEGER_LITERAL, K.UNARY_OPERATOR) and self.int_value(rhs) is not None
        nam_l = self.named_const(lhs)
        nam_r = self.named_const(rhs)
        rt = c.type
        # pointer arithmetic with a literal offset
        if self.is_ptr(rt):
            for ptr, off in ((ls, rs), (rs, ls)):
                if self.is_ptr(ptr.type) and self.is_int(off.type):
                    ov = self.int_value(off)
                    stride = off.kind == K.BINARY_OPERATOR and any(
                        self.int_value(x) is not None for x in self.kids(off))
                    # +-1 on a byte pointer is the next byte of a stream, not an offset into a structure
                    if (ov is not None and not ov[1] and abs(ov[0]) > 1) or (stride and self.tok_op(off, self.kids(off)[0], self.kids(off)[1]) == "*"):
                        p = self.pos(c)
                        if p is not None:
                            if self.byteish_ptr(ptr.type):
                                self.rec["raw_byte_offset"].add((p[0], p[1], p[2]))
                            elif self.strip(ptr, casts=False).kind == K.CSTYLE_CAST_EXPR:
                                self.rec["raw_cast_offset"].add((p[0], p[1], p[2]))
                    break
            # T *p = voidExpr / p = voidExpr: result is the left pointer; an implicit void* conversion on the right
            if self.record_ptr_name(ls.type) and self.pointee_kind(self.inner_type(rhs)[0]) == T.VOID \
                    and self.record_ptr_name(self.inner_type(rhs)[0]) is None and not self.is_int(rs.type):
                self.note_untyped(self.inner_type(rhs)[1], self.record_ptr_name(ls.type), fn, "assign")
            return
        if not (lit_l or lit_r or nam_l or nam_r):
            return
        if (lit_l and lit_r) or (nam_l and nam_r):
            return
        lit, other = (lhs, rhs) if (lit_l or nam_l) else (rhs, lhs)
        op = self.tok_op(c, lhs, rhs)
        if op in ("==", "!="):
            ctx = "cmp"
        elif op in ("<", ">", "<=", ">="):
            ctx = "ord"
        elif op in ("&", "|", "^"):
            ctx = "mask"
        else:
            return
        self.literal_site(ctx, lit, other, fn, enum_hint=self.tkind(self.strip(other).type) == T.ENUM)

    def compound(self, c, fn):
        K = self.K
        ch = self.kids(c)
        if len(ch) != 2:
            return
        lhs, rhs = ch
        op = self.tok_op(c, lhs, rhs)
        if op in ("|=", "&=", "^="):
            self.literal_site("mask", rhs, lhs, fn)
        elif op in ("+=", "-=") and self.is_ptr(lhs.type) and self.byteish_ptr(lhs.type):
            v = self.int_value(rhs)
            if v is not None and not v[1] and abs(v[0]) > 1:
                p = self.pos(c)
                if p is not None:
                    self.rec["raw_byte_offset"].add((p[0], p[1], p[2]))

    def subscript(self, c, fn):
        K = self.K
        ch = self.kids(c)
        if len(ch) != 2:
            return
        base, idx = self.strip(ch[0]), ch[1]
        v = self.int_value(idx)
        if v is None or v[1] or v[0] == 0:
            return
        if base.kind == K.CSTYLE_CAST_EXPR and self.byteish_ptr(base.type):
            inner = self.strip(self.kids(base)[-1]) if self.kids(base) else None
            if inner is not None and self.is_ptr(inner.type) and not self.byteish_ptr(inner.type):
                p = self.pos(c)
                if p is not None:
                    self.rec["raw_byte_index"].add((p[0], p[1], p[2]))

    def switch(self, c, fn):
        K, T = self.K, self.T
        ch = self.kids(c)
        if len(ch) < 2:
            return
        cond = ch[0]
        key = self.ekey(cond, fn)
        if key is None:
            return
        enum = self.tkind(self.strip(cond).type) == T.ENUM
        stack = [ch[1]]
        while stack:
            n = stack.pop()
            for x in self.kids(n):
                if x.kind == K.SWITCH_STMT:
                    continue
                if x.kind == K.CASE_STMT:
                    cc = self.kids(x)
                    if cc:
                        self.literal_site("case", cc[0], key, fn, enum_hint=enum)
                stack.append(x)

    def call(self, c, fn):
        K, T = self.K, self.T
        ref = c.referenced
        if ref is None or ref.kind != K.FUNCTION_DECL:
            return
        ch0 = self.kids(c)
        if ch0:
            cp = self.pos(self.strip(ch0[0]))
            if cp is not None:
                self._callees.add(cp)
        args = list(c.get_arguments())
        params = [x for x in self.kids(ref) if x.kind == K.PARM_DECL]
        cname = ref.spelling
        no_magic = cname in NO_MAGIC_CALLEES
        for i, a in enumerate(args):
            pt = params[i].type if i < len(params) else None
            if pt is None:
                continue
            if self.is_int(pt) and not no_magic:
                self.literal_site("arg", a, "A:%s:%d" % (cname, i), fn, enum_hint=self.tkind(pt) == T.ENUM)
            elif self.pointee_kind(pt) == T.VOID and self.record_ptr_name(pt) is None:
                it, ie = self.inner_type(a)
                if ie.kind != K.CSTYLE_CAST_EXPR:
                    rn = self.record_ptr_name(it)
                    p = self.pos(a)
                    if rn and p is not None:
                        self.rec["voidparam_pass"].add((p[0], p[1], p[2], cname, i, rn))


_LINES_CACHE = {}
#: callees whose integer arguments are sizes, line numbers or counts, not ids/states/flags
NO_MAGIC_CALLEES = frozenset(("K_Assert", "memcpy", "memset", "memcmp", "memmove", "strncpy", "strncmp", "strncat", "calloc",
                              "malloc", "RwMalloc", "RwCalloc", "printf", "sprintf", "snprintf", "H_Printf", "H_Assert"))
SDK_NAME = re.compile(r"^(?:Rw|Rp|Rt|sce|Sif|ADXT|ADX|MWSF|SFD|sfadxt|sjd_|Cri|CRI|ACSSND_|adxb_|adxf_|adxpd|AIXP_|cvFs|SJMEM_|SJRBF_|"
                      r"SJRMT_|SJ_|SVM_|MPV_|SFHDS_|SFMPS_|SFNM_|SFTIM_|SFTST_|sfply_|ps2rna|DTR_|UVAnim|SF[A-Z]+_|ACSS|adxs|"
                      r"SJUNI_|SJX_|MPVLIB_|LSC_|lsc_|MWSST_|mwsst_|sf[a-z]+_|dvCi|dtx_|DTX_|adxt_|htCi|MPS_|MPSLIB_|mpvhdec_|"
                      r"UTY_|MWSTM_|mwsfd_|mwPly|pl2enc_|svm_|SUD_|sif_|RFU|iop_|IOP|__|_[a-z])|"
                      r"^(?:str\w+|mem\w+|printf|sprintf|sqrt\w*|sinf?|cosf?|tanf?|atan2?f?|acosf?|asinf?|powf?|expf?|logf?|fabsf?|"
                      r"floorf?|ceilf?|fmodf?|malloc|calloc|realloc|free|abs|labs|rand|srand|qsort|bsearch|atoi|atof)$")


_TEXT = {}


def _file_lines(rel):
    got = _TEXT.get(rel)
    if got is None:
        try:
            got = (REPO / rel).read_text(encoding="latin-1").splitlines()
        except OSError:
            got = []
        _TEXT[rel] = got
    return got


def _strip_strings(s):
    return re.sub(r'"(?:[^"\\]|\\.)*"|\'(?:[^\'\\]|\\.)*\'', '""', s)


def _has_comment(line):
    return "//" in _strip_strings(line) or "/*" in _strip_strings(line)


def _documented(_cache, rel, a, b):
    """1 when the function (lines a..b) has a comment inside it or in the comment block directly above its marker."""
    lines = _file_lines(rel)
    for n in range(a, min(b, len(lines)) + 1):
        ln = lines[n - 1]
        if MARKER.match(ln) or PV.TAG_LOOSE.match(ln):
            continue
        if _has_comment(ln):
            return 1
    n = a - 1
    while n >= 1:
        ln = lines[n - 1].strip()
        if not ln:
            break
        if MARKER.match(ln) or PV.TAG_LOOSE.match(ln):       # the marker and a `// Provisional name:` tag say nothing about the function
            n -= 1
            continue
        if ln.startswith(("//", "/*", "*", "*/")) or ln.endswith("*/"):
            return 1
        break
    return 0


def worker(job):
    path, arm, owned, vendor = job
    w = Walker(path, arm, _LINES_CACHE, vendor)
    t = time.time()
    res = w.run(set(owned))
    res["_time"] = round(time.time() - t, 2)
    return path, arm, res


def first_party_units():
    out = []
    for u in SU.unit_sources():
        r = SU.rel(u)
        if not is_vendor_src(r):
            out.append(u)
    return out


def header_includes(path, vendor=False):
    """First-party (or, for the vendor census, vendor) headers a unit includes (cheap: libclang's inclusion list)."""
    import clang.cindex as ci
    idx = ci.Index.create()
    args = BASE_ARGS + ["-I" + str(REPO / "include"), "-I" + str(REPO / "src")]
    tu = idx.parse(path, args=args, options=ci.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES)
    out = set()
    root = str(REPO).replace("\\", "/")
    for inc in tu.get_includes():
        p = os.path.abspath(inc.include.name).replace("\\", "/")
        if p.startswith(root + "/include/"):
            r = p[len(root) + 1:]
            if is_vendor_inc(r) == vendor:
                out.add(r)
    return sorted(out)


def _inc_job(job):
    path, vendor = job
    return str(path), header_includes(str(path), vendor)


def vendor_units():
    return [u for u in SU.unit_sources() if is_vendor_src(SU.rel(u))]


def extract(jobs_n=4, only="", progress=True, vendor=False):
    """-> merged raw {category: set(tuples)} over every first-party unit (both arms), or over the vendor units (one arm)."""
    _need_clang()
    units = [u for u in (vendor_units() if vendor else first_party_units()) if only in SU.rel(u)]
    t0 = time.time()
    with mp.Pool(jobs_n) as pool:
        incs = dict(pool.imap_unordered(_inc_job, [(u, vendor) for u in units], chunksize=4))
        owner = {}
        for u in sorted(incs, key=lambda p: SU.rel(Path(p))):
            for h in incs[u]:
                owner.setdefault(h, u)
        jobs = []
        for u in sorted(incs):
            owned = sorted(h for h, o in owner.items() if o == u)
            for arm in ((False,) if vendor else (False, True)):
                jobs.append((u, arm, owned, vendor))
        merged = {c: set() for c in CATS_SITE}
        errors = []
        n = 0
        for path, arm, res in pool.imap_unordered(worker, jobs, chunksize=2):
            n += 1
            if "error" in res:
                errors.append((path, res["error"]))
                continue
            for k, v in res.items():
                if k in merged:
                    merged[k].update(tuple(x) for x in v)
            if progress and n % 50 == 0:
                print("  walked %d/%d (%.0fs)" % (n, len(jobs), time.time() - t0), file=sys.stderr, flush=True)
    return merged, errors, len(units)


# ---------------------------------------------------------------------------------------------- aggregation
CATEGORIES = [
    # key, group, label, ratcheted?, effort weight class (see PLAN)
    ("fn_placeholder", "names", "function definitions named FUN_/func_", True),
    ("fn_provisional", "names", "function definitions with a provisional name (registry class `provisional`; may rise only by converting placeholders)", True),
    ("fn_addr_named", "names", "functions named <module><address>", True),
    ("fn_ph_refs", "names", "references to placeholder functions", True),
    ("data_provisional", "names", "data objects with a provisional name (declaration sites; registry class `provisional`; may rise only by converting placeholders)", True),
    ("data_placeholder", "names", "placeholder data objects (declaration sites)", True),
    ("data_ph_refs", "names", "references to placeholder data", True),
    ("data_addr_named", "names", "data named <words><address>", True),
    ("type_addr_named", "names", "type names with an address suffix", True),
    ("field_provisional", "structs", "struct fields with a provisional name (config/field_sources.txt; may rise only by converting unk_/pad fields)", True),
    ("field_unk_touched", "structs", "unk_ fields code touches", True),
    ("field_unk_untouched", "structs", "unk_ fields never touched", True),
    ("field_pad_touched", "structs", "pad fields code reads", True),
    ("field_pad_untouched", "structs", "pad fields no code reads (legitimate)", False),
    ("field_unused_touched", "structs", "unusedXXXX fields code reads (a field called unused that is read)", True),
    ("field_unused_untouched", "structs", "unusedXXXX fields no code reads (resolved: written only or copied with the struct)", False),
    ("param_ph_def", "locals", "placeholder parameters (definitions)", True),
    ("local_ph_def", "locals", "placeholder locals (definitions)", True),
    ("param_ph_proto", "locals", "placeholder parameters (prototypes)", True),
    ("param_unnamed_proto", "locals", "unnamed prototype parameters", True),
    ("untyped_decl", "types", "void*/integer declarations viewed as struct pointers", True),
    ("untyped_callback_param", "types", "void* payload parameters of callbacks (idiomatic C: informational)", False),
    ("magic_key", "numbers", "magic number keys (expression/parameter with >= 3 literal sites)", True),
    ("magic_site", "numbers", "magic number sites", True),
    (PE.USES, "numbers", "uses of provisional constants (identifier tokens)", True),
    (PE.DEFS, "numbers", "provisional constant definitions (enumerators and macros)", True),
    ("magic_accepted_key", "numbers", "magic keys accepted as numeric (config/magic_accepted.txt; informational)", False),
    ("magic_accepted_site", "numbers", "magic number sites of accepted keys (informational)", False),
    ("raw_byte_offset", "offsets", "byte-pointer literal offsets", True),
    ("raw_cast_offset", "offsets", "cast-result literal offsets", True),
    ("raw_int_sum_cast", "offsets", "(T *)(int + literal)", True),
    ("raw_byte_index", "offsets", "byte-cast literal subscripts", True),
    ("raw_literal_ptr", "offsets", "literal addresses cast to pointers", True),
    ("fn_nocomment", "docs", "functions >= %d lines with no comment" % MIN_FN_LINES, True),
    ("unit_findings", "units", "name_truth unit/outlier findings", True),
    ("grandfathered", "units", "plausibility grandfathered functions", True),
    ("prov_inferred_weak", "provenance", "inferred names with a non-evidence reason", True),
    ("prov_upstream_unreviewed", "provenance", "upstream-map names not reviewed", True),
    ("prov_known_wrong", "provenance", "names a review judged wrong or partly wrong (config/name_reviewed.txt)", True),
]
CAT_KEYS = [c[0] for c in CATEGORIES]
#: the read-only and initialised data of the retail image (tools/retail_evidence.py ROSTR): where the game's tables live
RODATA = (0x005A0000, 0x008AC000)
CAT_INFO = {c[0]: c for c in CATEGORIES}
GOOD_KEYS = ("fn_total", "fn_named", "fn_documented", "fields_total", "fields_named", "named_sites", "data_named",
             "switch_enum_sites")

#: effort domains (first match wins), in the order a modder needs them
DOMAINS = [
    ("battle", re.compile(r"^(?:src/Battle/|include/Battle/|src/Main/Battle/(?:Cmd|Panel|Result)/|include/Main/Battle/(?:Cmd|Panel|Result)/|src/Kosaka/k_battle)")),
    ("persona-skill-item-data", re.compile(r"^(?:src/Main/Battle/Data/|include/Main/Battle/Data/|src/Main/g_data|include/Main/g_data|src/Event/Fcl/|include/Event/Fcl/)")),
    ("calendar-social", re.compile(r"^(?:src/datCalendar|include/datCalendar|src/comu|include/comu|src/Main/Social/|include/Main/Social/|src/Script/scrComu|src/Main/admini|include/Main/admini)")),
    ("field-event-script", re.compile(r"^(?:src/Event/|include/Event/|src/Script/|include/Script/|src/Kosaka/|include/Kosaka/|src/Scene/|include/Scene/|src/Yajima/|include/Yajima/|src/Main/Game/)")),
    ("ui-menu", re.compile(r"^(?:src/Camp/|include/Camp/|src/Main/OpEd/|include/Main/OpEd/|src/itf|include/itf|src/fr|include/fr|src/_fr|src/h_cursor|src/h_cutin|src/h_dbprt|src/h_fade|include/h_cursor|include/h_cutin|include/h_dbprt|include/h_fade|src/nm|include/nm)")),
    ("engine", re.compile(r"^")),
]


def domain_of(entity: str) -> str:
    for name, rx in DOMAINS:
        if rx.match(entity):
            return name
    return "engine"


def area_of(entity: str) -> str:
    parts = entity.split("/")
    d = parts[1:-1]
    if not d:
        return "(top)"
    return "/".join(d[:3])


def entity_of(rel: str) -> str:
    """The row a site belongs to: the unit (a part rolls into its unit) or the header itself."""
    if rel.startswith("src/"):
        return SU.rel(SU.unit_of(REPO / rel))
    return rel


#: a magic key as the census spells it (`F:Struct.field`, `G:name`, `L:function:local`, `C:callee`, `A:callee:position`, a trailing `[]` for an
#: element); in the accepted list a `*` stands for any run of key characters (`A:bpTexGetFrame:*`, `F:BcmPanel.*`)
ACCEPTED_KEY = re.compile(r"^(?:F:[\w*]+(?:::\(anonymous:(?:[\w*]+/)*[\w*]+\))?\.[\w*]+|G:[\w*]+|L:[\w*]+:[\w*]+|C:[\w*]+|A:[\w*]+:(?:\d+|\*))(?:\[\])?$")


def read_magic_accepted(path=None):
    """config/magic_accepted.txt -> ({key pattern: (reason, reviewer)}, [problems]).

    One entry per line, `KEY | reason | reviewer` (the three fields separated by ` | ` or by tabs; `#` starts a comment line): the owner's decision
    that a magic key is numeric on purpose. KEY is a census key (see the `magic` records of `--raw`: `F:Struct.field`, `A:callee:position`,
    `L:function:local`, `G:name`, `C:callee`; `*` globs). The reason must say why a name would add nothing (>= 8 characters), the reviewer who
    decided. A malformed or duplicate line is a problem: `--gate` fails on it, the line itself is ignored."""
    f = Path(path) if path else REPO / MAGIC_ACCEPTED
    out, problems = {}, []
    if not f.is_file():
        return out, problems
    for n, line in enumerate(f.read_text(encoding="utf-8").splitlines(), 1):
        s = line.strip()
        if not s or s.startswith("#"):
            continue
        parts = [x.strip() for x in (s.split("\t") if "\t" in s else s.split(" | "))]
        where = "%s:%d" % (f.name, n)
        if len(parts) != 3:
            problems.append("%s: want `KEY | reason | reviewer`, got %d field(s)" % (where, len(parts)))
            continue
        key, reason, reviewer = parts
        if not ACCEPTED_KEY.match(key):
            problems.append("%s: `%s` is not a census key (F:Struct.field, A:callee:N, L:function:local, G:name, C:callee)" % (where, key))
        elif len(reason) < 8:
            problems.append("%s: %s: the reason must say why the number needs no name (>= 8 characters)" % (where, key))
        elif len(reviewer) < 2:
            problems.append("%s: %s: no reviewer" % (where, key))
        elif key in out:
            problems.append("%s: %s is listed twice" % (where, key))
        else:
            out[key] = (reason, reviewer)
    return out, problems


def accepted_match(key, accepted):
    """The accepted-list pattern that covers the census key `key` (an exact line first, then a `*` glob), or None."""
    if key in accepted:
        return key
    for pat in accepted:
        if "*" in pat and re.fullmatch(".*".join(re.escape(x) for x in pat.split("*")), key):
            return pat
    return None


def read_sources():
    out = []
    if not SOURCES.is_file():
        return out
    for line in SOURCES.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        p = line.split(None, 3)
        p += [""] * (4 - len(p))
        name, addr, source, ev = p
        out.append((name, addr, "upstream-map" if source == "retail-symbol" else source, ev))
    return out


def read_reviewed():
    """config/name_reviewed.txt -> {name: verdict}; only a `right` verdict takes a name off the unreviewed count."""
    out = {}
    if REVIEWED.is_file():
        for line in REVIEWED.read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if line and not line.startswith("#"):
                p = line.split()
                if len(p) >= 3:
                    out[p[0]] = p[2]
    return out


def weak_reason(evidence: str) -> bool:
    text = re.sub(r"^inferred:\s*", "", (evidence or "").strip(), flags=re.I).strip()
    return (not text) or len(text) < 8 or bool(FORWARD_REASON.match((evidence or "").strip())) or "no function-level reason" in text


def aggregate(raw, units_n, owners=None, owner_rule="anchor", enums=None):
    """raw -> {"rows": {entity: {cat: n}}, "totals": {cat: n}, "tree": {...stats...}, "identities": {...}}.

    `owners`: {identity: entity} persisted magic-key owners (None: read config/readability_identities.txt; {} none). `owner_rule` "anchor" is the shared
    rule of tools/magic_owner.py (a key belongs to the file that declares / defines it); "first-site" is the OLD rule (the first sorted file that
    writes it), kept only to recompute the old baseline for the migration proof (`--migrate-owners`).

    Record spellings are repo-relative whatever host made the census (`portable_raw`; a no-op on a census made by this tool), so a key never carries a path."""
    raw = portable_raw(dict(raw))
    rows = collections.defaultdict(lambda: collections.Counter())
    sites = collections.defaultdict(list)          # cat -> [(file, line, text)]
    tree = collections.Counter()
    entity_cache = {}

    def ent(rel):
        e = entity_cache.get(rel)
        if e is None:
            e = entity_cache[rel] = entity_of(rel)
        return e

    def add(cat, rel, n=1, detail=""):
        rows[ent(rel)][cat] += n
        if detail != "":
            sites[cat].append((rel, detail))

    # per-object identities of the converting categories (tools/magic_owner.py): what each object IS now, for the old -> new transitions of the ratchet
    resolver = MO.Resolver(read_sources())
    objects = {c: {} for c in MO.OBJECT_CATEGORIES}

    def track(cat, ident, rel):
        e = objects[cat].setdefault(ident, [ent(rel), 0])
        e[1] += 1

    # functions
    fn_names = {}
    prov_names = {n for n, _a, source, _e in read_sources() if source == PV.CLASS}
    for rel, line, col, name, a, b, doc in sorted(raw["fn_def"]):
        fn_names.setdefault(name, (rel, line))
        rows[ent(rel)]["fn_total"] += 1
        if is_placeholder(name):
            add("fn_placeholder", rel, 1, "%d %s" % (line, name))
            track("fn_placeholder", resolver.fn(name), rel)
        elif is_addr_named(name):
            add("fn_addr_named", rel, 1, "%d %s" % (line, name))
            track("fn_addr_named", resolver.fn(name), rel)
        else:
            rows[ent(rel)]["fn_named"] += 1
            if name in prov_names:
                # a real name the project is not sure of: counted apart (a subset of fn_named), never as a placeholder
                add("fn_provisional", rel, 1, "%d %s" % (line, name))
                track("fn_provisional", resolver.fn(name), rel)
        if doc:
            rows[ent(rel)]["fn_documented"] += 1
        if b - a + 1 >= MIN_FN_LINES and not doc:
            add("fn_nocomment", rel, 1, "%d %s (%d lines)" % (line, name, b - a + 1))
        if b - a + 1 >= MIN_FN_LINES:
            rows[ent(rel)]["fn_long"] += 1
    for n in (10, 25, 50, 100):
        tree["long_%d" % n] = sum(1 for r in raw["fn_def"] if r[5] - r[4] + 1 >= n)
        tree["nocomment_%d" % n] = sum(1 for r in raw["fn_def"] if r[5] - r[4] + 1 >= n and not r[6])
    for rel, line, col, name in sorted(raw["fn_ph_ref"]):
        add("fn_ph_refs", rel, 1)
    # placeholder functions that are declared, never defined in first-party code (retail asm, INCLUDE_ASM): the same debt
    tree["fn_ph_distinct_decl"] = len({n for _r, _l, _c, n in raw["fn_decl"] if is_placeholder(n)})
    # data
    seen_data = set()
    data_names = collections.Counter()
    for rel, line, col, name, how in sorted(raw["data_decl"]):
        if is_placeholder(name):
            add("data_placeholder", rel, 1, "%d %s" % (line, name))
            seen_data.add(name)
            track("data_placeholder", resolver.data(name), rel)
        elif is_addr_named(name):
            add("data_addr_named", rel, 1, "%d %s" % (line, name))
            track("data_addr_named", resolver.data(name), rel)
        else:
            rows[ent(rel)]["data_named"] += 1
            if name in prov_names:
                add("data_provisional", rel, 1, "%d %s" % (line, name))
                track("data_provisional", resolver.data(name), rel)
    tree["data_ph_distinct"] = len(seen_data)
    for rel, line, col, name in sorted(raw["data_ph_ref"]):
        add("data_ph_refs", rel, 1)
    tab = {}
    for rel, line, col, name, addr, size in sorted(raw["data_table"]):
        tab.setdefault(addr, (rel, name, size))
        rows[ent(rel)]["tables"] += 1
        rows[ent(rel)]["table_bytes"] += size
    tree["tables"] = len(tab)
    tree["table_bytes"] = sum(v[2] for v in tab.values())
    tree["table_bytes_rodata"] = sum(v[2] for a, v in tab.items() if RODATA[0] <= a < RODATA[1])
    # types
    seen_t = {}
    for rel, line, col, name in sorted(raw["type_name"]):
        if is_addr_named(name) or is_placeholder(name):
            if name not in seen_t:
                seen_t[name] = rel
                add("type_addr_named", rel, 1, "%d %s" % (line, name))
    # fields
    prov_fields = prov_field_keys()
    touched = {(r, l, c, o, n) for r, l, c, o, n in raw["field_touch"]}
    # padding and `unusedXXXX` are only wrong when some code READS the member; a write-only field (and a whole-struct copy, which is no member
    # reference at all) is resolved. A raw file saved before `field_read` existed falls back to any touch.
    reads = {(r, l, c, o, n) for r, l, c, o, n in raw["field_read"]} if raw.get("field_read") is not None else touched
    unk_bytes = collections.Counter()
    field_off = {(r, l, c, o, n): off for r, l, c, o, n, off in raw.get("field_offset", ())}

    def field_ident(rel, line, col, owner, name):
        off = field_off.get((rel, line, col, owner, name), -1)
        return "field:%s+0x%x" % (owner, off) if off >= 0 else "field:%s.%s" % (owner, name)

    for rel, line, col, owner, name, size in sorted(raw["field"]):
        rows[ent(rel)]["fields_total"] += 1
        if FIELD_UNK.match(name):
            kind = "field_unk_touched" if (rel, line, col, owner, name) in touched else "field_unk_untouched"
            add(kind, rel, 1, "%d %s.%s (%d bytes)" % (line, owner, name, size))
            track(kind, field_ident(rel, line, col, owner, name), rel)
            unk_bytes[kind] += size
            rows[ent(rel)]["bytes_" + kind] += size
        elif FIELD_UNUSED.match(name):
            kind = "field_unused_touched" if (rel, line, col, owner, name) in reads else "field_unused_untouched"
            add(kind, rel, 1, "%d %s.%s (%d bytes)" % (line, owner, name, size))
            rows[ent(rel)]["bytes_" + kind] += size
        elif FIELD_PAD.match(name):
            kind = "field_pad_touched" if (rel, line, col, owner, name) in reads else "field_pad_untouched"
            add(kind, rel, 1, "%d %s.%s (%d bytes)" % (line, owner, name, size))
            if kind == "field_pad_touched":
                track(kind, field_ident(rel, line, col, owner, name), rel)
            rows[ent(rel)]["bytes_" + kind] += size
        else:
            rows[ent(rel)]["fields_named"] += 1
            if (owner, name) in prov_fields:
                add("field_provisional", rel, 1, "%d %s.%s" % (line, owner, name))
                track("field_provisional", field_ident(rel, line, col, owner, name), rel)
    bad_offsets = []
    for rel, line, col, owner, name, off in sorted(raw.get("field_offset", ())):
        want = prov_fields.get((owner, name))
        if want is not None and off >= 0 and off != want:
            bad_offsets.append("%s:%d %s.%s: config/field_sources.txt says 0x%x, the compiler says 0x%x" % (rel, line, owner, name, want, off))
    tree["field_offset_problems"] = bad_offsets
    for k, v in unk_bytes.items():
        tree["bytes_" + k] = v
    per_struct = collections.defaultdict(lambda: [0, 0, 0, 0, ""])   # owner -> touched, untouched, fields, untouched bytes, file
    for rel, line, col, owner, name, size in sorted(raw["field"]):
        e = per_struct[owner]
        e[2] += 1
        e[4] = e[4] or rel
        if FIELD_UNK.match(name):
            if (rel, line, col, owner, name) in touched:
                e[0] += 1
            else:
                e[1] += 1
                e[3] += size
    tree["structs"] = sorted(([o] + v for o, v in per_struct.items() if v[0] or v[1]),
                             key=lambda r: (-r[1], -r[2], r[0]))[:40]
    # parameters / locals
    for cat, key in (("param_ph_def", "param_ph_def"), ("local_ph_def", "local_ph_def"), ("param_ph_proto", "param_ph_proto"),
                     ("param_unnamed_proto", "param_unnamed_proto")):
        for rec in sorted(raw[key]):
            add(cat, rec[0], 1, "%d %s" % (rec[1], rec[3]))
    # untyped declarations: distinct declaration -> use sites
    decls = collections.defaultdict(lambda: {"views": set(), "targets": collections.Counter(), "decl": "", "type": ""})
    for rel, line, col, key, decl, dtype, target, how in sorted(raw["untyped_view"]):
        if key.startswith("expr:"):
            continue
        d = decls[key]
        d["views"].add((rel, line))
        d["targets"][target] += 1
        d["decl"] = d["decl"] or decl
        d["type"] = d["type"] or dtype
    # void* PARAMETERS every caller passes one struct to
    passes = collections.defaultdict(lambda: collections.Counter())
    for rel, line, col, cname, i, rn in sorted(raw["voidparam_pass"]):
        passes[(cname, i)][rn] += 1
    fn_param_decl = {}
    for (cname, i), cnt in passes.items():
        if len(cnt) == 1 and sum(cnt.values()) >= 2 and cname in fn_names:
            rel, line = fn_names[cname]
            fn_param_decl["P*:%s:%d" % (cname, i)] = (rel, line, next(iter(cnt)), sum(cnt.values()))
    views = 0
    addr_taken = {r[0] for r in raw["fn_addr"]}
    for key, d in sorted(decls.items()):
        if not d["decl"]:
            continue
        drel = d["decl"].rsplit(":", 1)[0]
        text = "%s %s viewed as %s (%d sites)" % (key, d["type"], "/".join(sorted(d["targets"])), len(d["views"]))
        if key.startswith("P:") and key.split(":")[1] in addr_taken:
            # the payload parameter of a function used as a callback / table slot: its signature is the callback type's
            add("untyped_callback_param", drel, 1, text)
        else:
            add("untyped_decl", drel, 1, text)
        views += len(d["views"])
    for key, (rel, line, rn, n) in sorted(fn_param_decl.items()):
        add("untyped_decl", rel, 1, "%d %s: void* parameter, every caller passes %s* (%d calls)" % (line, key, rn, n))
    tree["untyped_views"] = views
    # magic numbers
    by_key = collections.defaultdict(lambda: {"magic": [], "named": 0, "enum": False})
    for rel, line, col, key, ctx, val, enum in sorted(raw["magic"]):
        g = by_key[key]
        g["magic"].append((rel, line, ctx, val))
        g["enum"] = g["enum"] or bool(enum)
    named_total = 0
    for rel, line, col, key, ctx, how in sorted(raw["named"]):
        by_key[key]["named"] += 1
        named_total += 1
        rows[ent(rel)]["named_sites"] += 1
    keys_flagged = 0
    peer = 0
    flagged = {}
    accepted, _accepted_problems = read_magic_accepted()
    accepted_seen = set()
    accepted_first = {}
    for key, g in sorted(by_key.items()):
        loc_key = key.startswith("L:")
        if len(g["magic"]) < 3:
            continue
        pat = accepted_match(key, accepted) if accepted else None
        if pat is not None:
            # the owner accepted this key as numeric (config/magic_accepted.txt): informational, not a debt
            accepted_seen.add(pat)
            for rel, line, ctx, val in g["magic"]:
                add("magic_accepted_site", rel, 1, "%d %s %s %s" % (line, key, ctx, val))
                accepted_first.setdefault(key, rel)
            continue
        keys_flagged += 1
        flagged[key] = g
        for rel, line, ctx, val in g["magic"]:
            add("magic_site", rel, 1, "%d %s %s %s" % (line, key, ctx, val))
            if g["named"] or g["enum"]:
                rows[ent(rel)]["magic_with_name_peer"] += 1
                peer += 1
    # a key is owned by the file that declares / defines it (tools/magic_owner.py), persisted: never by which literal sites survive
    if owners is None:
        ids_file, _p = MO.read(REPO / MO.IDENTITIES)
        owners = MO.persisted_owners(ids_file)
    omap = MO.owner_map(raw, ent, owners, resolver, owner_rule, keys=set(flagged))
    magic_ids, drift = {}, []
    for key, o in sorted(omap.items()):
        rows[o["entity"]]["magic_key"] += 1
        sites["magic_key"].append((o["anchor"] or o["entity"], key))
        prev = magic_ids.get(o["identity"])       # two spellings of one callee / global (a rename in progress) are one identity: their sites add up
        magic_ids[o["identity"]] = (prev[0] if prev else o["entity"], o["sites"] + (prev[1] if prev else 0))
        if o["drift"]:
            drift.append((key, o["entity"], o["derived"]))
    tree["magic_owner_drift"] = drift
    for key, rel in sorted(accepted_first.items()):
        add("magic_accepted_key", rel, 1, key)
    tree["magic_accepted_stale"] = sorted(p for p in accepted if p not in accepted_seen)   # listed, but no key of >= 3 sites matches
    tree["magic_keys"] = keys_flagged
    tree["magic_with_name_peer"] = peer
    tree["named_sites"] = named_total
    # raw offsets
    for cat in ("raw_byte_offset", "raw_cast_offset", "raw_int_sum_cast", "raw_byte_index", "raw_literal_ptr"):
        for rel, line, col in sorted(raw[cat]):
            add(cat, rel, 1, "%d:%d" % (line, col))
    # names registry (provenance)
    src_rel = {}
    for name, (rel, line) in fn_names.items():
        src_rel[name] = rel
    data_rel = {}
    for rel, line, col, name, how in raw["data_decl"]:
        if how == "def" or name not in data_rel:
            data_rel[name] = rel
    reviewed = read_reviewed()
    classes = collections.Counter()
    weak_n = unrev_n = 0
    for name, addr, source, ev in read_sources():
        classes[source] += 1
        rel = src_rel.get(name) or data_rel.get(name)
        if source == "inferred" and weak_reason(ev):
            weak_n += 1
            if rel:
                add("prov_inferred_weak", rel, 1, "%s %s" % (name, addr))
            else:
                rows["(unattributed)"]["prov_inferred_weak"] += 1
        if reviewed.get(name) in ("wrong", "partly"):
            if rel:
                add("prov_known_wrong", rel, 1, "%s %s %s" % (name, addr, reviewed[name]))
                track("prov_known_wrong", resolver.fn(name) if name in fn_names else resolver.data(name), rel)
            else:
                rows["(unattributed)"]["prov_known_wrong"] += 1
        if source == "upstream-map" and reviewed.get(name) != "right":
            unrev_n += 1
            if rel:
                add("prov_upstream_unreviewed", rel, 1, "%s %s" % (name, addr))
            else:
                rows["(unattributed)"]["prov_upstream_unreviewed"] += 1
    tree["name_classes"] = dict(classes)
    entries, problems = enums if enums is not None else PE.scan(txn.Tree(REPO))
    tree["enum_problems"] = problems
    tree["provisional_decl_tags"] = sum(e.cls == PV.CLASS and bool(e.declaration) for e in entries.values())
    for cat, ident, (rel, line, col) in PE.objects(entries):
        add(cat, rel, 1, f"{line}:{col} {ident.split('#')[1]}")
        track(cat, ident, rel)
    rec_file = REPO / "config" / "symbols_recovered.txt"
    if rec_file.is_file():
        tree["recovered_data_symbols"] = sum(1 for ln in rec_file.read_text(encoding="utf-8", errors="replace").splitlines()
                                             if "type:data" in ln)
    tiers = collections.Counter()
    for name, addr, source, ev in read_sources():
        if source == "inferred":
            text = re.sub(r"^inferred:\s*", "", ev.strip(), flags=re.I)
            tiers["runtime-traced" if "runtime:" in text else "described from the code" if not weak_reason(ev) else "no real reason"] += 1
    tree["inferred_tiers"] = dict(tiers)
    # unit findings (name_truth baseline) and the plausibility grandfather list
    if TRUTH_BASELINE.is_file():
        for line in TRUTH_BASELINE.read_text(encoding="utf-8").splitlines():
            p = line.split()
            if len(p) >= 3 and p[0] in ("unit", "outlier") and not line.startswith("#"):
                rel = src_rel.get(p[1])
                if rel:
                    add("unit_findings", rel, 1, "%s %s %s" % (p[0], p[1], p[2]))
                else:
                    rows["(unattributed)"]["unit_findings"] += 1
    if GRANDFATHERED.is_file():
        for line in GRANDFATHERED.read_text(encoding="utf-8").splitlines():
            p = line.split()
            if len(p) >= 2 and not line.startswith("#") and re.fullmatch(r"[0-9A-Fa-f]{8}", p[0]):
                add("grandfathered", p[1].replace("\\", "/"), 1, "%s %s" % (p[0], p[1]))
    # lines of code per entity (non-blank), for densities
    for e in list(rows):
        if e.startswith("("):
            continue
        n = 0
        for f in (SU.unit_files(REPO / e) if e.startswith("src/") else [REPO / e]):
            try:
                n += sum(1 for ln in Path(f).read_text(encoding="latin-1").splitlines() if ln.strip())
            except OSError:
                pass
        rows[e]["lines"] = n
    totals = collections.Counter()
    for e, c in rows.items():
        for k, v in c.items():
            totals[k] += v
    # the ratcheted "distinct" figures the tree has beside the per-site ones
    identities = {"magic_key": magic_ids}
    for cat, objs in objects.items():
        if objs:
            identities[cat] = {i: (e[0], e[1]) for i, e in objs.items()}
    return {"rows": {e: dict(c) for e, c in rows.items()}, "totals": dict(totals), "tree": dict(tree),
            "sites": {k: v for k, v in sites.items()}, "units": units_n, "identities": identities}


# ---------------------------------------------------------------------------------------------- effort model
#: Estimated worker-MINUTES per site for each category (docs/readability.md "Effort model": every figure is derived from a rate
#: the lanes measured, docs/notes/recovery-inventory-40.md). Debt hours = sum(count * minutes) / 60; it is a ranking and planning
#: figure, not a gate.
WEIGHT_MIN = {
    "fn_placeholder": 5.0, "fn_provisional": 2.2, "fn_addr_named": 3.5, "fn_ph_refs": 0.05,
    "data_placeholder": 4.0, "data_provisional": 1.8, "data_ph_refs": 0.05, "data_addr_named": 2.5, "type_addr_named": 4.0,
    "field_provisional": 1.8, "field_unk_touched": 4.0, "field_unk_untouched": 1.5, "field_pad_touched": 2.0, "field_pad_untouched": 0.0, "field_unused_touched": 2.0, "field_unused_untouched": 0.0,
    "param_ph_def": 0.5, "local_ph_def": 0.5, "param_ph_proto": 0.3, "param_unnamed_proto": 0.3,
    "untyped_decl": 5.0, "untyped_callback_param": 0.0, "magic_key": 8.0, "magic_site": 0.15,
    "raw_byte_offset": 6.0, "raw_cast_offset": 6.0, "raw_int_sum_cast": 6.0, "raw_byte_index": 6.0, "raw_literal_ptr": 6.0,
    "fn_nocomment": 3.0, "unit_findings": 20.0, "grandfathered": 30.0,
    "prov_inferred_weak": 2.2, "prov_upstream_unreviewed": 2.2, "prov_known_wrong": 6.0,
}


def hours(counts: dict) -> float:
    return sum(counts.get(k, 0) * w for k, w in WEIGHT_MIN.items()) / 60.0


# ---------------------------------------------------------------------------------------------- baseline / gate
def snapshot(res):
    """The part of an aggregate the baseline stores: ratcheted categories per total / area / unit (non-zero entries)."""
    ratcheted = [k for k, _g, _l, r in CATEGORIES if r]
    totals = {k: res["totals"].get(k, 0) for k in ratcheted}
    areas = collections.defaultdict(lambda: collections.Counter())
    units = {}
    for e, c in res["rows"].items():
        if e.startswith("("):
            continue
        row = {k: c[k] for k in ratcheted if c.get(k)}
        if row:
            units[e] = row
        for k, v in row.items():
            areas[area_of(e)][k] += v
    return {"totals": totals, "areas": {a: dict(c) for a, c in sorted(areas.items())}, "units": dict(sorted(units.items()))}


def write_baseline(snap):
    meta = {"version": 1, "clang": CLANG_PIN, "min_fn_lines": MIN_FN_LINES,
            "note": "Readability ratchet (tools/readability.py --gate): a count may only fall; provisional counts may rise only by converting placeholders, unk_ fields or literals (docs/naming.md). `--update` lowers it, never raises it (a provisional count follows the unknowns it replaced)."}
    lines = ["{"]
    lines.append('  "version": %d,' % meta["version"])
    lines.append('  "clang": "%s",' % meta["clang"])
    lines.append('  "min_fn_lines": %d,' % meta["min_fn_lines"])
    lines.append('  "magic_key_owner_rule": "anchor",')       # the key's owner is the file that declares it (tools/magic_owner.py); a missing line = the old first-site rule
    lines.append('  "note": %s,' % json.dumps(meta["note"]))
    lines.append('  "totals": {')       # one key per line: lanes lowering different categories merge without a conflict
    items = sorted(snap["totals"].items())
    for i, (k, v) in enumerate(items):
        lines.append("    %s: %d%s" % (json.dumps(k), v, "," if i + 1 < len(items) else ""))
    lines.append("  },")
    lines.append('  "areas": {')
    items = list(snap["areas"].items())
    for i, (a, c) in enumerate(items):
        lines.append("    %s: %s%s" % (json.dumps(a), json.dumps(c, sort_keys=True), "," if i + 1 < len(items) else ""))
    lines.append("  },")
    lines.append('  "units": {')
    items = list(snap["units"].items())
    for i, (u, c) in enumerate(items):
        lines.append("    %s: %s%s" % (json.dumps(u), json.dumps(c, sort_keys=True), "," if i + 1 < len(items) else ""))
    lines.append("  }")
    lines.append("}")
    BASELINE.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="")


def read_baseline():
    if not BASELINE.is_file():
        return None
    return json.loads(BASELINE.read_text(encoding="utf-8"))


#: Ratcheted categories that may RISE, and only by converting other categories: {category: the categories it converts}.
#: A provisional name replaces a placeholder (`FUN_` / `func_`) or an address-named function (`bpRoot001ff350`) (docs/naming.md):
#: `fn_provisional` may not exceed its baseline plus the number of functions that left `fn_placeholder` and `fn_addr_named` (in the same
#: total, area or unit), and it falls when a name is promoted to HIGH. The same rule for the two other kinds of provisional name: a data object
#: replaces a `DAT_` / `D_` / gp placeholder or an address-named object (`data_provisional` <- `data_placeholder`, `data_addr_named`), a struct
#: field replaces an `unk_` or padding field (`field_provisional` <- `field_unk_touched`, `field_unk_untouched`, `field_pad_touched`).
CONVERTS = {"fn_provisional": ("fn_placeholder", "fn_addr_named"),
            "data_provisional": ("data_placeholder", "data_addr_named"),
            "field_provisional": ("field_unk_touched", "field_unk_untouched", "field_pad_touched")}


def _converted(key, base_row, snap_row):
    """{source category: how many left it since the baseline} of a converting category."""
    return {src: max(0, base_row.get(src, 0) - snap_row.get(src, 0)) for src in CONVERTS.get(key, ())}


def _cap(key, base_row, snap_row):
    """The highest count `key` may have in a row (total / area / unit): its baseline, plus, for a converting category, the placeholders
    and address-named functions this row lost since the baseline."""
    return base_row.get(key, 0) + sum(_converted(key, base_row, snap_row).values())


def _rise_text(key, v, base_row, snap_row):
    if key not in CONVERTS:
        return "%d > baseline %d" % (v, base_row.get(key, 0))
    conv = _converted(key, base_row, snap_row)
    return "%d > baseline %d + %d converted (%s; a provisional name may only replace a placeholder, an address-named name or an unk_/pad field)" % (
        v, base_row.get(key, 0), sum(conv.values()), " + ".join("%d %s" % (n, src) for src, n in conv.items()))


def enum_caps(base, ids, base_ids, credits):
    """Give each proven literal conversion to its own unit, area and total only."""
    if not credits:
        return base
    caps = {"totals": dict(base["totals"]), "areas": {a: dict(c) for a, c in base["areas"].items()},
            "units": {u: dict(c) for u, c in base["units"].items()}}
    for cat, ident, unit, extra in PE.rises(ids, base_ids):
        n = min(extra, credits.get(ident, 0))
        for row in (caps["totals"], caps["areas"].setdefault(area_of(unit), {}), caps["units"].setdefault(unit, {})):
            row[cat] = row.get(cat, 0) + n
    return caps


def compare_ids(cur, base, enum_credits=None):
    """The identity half of the ratchet (tools/magic_owner.py). -> (failures, warnings).

    * a magic key (identity = callee / function by guest address, struct + field, global) that is NOT in the baseline is new debt, and so is a key that
      gained sites, whatever fell under another key or in another area: a total or an area count can be paid for by a different key's fall, the identity
      cannot (`A:datScriptRunFormula:0` losing its `14` in btlSupport.c does not become a new key of datCalc.c: it never moves);
    * a provisional object (function, data object, struct field) beyond its own baseline count needs a transition of the SAME object in the SAME area
      (placeholder / address-named / unk_ / pad_ left, or a known-wrong verdict at its address retired): no credit is borrowed from another object."""
    fails, warns = [], []
    cm, bm = cur.get("magic_key", {}), base.get("magic_key", {})
    vanished = {i: v for i, v in bm.items() if i not in cm}
    for ident, (entity, n) in sorted(cm.items()):
        if ident not in bm:
            hints = [i for i, v in sorted(vanished.items()) if v[1] == n and v[0] == entity]
            fails.append("magic key %s (%s): not in the baseline, %d site(s): new debt%s" % (
                ident, entity, n, " (a rename of %s? `readability.py --rekey OLD=NEW`)" % hints[0] if hints else ""))
        elif n > bm[ident][1]:
            fails.append("magic key %s (%s): %d sites > baseline %d" % (ident, entity, n, bm[ident][1]))
    for cat, ident, entity, extra in PE.rises(cur, base):
        missing = extra - (enum_credits or {}).get(ident, 0)
        if missing > 0:
            fails.append(f"{cat} {ident} ({entity}): +{missing} without a literal conversion to this constant (check --enum-base)")
    unbacked, _spent = MO.object_credits(cur, base, area_of)
    for cat, lst in sorted(unbacked.items()):
        for ident, entity, n, why in lst:
            fails.append("%s %s (%s): +%d with no transition of this object (%s)" % (cat, ident, entity, n, why))
    return fails, warns


def compare(snap, base, ids=None, base_ids=None, enum_credits=None):
    """-> (failures, warnings, improvements): lists of text lines.

    A count may only fall, except a CONVERTS category (`fn_provisional`, `data_provisional`, `field_provisional`), which may rise by as many as its source categories fell.
    With `ids` and `base_ids` (the identities of the census and of config/readability_identities.txt) the per-object checks of compare_ids are added."""
    fails, warns, better = [], [], []
    for k, v in sorted(snap["totals"].items()):
        b = base["totals"].get(k, 0)
        if v > _cap(k, base["totals"], snap["totals"]):
            fails.append("total %s: %s" % (k, _rise_text(k, v, base["totals"], snap["totals"])))
        elif v < b:
            better.append("total %s: %d < baseline %d (run --update)" % (k, v, b))
    for a, c in sorted(snap["areas"].items()):
        ba = base["areas"].get(a, {})
        for k, v in sorted(c.items()):
            if v > _cap(k, ba, c):
                fails.append("area %s %s: %s" % (a, k, _rise_text(k, v, ba, c)))
    for u, c in sorted(snap["units"].items()):
        bu = base["units"].get(u, {})
        for k, v in sorted(c.items()):
            if v > _cap(k, bu, c):
                warns.append("unit %s %s: %s" % (u, k, _rise_text(k, v, bu, c)))
    if ids is not None and base_ids is not None:
        f2, w2 = compare_ids(ids, base_ids, enum_credits)
        fails += f2
        warns += w2
    return fails, warns, better


def _lower_rows(base_rows, snap_rows):
    """Every row of the baseline lowered to the snapshot's counts (never raised, never extended), except a CONVERTS category, which
    follows the snapshot up to its cap (so the placeholders a lane converted carry their provisional names into the baseline)."""
    out = {}
    for name in sorted(set(base_rows) | set(snap_rows)):
        b, s = base_rows.get(name, {}), snap_rows.get(name, {})
        row = {}
        for k in sorted(set(b) | set(s)):
            if k in CONVERTS:
                v = min(s.get(k, 0), _cap(k, b, s))
            elif k in b:
                v = min(b[k], s.get(k, 0))
            else:
                continue
            if v:
                row[k] = v
        if row:
            out[name] = row
    return out


def adopted(snap, base, keys):
    """The baseline with the NEW ratcheted categories `keys` added at their current counts (total, areas, units): the way a category that did
    not exist when the baseline was written (`field_unused_touched`) enters it. A key the baseline already has is refused (raises
    ValueError): `--update` is the only way a count in the baseline changes."""
    out = {"totals": dict(base["totals"]), "areas": {a: dict(c) for a, c in base["areas"].items()},
           "units": {u: dict(c) for u, c in base["units"].items()}}
    ratcheted = {k for k, _g, _l, r in CATEGORIES if r}
    for k in keys:
        if k not in ratcheted:
            raise ValueError("%s is not a ratcheted category" % k)
        if k in base["totals"]:
            raise ValueError("%s is already in the baseline (--update lowers it)" % k)
        out["totals"][k] = snap["totals"].get(k, 0)
        for a, c in snap["areas"].items():
            if c.get(k):
                out["areas"].setdefault(a, {})[k] = c[k]
        for u, c in snap["units"].items():
            if c.get(k):
                out["units"].setdefault(u, {})[k] = c[k]
    out["totals"] = dict(sorted(out["totals"].items()))
    out["areas"] = {a: dict(sorted(c.items())) for a, c in sorted(out["areas"].items())}
    out["units"] = dict(sorted((u, dict(sorted(c.items()))) for u, c in out["units"].items()))
    return out


def lowered(snap, base):
    """The baseline with every entry lowered to the current count (never raised, never extended; `fn_provisional` may follow the
    placeholders it replaced)."""
    out = {"totals": dict(base["totals"]), "areas": _lower_rows(base["areas"], snap["areas"]),
           "units": _lower_rows(base["units"], snap["units"])}
    for k, v in snap["totals"].items():
        if k in CONVERTS:
            out["totals"][k] = min(v, _cap(k, base["totals"], snap["totals"]))
        elif k in out["totals"]:
            out["totals"][k] = min(out["totals"][k], v)
    return out


# ---------------------------------------------------------------------------------------------- rendering
def pct(a, b):
    return "%.1f%%" % (100.0 * a / b) if b else "n/a"


def fmt(n):
    return "{:,}".format(int(n))


SHORT = [  # compact columns for the per-unit tables
    ("fn_placeholder", "FUN_"), ("fn_provisional", "prov"), ("fn_addr_named", "fn+addr"), ("data_placeholder", "D_"), ("data_provisional", "D prov"),
    ("field_unk_touched", "unk(t)"), ("field_unk_untouched", "unk(u)"), ("field_provisional", "F prov"), ("param_ph_def", "param"), ("local_ph_def", "local"), ("untyped_decl", "void*"),
    ("magic_site", "magic"), ("raw_byte_offset", "raw+"), ("fn_nocomment", "nocmt"), ("prov_inferred_weak", "weak"),
    ("prov_upstream_unreviewed", "upmap"),
]


def raw_total(c):
    return sum(c.get(k, 0) for k in ("raw_byte_offset", "raw_cast_offset", "raw_int_sum_cast", "raw_byte_index", "raw_literal_ptr"))


def render(res, base, vendor=None, retail=None):
    rows = {e: c for e, c in res["rows"].items() if not e.startswith("(")}
    tot = res["totals"]
    tree = res["tree"]
    out = []
    w = out.append
    w("# Readability census")
    w("")
    w("*Generated by `python tools/readability.py --write-docs`: do not edit by hand. The counts are the ones `python tools/readability.py --gate`")
    w("ratchets (`config/readability_baseline.json`, `ninja readability`): provisional counts may rise only by converting placeholders, `unk_` fields or literals (docs/naming.md). Other ratcheted counts may only fall.*")
    w("")
    w("*Ratchet identity (`tools/magic_owner.py`, `config/readability_identities.txt`): a magic key is counted in the row of the file that declares it (a struct's")
    w("definition, a callee's, function's or global's definition: its owner is persisted, so removing a literal never moves a key to another unit or area); the gate")
    w("also compares by identity (a new key, or a key that gained sites, fails even when another key fell by as much) and accepts a provisional name only through")
    w("the old -> new transition of its own object in the same area.*")
    w("")
    w("[Provisional constants](provisional-enums.md): `enum_provisional` counts written uses, including macro bodies, stores, 0/1 and composite masks, not comments, strings or repeated expansions. `enum_provisional_defs` counts declarations. Neither has a measured hours rate. A new use needs a literal converted to that constant in that file; a new definition needs a conversion to that name. Run `python tools/readability.py --update` before committing (or give `--enum-base REF` for the before tree). Promotion lowers both counts. `python tools/provisional.py enums --check` detects stale use locations; regenerate with `python tools/provisional.py enums`.")
    w("")
    w("The decomp must be completely readable before a mod API is built on it: matching bytes is half of the goal, and this is the other half,")
    w("measured. Scope: %d first-party source units (%s non-blank lines of C in `src/` plus %d first-party headers); the vendor trees (RenderWare, CRI, SCE, libc) are not part of the goal and are reported apart (last section)." % (
        len([e for e in rows if e.startswith('src/')]), fmt(sum(c.get('lines', 0) for e, c in rows.items() if e.startswith('src/'))),
        len([e for e in rows if e.startswith('include/')])))
    w("Every category's exact definition is in the docstring of `tools/readability.py` (`python tools/readability.py --help`); the method is libclang over both arms of each unit's `#ifdef NON_MATCHING`.")
    w("")
    hrs = hours(tot)
    w("**Estimated remaining effort: %s worker-hours** (the effort model below; the plan built on it is in `docs/notes/recovery-inventory-40.md`)." % fmt(round(hrs)))
    w("")
    # totals
    w("## Totals")
    w("")
    w("| group | category | count | baseline | est. hours |")
    w("| --- | --- | ---: | ---: | ---: |")
    for key, group, label, ratch in CATEGORIES:
        b = (base or {}).get("totals", {}).get(key) if ratch else None
        w("| %s | `%s` %s | %s | %s | %s |" % (group, key, label, fmt(tot.get(key, 0)), "-" if b is None else fmt(b),
                                               "%.0f" % (tot.get(key, 0) * WEIGHT_MIN.get(key, 0) / 60.0)))
    w("")
    w("Not ratcheted (informational): `field_pad_untouched` is padding nothing reads and `field_unused_untouched` the `unusedXXXX` fields nothing reads (written only, or copied with their struct): an `unk_` field that nothing reads, converted to `pad_XXXX` or `unusedXXXX`, is resolved: it leaves `field_unk_untouched` / `field_unk_touched`, which may only fall, and is neither unknown nor provisional). Distinct objects: %s placeholder data objects, %s distinct placeholder function names declared in first-party code (defined or not), %s magic-number keys, %s void*/int use-site views." % (
        fmt(tree.get("data_ph_distinct", 0)), fmt(tree.get("fn_ph_distinct_decl", 0)), fmt(tree.get("magic_keys", 0)), fmt(tree.get("untyped_views", 0))))
    w("Unknown bytes in structs: %s bytes in `unk_` fields that code touches, %s bytes in `unk_` fields nothing touches." % (
        fmt(tree.get("bytes_field_unk_touched", 0)), fmt(tree.get("bytes_field_unk_untouched", 0))))
    w("")
    st = tree.get("structs", [])
    if st:
        w("## Structs with the most unnamed fields")
        w("")
        w("`unk_` fields in the structs a reader meets most (touched = some code reads or writes it, so it can be named from the C; untouched bytes are layout gaps that only retail data, a P4 twin or a trace can name).")
        w("")
        w("| struct | header/unit | fields | `unk_` touched | `unk_` untouched | untouched bytes |")
        w("| --- | --- | ---: | ---: | ---: | ---: |")
        for owner, touched_n, untouched_n, fields_n, ubytes, rel in st[:30]:
            w("| `%s` | `%s` | %d | %d | %d | %s |" % (owner, rel, fields_n, touched_n, untouched_n, fmt(ubytes)))
        w("")
    w("## Data tables in C")
    w("")
    w("The census above reads C; the tables a mod API edits (personas, skills, items, enemies, shops, the calendar) are retail DATA, and the linked image still takes data from retail's bytes. This counts how much of it the C defines as a typed table (`static T x[] = {...}; // <retail address>`, the `data_define.py` form `ninja data` audits against retail) and is informational (not ratcheted):")
    w("")
    w("| measure | value |")
    w("| --- | ---: |")
    w("| first-party tables defined in C with a retail address | %s, %s bytes |" % (fmt(tree.get("tables", 0)), fmt(tree.get("table_bytes", 0))))
    w("| ... of them in the retail read-only/initialised data region (0x%08x-0x%08x, %s bytes; a lower bound of the share: the region also holds strings, vendor tables and padding) | %s bytes (%s) |" % (
        RODATA[0], RODATA[1], fmt(RODATA[1] - RODATA[0]), fmt(tree.get("table_bytes_rodata", 0)), pct(tree.get("table_bytes_rodata", 0), RODATA[1] - RODATA[0])))
    w("| registered data symbols (`config/symbols_recovered.txt` `type:data`) | %s |" % fmt(tree.get("recovered_data_symbols", 0)))
    w("")
    # inverse: what is good
    w("## What is already good")
    w("")
    ft, fn_ = tot.get("fn_total", 0), tot.get("fn_named", 0)
    w("| measure | value |")
    w("| --- | ---: |")
    w("| first-party function definitions | %s |" % fmt(ft))
    w("| ... with a real name (not FUN_/func_, no address suffix) | %s (%s) |" % (fmt(fn_), pct(fn_, ft)))
    w("| ... of those, a provisional name (`fn_provisional`: a reviewed MEDIUM name applied for readability, its doubt in a `// Provisional name:` tag; not yet settled) | %s (%s of the real names) |" % (
        fmt(tot.get("fn_provisional", 0)), pct(tot.get("fn_provisional", 0), fn_)))
    w("| ... with a comment (inside, or in the block above the marker) | %s (%s) |" % (fmt(tot.get("fn_documented", 0)), pct(tot.get("fn_documented", 0), ft)))
    w("| ... of >= %d lines | %s, of which %s carry no comment |" % (MIN_FN_LINES, fmt(tot.get("fn_long", 0)), fmt(tot.get("fn_nocomment", 0))))
    w("| functions with no comment, by length (>= 10 / 25 / 50 / 100 lines) | %s of %s / %s of %s / %s of %s / %s of %s |" % tuple(
        fmt(tree.get(k % n, 0)) for n in (10, 25, 50, 100) for k in ("nocomment_%d", "long_%d")))
    w("| struct fields | %s, %s named (%s) |" % (fmt(tot.get("fields_total", 0)), fmt(tot.get("fields_named", 0)), pct(tot.get("fields_named", 0), tot.get("fields_total", 0))))
    w("| ... resolved as fields nothing reads (`pad_XXXX` layout gaps / `unusedXXXX` write-only or copied with their struct; not unknown, not provisional) | %s / %s |" % (
        fmt(tot.get("field_pad_untouched", 0)), fmt(tot.get("field_unused_untouched", 0))))
    w("| ... of the named fields, a provisional name (`field_provisional`: a reviewed MEDIUM name, `config/field_sources.txt`, its doubt in a trailing `// Provisional name:` tag on every copy; not yet settled) | %s |" % fmt(tot.get("field_provisional", 0)))
    w("| named data objects declared | %s |" % fmt(tot.get("data_named", 0)))
    w("| ... of those, a provisional name (`data_provisional`: a reviewed MEDIUM name, its doubt in a `// Provisional name:` tag above one declaration; not yet settled) | %s |" % fmt(tot.get("data_provisional", 0)))
    w("| integer sites that already use an enumerator or a macro (`named_sites`) | %s |" % fmt(tot.get("named_sites", 0)))
    lit_all = tot.get("magic_site", 0)
    w("| magic-number sites whose key already has named constants (`magic_with_name_peer`: renaming is mechanical) | %s of %s |" % (fmt(tot.get("magic_with_name_peer", 0)), fmt(lit_all)))
    w("| [provisional constants](provisional-enums.md) (definitions / uses) | %s / %s |" % (fmt(tot.get(PE.DEFS, 0)), fmt(tot.get(PE.USES, 0))))

    tiers = tree.get("inferred_tiers", {})
    w("| `inferred` names by evidence | %s |" % ", ".join("%s %s" % (k, fmt(v)) for k, v in sorted(tiers.items(), key=lambda kv: -kv[1])))
    wit = tree.get("name_classes", {})
    reg = sum(wit.values())
    w("| registry names (`config/name_sources.txt`) | %s: %s |" % (fmt(reg), ", ".join("%s %s" % (k, fmt(v)) for k, v in sorted(wit.items(), key=lambda kv: -kv[1]))))
    clean = [e for e, c in rows.items() if e.startswith("src/") and c.get("fn_total", 0) and hours(c) < 0.5]
    w("| source units whose estimated debt is under half an hour | %d of %d |" % (len(clean), len([e for e in rows if e.startswith("src/")])))
    w("")
    w("*For modders: a function, data object or struct field marked provisional is the project's best reading, not a settled name. Its `// Provisional name:` comment says what is unsure and `python tools/provisional.py list` lists them all; check it before building on the name.*")
    w("")
    # domains
    dom = collections.defaultdict(lambda: collections.Counter())
    for e, c in rows.items():
        for k, v in c.items():
            dom[domain_of(e)][k] += v
    w("## By domain (the order a modder needs them)")
    w("")
    order = [d for d, _rx in DOMAINS]
    w("| domain | units | lines | functions | FUN_/func_ + fn+addr | provisional (fn / data / field) | unk_ touched | untyped | magic keys | raw offsets | no comment | weak/unreviewed names | est. hours: names | fields | constants | types | docs | provenance+units | **total** |")
    w("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    nunits = collections.Counter(domain_of(e) for e in rows if e.startswith("src/"))

    def hrs_of(c, keys):
        return sum(c.get(k, 0) * WEIGHT_MIN[k] for k in keys) / 60.0

    for d in order:
        c = dom[d]
        w("| %s | %d | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %.0f | %.0f | %.0f | %.0f | %.0f | %.0f | **%.0f** |" % (
            d, nunits[d], fmt(c.get("lines", 0)), fmt(c.get("fn_total", 0)), fmt(c.get("fn_placeholder", 0) + c.get("fn_addr_named", 0)),
            "%s / %s / %s" % (fmt(c.get("fn_provisional", 0)), fmt(c.get("data_provisional", 0)), fmt(c.get("field_provisional", 0))),
            fmt(c.get("field_unk_touched", 0)), fmt(c.get("untyped_decl", 0)), fmt(c.get("magic_key", 0)), fmt(raw_total(c)),
            fmt(c.get("fn_nocomment", 0)), fmt(c.get("prov_inferred_weak", 0) + c.get("prov_upstream_unreviewed", 0) + c.get("prov_known_wrong", 0)),
            hrs_of(c, ("fn_placeholder", "fn_addr_named", "fn_ph_refs", "data_placeholder", "data_ph_refs", "data_addr_named", "type_addr_named")),
            hrs_of(c, ("field_unk_touched", "field_unk_untouched", "field_pad_touched")),
            hrs_of(c, ("magic_key", "magic_site")),
            hrs_of(c, ("untyped_decl", "raw_byte_offset", "raw_cast_offset", "raw_int_sum_cast", "raw_byte_index", "raw_literal_ptr",
                       "param_ph_def", "local_ph_def", "param_ph_proto", "param_unnamed_proto")),
            hrs_of(c, ("fn_nocomment",)),
            hrs_of(c, ("prov_inferred_weak", "prov_upstream_unreviewed", "prov_known_wrong", "unit_findings", "grandfathered", "fn_provisional", "data_provisional", "field_provisional")),
            hours(c)))
    w("")
    # areas
    ar = collections.defaultdict(lambda: collections.Counter())
    for e, c in rows.items():
        for k, v in c.items():
            ar[area_of(e)][k] += v
    w("## By module directory")
    w("")
    w("| module | lines | functions | FUN_/func_ | provisional (fn / data / field) | fn+addr | D_ | unk_ touched / untouched | param+local | untyped | magic | raw | no comment | weak names | upstream unreviewed | est. hours |")
    w("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    for a, c in sorted(ar.items(), key=lambda kv: -hours(kv[1])):
        w("| `%s` | %s | %s | %s | %s | %s | %s | %s / %s | %s | %s | %s | %s | %s | %s | %s | %.0f |" % (
            a, fmt(c.get("lines", 0)), fmt(c.get("fn_total", 0)), fmt(c.get("fn_placeholder", 0)),
            "%s / %s / %s" % (fmt(c.get("fn_provisional", 0)), fmt(c.get("data_provisional", 0)), fmt(c.get("field_provisional", 0))), fmt(c.get("fn_addr_named", 0)),
            fmt(c.get("data_placeholder", 0)), fmt(c.get("field_unk_touched", 0)), fmt(c.get("field_unk_untouched", 0)),
            fmt(c.get("param_ph_def", 0) + c.get("local_ph_def", 0)), fmt(c.get("untyped_decl", 0)), fmt(c.get("magic_site", 0)),
            fmt(raw_total(c)), fmt(c.get("fn_nocomment", 0)), fmt(c.get("prov_inferred_weak", 0)),
            fmt(c.get("prov_upstream_unreviewed", 0)), hours(c)))
    w("")
    # worst units
    units = [(e, c) for e, c in rows.items() if e.startswith("src/")]
    units.sort(key=lambda kv: -hours(kv[1]))
    w("## Top 50 worst modules (source units, by estimated hours)")
    w("")
    w("A module here is one compiled source unit (a `.c` with the parts it includes), the retail translation unit. Header-only rows are in the full table.")
    w("")
    head = "| # | unit | domain | lines | hours | " + " | ".join(s for _k, s in SHORT) + " |"
    w(head)
    w("| ---: | --- | --- | ---: | ---: | " + " | ".join("---:" for _ in SHORT) + " |")
    for i, (e, c) in enumerate(units[:50], 1):
        w("| %d | `%s` | %s | %s | %.0f | %s |" % (i, e, domain_of(e), fmt(c.get("lines", 0)), hours(c),
                                                    " | ".join(fmt(c.get(k, 0)) for k, _s in SHORT)))
    w("")
    w("## All units")
    w("")
    w(head)
    w("| ---: | --- | --- | ---: | ---: | " + " | ".join("---:" for _ in SHORT) + " |")
    allrows = sorted(rows.items(), key=lambda kv: (area_of(kv[0]), kv[0]))
    for i, (e, c) in enumerate(allrows, 1):
        w("| %d | `%s` | %s | %s | %.0f | %s |" % (i, e, domain_of(e), fmt(c.get("lines", 0)), hours(c), " | ".join(fmt(c.get(k, 0)) for k, _s in SHORT)))
    w("")
    w("`FUN_` = placeholder function definitions; `prov` / `D prov` / `F prov` = provisional function / data / field names (a subset of the real names: check the `// Provisional name:` tag before relying on one); `fn+addr` = module+address names; `D_` = placeholder data declarations; `unk(t)`/`unk(u)` = `unk_` fields touched/untouched; `void*` = untyped declarations; `raw+` = byte-pointer literal offsets (all five raw kinds are in the totals); `nocmt` = long functions with no comment; `weak` = inferred names with a non-evidence reason; `upmap` = unreviewed upstream-map names.")
    w("")
    w("## Reading the numbers")
    w("")
    w("- **Commands.** `python tools/readability.py` (census), `--list CATEGORY [--unit FILE]` (the sites), `--gate` / `ninja readability` (the ratchet), `--update` (lower the baseline after a lane), `--accepted` (the owner's accepted-as-numeric magic keys), `--write-docs` (this file).")
    w("- **A site is counted where it is written**, a header's declarations and inline helpers once however many units include them, both arms of every `#ifdef NON_MATCHING` once. A literal that comes from a macro body or is an enumerator is a name and not counted.")
    w("- **Precision** (sites read by hand, 12/7): `magic_site` 22 of 22 are a literal written where a named constant, enumerator or flag would go, about a third of them layout and drawing constants (sprite sizes, colours) rather than ids; `untyped_decl` 13 of 16 are a `void *`/integer that is really one struct pointer (the rest are callback payloads the registering code types by cast); `raw_byte_offset` about half are structure offsets (`base + 0x3430`) and half the byte-stream parsers of runtime data (`cursor + 4`, `p += 0x10`), which CONTRIBUTING allows when the lengths come from the data. The name, field, parameter and provenance counts are exact (a name shape or a registry line).")
    w("- **Magic numbers are counted per KEY.** A key is a field (`BtlUnit.charId`), a global, a callee argument position (`datGetFlag` argument 0) or a local of one function; a literal site counts only when its key has at least 3 literal sites (a lone `if (x == 5)` is not flagged). `magic_key` is the number of constants tables to write, `magic_site` the number of replacements; the hours weight the first (8 min a key) and the second (0.15 min a site).")
    w("- **Accepting a key as numeric** (owner's choice, optional). A key whose numbers are numeric on purpose (draw coordinates, colour channels, frame counts, sprite indices: `docs/notes/recovery-inventory-79.md`) can be listed in `config/magic_accepted.txt` as `KEY | reason | reviewer` (`*` globs: `A:bpTexGetFrame:*`). Its sites then leave `magic_site` / `magic_key` and are counted in the informational `magic_accepted_site` / `magic_accepted_key` instead (`python tools/readability.py --accepted` lists the file against the census; `--gate` fails on a malformed line). The file ships empty: nothing is accepted until the owner decides, and a listed key that later loses its reason is simply deleted from the file (its sites then count again, which the ratchet will refuse until they are named).")
    w("- **`unk_` fields** the code never touches are layout gaps (nothing to name from the C); `field_unk_touched` is the list that matters for a reader, and their bytes are in the totals paragraph.")
    w("- **Unattributed** provenance counts are registry names no unit defines (asm-only retail functions, data the C does not declare); they are in the totals and not in any unit row.")
    w("")
    w("## Effort model")
    w("")
    w("Worker-minutes per site (`WEIGHT_MIN` in the tool; derived from the measured pipeline rates in the plan, an estimate and not a gate):")
    w("")
    w("| category | min/site |")
    w("| --- | ---: |")
    for k, v in WEIGHT_MIN.items():
        w("| `%s` | %s |" % (k, ("%g" % v)))
    w("")
    if retail:
        w("## Unit boundaries against retail")
        w("")
        miss = retail["missing"]
        w("The retail executable names %d source files (the `__FILE__` assert literals); %d of them have no file or part of the same name in `src/` (headers and the SCE/CRI libraries' own paths left out; the retail unit, its first function address, the number of address ranges, the bytes it covers, and where our tree puts that code). The rest of `unit_findings` (name_truth `unit`/`outlier` baseline lines) is in the totals." % (retail["retail_units"], len(miss)))
        w("")
        w("| retail source file | first address | ranges | bytes | lives in (our files, functions) |")
        w("| --- | --- | ---: | ---: | --- |")
        for lit, first, nranges, nbytes, homes in miss[:80]:
            w("| `%s` | `0x%08x` | %d | %s | %s |" % (lit, first, nranges, fmt(nbytes), homes or "-"))
        if len(miss) > 80:
            w("| ... %d more | | | | |" % (len(miss) - 80))
        w("")
    if vendor:
        w("## Vendor trees (reported apart, out of the goal)")
        w("")
        w("| tree | units | lines | function definitions | FUN_/func_ | D_ data | unk_ fields (touched / untouched) | param+local placeholders |")
        w("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
        for tree_name, c in sorted(vendor.items()):
            w("| `%s` | %d | %s | %s | %s | %s | %s / %s | %s |" % (tree_name, c.get("units", 0), fmt(c.get("lines", 0)), fmt(c.get("fn_total", 0)),
                                                                   fmt(c.get("fn_placeholder", 0)), fmt(c.get("data_placeholder", 0)),
                                                                   fmt(c.get("field_unk_touched", 0)), fmt(c.get("field_unk_untouched", 0)),
                                                                   fmt(c.get("param_ph_def", 0) + c.get("local_ph_def", 0))))
        w("")
    return "\n".join(out) + "\n"


# ---------------------------------------------------------------------------------------------- vendor census
def vendor_summary(raw):
    """{tree: counters} of the vendor census: names, fields and locals only (no ratchet, out of the goal)."""
    out = collections.defaultdict(collections.Counter)

    def tree_of(rel):
        parts = rel.split("/")
        if rel.startswith("src/") and len(parts) > 2:
            return "src/" + parts[1]
        return "src/(top-level: libc, crt0, libcdvd, libgcc)" if rel.startswith("src/") else "include (vendor headers)"

    for rel, line, col, name, a, b, doc in raw["fn_def"]:
        t = tree_of(rel)
        out[t]["fn_total"] += 1
        if is_placeholder(name):
            out[t]["fn_placeholder"] += 1
    for rel, line, col, name, how in raw["data_decl"]:
        if is_placeholder(name):
            out[tree_of(rel)]["data_placeholder"] += 1
    touched = set(raw["field_touch"])
    for rel, line, col, owner, name, size in raw["field"]:
        if FIELD_UNK.match(name):
            out[tree_of(rel)]["field_unk_touched" if (rel, line, col, owner, name) in touched else "field_unk_untouched"] += 1
    for cat in ("param_ph_def", "local_ph_def"):
        for rec in raw[cat]:
            out[tree_of(rec[0])][cat] += 1
    return out


def vendor_lines():
    out = collections.Counter()
    units = collections.Counter()
    for u in vendor_units():
        t = "src/" + SU.rel(u).split("/")[1] if SU.rel(u).count("/") > 1 else "src/(top-level: libc, crt0, libcdvd, libgcc)"
        units[t] += 1
        for f in SU.unit_files(u):
            try:
                out[t] += sum(1 for ln in Path(f).read_text(encoding="latin-1").splitlines() if ln.strip())
            except OSError:
                pass
    return out, units


def retail_units_info(report=None):
    """Informational (needs P3_RETAIL_ELF): the retail translation units (assert-file literals) and the ones no source file of
    the same stem carries, with the source files their address range lives in when a verify report is given. {} when the retail
    ELF is not configured."""
    try:
        import retail_evidence as RE
        rt = RE.Retail()
    except (FileNotFoundError, ImportError, OSError):
        return {}
    ev = RE.scan_all(rt)
    where = {}
    if report and Path(report).is_file():
        for row in json.loads(Path(report).read_text(encoding="utf-8")).get("results", []):
            f = str(row.get("source") or row.get("file") or "").replace("\\", "/")
            if f.startswith("src/"):
                where[int(row["addr"], 16)] = f
    lits = collections.OrderedDict()
    for first, last, lit in RE.units(rt, ev):
        if lit.endswith(".h") or lit.startswith("../"):
            continue                       # a header literal, or the SCE/CRI libraries' own paths
        lits.setdefault(lit, []).append((first, last))
    ours = set()
    for p in SU.all_sources():
        ours.add(re.sub(r"[^a-z0-9]", "", p.stem.lower().lstrip("_")))
    missing = []
    for lit, spans in lits.items():
        st = re.sub(r"[^a-z0-9]", "", re.sub(r"\.(?:c|cpp)$", "", lit.replace("\\", "/").split("/")[-1]).lower().lstrip("_"))
        if st and st not in ours:
            nbytes = 0
            homes = collections.Counter()
            for first, last in spans:
                end = last + (rt.windows.get(last) or 0)
                nbytes += end - first
                for a, f in where.items():
                    if first <= a < end:
                        homes[f] += 1
            missing.append((lit, spans[0][0], len(spans), nbytes, ", ".join("%s (%d)" % (f, n) for f, n in homes.most_common(3))))
    return {"retail_units": len(lits), "missing": sorted(missing, key=lambda m: m[1])}


# ---------------------------------------------------------------------------------------------- cli
RAW_CACHE = REPO / "build" / "readability_raw.json"


#: what a saved census (`--raw`, build/readability_raw.json) was made from. A cache that is trusted by its PATH alone served a census of another tree
#: (a lane that switched branch, an edited header) as the current one: the file carries a stamp, and a reader compares it with the tree it reads.
STAMP_VERSION = 1
STAMP_ARMS = ("plain", "-DNON_MATCHING")      # the two preprocessing arms every unit is parsed in (extract())


class StaleCensus(ValueError):
    """A saved census is not the census of this tree (or has no stamp): its records may describe other sources."""


def _hash_tree(root, sub):
    h, n = hashlib.sha256(), 0
    base = Path(root) / sub
    for dirpath, dirnames, filenames in os.walk(base):
        dirnames.sort()
        for f in sorted(filenames):
            p = Path(dirpath) / f
            h.update(p.relative_to(root).as_posix().encode("utf-8") + b"\0")
            h.update(hashlib.sha256(p.read_bytes()).digest())
            n += 1
    return h.hexdigest(), n


def libclang_version():
    """The libclang the census parsed with: the python package version and the size of the shared library it loaded (a swapped library with
    the same package number changes the size)."""
    try:
        import importlib.metadata as md
        import clang.cindex as ci
        pkg = md.version("libclang")
        try:
            size = Path(ci.conf.get_filename()).stat().st_size
        except (OSError, TypeError, AttributeError):
            size = 0
        return "libclang %s (%d bytes)" % (pkg, size)
    except Exception:  # noqa: BLE001  (no clang: the stamp says so, a reader then refuses the census)
        return "no libclang"


def census_stamp(root=None):
    """The inputs of a census as a dict: the hashes of every file of src/ and include/ (what the units include), the census code itself, both
    preprocessing arms with the fixed clang arguments, and the libclang version. Two censuses are interchangeable iff the stamps are equal."""
    root = Path(root) if root else REPO
    src_h, src_n = _hash_tree(root, "src")
    inc_h, inc_n = _hash_tree(root, "include")
    code = hashlib.sha256()
    for name in ("readability.py", "srcunits.py"):
        f = root / "tools" / name
        code.update(name.encode() + b"\0" + (hashlib.sha256(f.read_bytes()).digest() if f.is_file() else b"-"))
    return {"version": STAMP_VERSION, "src": src_h, "include": inc_h, "files": src_n + inc_n, "census_code": code.hexdigest(),
            "arms": list(STAMP_ARMS), "clang_args": list(BASE_ARGS), "min_fn_lines": MIN_FN_LINES, "libclang": libclang_version()}


def stamp_problems(saved, current):
    """Why a saved stamp is not the current one ([] when they agree)."""
    if not saved:
        return ["the census file has no stamp (made by an older tool): regenerate it"]
    out = []
    for k in ("version", "src", "include", "census_code", "arms", "clang_args", "min_fn_lines", "libclang"):
        if saved.get(k) != current.get(k):
            what = {"src": "a file of src/ differs", "include": "a file of include/ differs", "census_code": "tools/readability.py or srcunits.py differs",
                    "arms": "the preprocessing arms differ", "clang_args": "the clang arguments differ", "libclang": "the libclang differs"}.get(k, k + " differs")
            out.append("%s (saved %r, now %r)" % (what, str(saved.get(k))[:40], str(current.get(k))[:40]))
    return out


#: census record columns that hold a type spelling or a key built from one (a record with no tag is spelled by the path of its header)
_SPELLED_COLUMNS = {"magic": (3,), "named": (3,), "untyped_view": (3, 5, 6), "voidparam_pass": (5,)}


def portable_raw(raw):
    """The census records with every host-dependent record spelling made repo-relative (`magic_owner.portable_spelling`): a census made before the
    fix, or on another host, then reads like one made here. Idempotent; a record that has no such spelling is the same tuple."""
    for cat, cols in _SPELLED_COLUMNS.items():
        if cat in raw:
            raw[cat] = {tuple(MO.portable_spelling(x, REPO) if i in cols and isinstance(x, str) else x for i, x in enumerate(rec)) for rec in raw[cat]}
    return raw


def load_raw(path, check=False, allow_stale=False, current=None):
    """-> (raw records, units). With `check` the file's stamp must equal the stamp of the tree (`current`, default census_stamp()); a stale or
    unstamped file raises StaleCensus, or only warns on stderr with `allow_stale`."""
    d = json.loads(Path(path).read_text(encoding="utf-8"))
    if check:
        problems = stamp_problems(d.get("stamp"), current if current is not None else census_stamp())
        if problems:
            if not allow_stale:
                raise StaleCensus("%s is not the census of this tree: %s" % (path, "; ".join(problems)))
            print("readability: WARNING: using a stale census %s: %s" % (path, "; ".join(problems)), file=sys.stderr)
    return portable_raw({k: {tuple(x) for x in v} for k, v in d["raw"].items()}), d.get("units", 0)


def save_raw(path, raw, units_n, stamp=None):
    """Write the census with its stamp (computed here unless given: pass the stamp taken BEFORE the walk so an edit during it shows)."""
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_text(json.dumps({"units": units_n, "stamp": stamp if stamp is not None else census_stamp(),
                                      "raw": {k: sorted(v) for k, v in raw.items()}}), encoding="utf-8")


def print_accepted(res, accepted, problems):
    """`--accepted`: the allowlist against the census (what each line covers; a line no key of >= 3 sites matches is stale)."""
    per = collections.defaultdict(lambda: [set(), 0])
    for _rel, text in res["sites"].get("magic_accepted_site", []):
        key = text.split()[1]
        pat = accepted_match(key, accepted)
        if pat is not None:
            per[pat][0].add(key)
            per[pat][1] += 1
    print("%s: %d line(s), %d problem(s)" % (MAGIC_ACCEPTED, len(accepted), len(problems)))
    for pat, (reason, reviewer) in sorted(accepted.items()):
        keys, sites = per.get(pat, (set(), 0))
        print("  %-44s %3d key(s) %5d site(s)%s  [%s] %s" % (pat, len(keys), sites, "  STALE" if not sites else "", reviewer, reason))
    for pr in problems:
        print("  PROBLEM " + pr)
    print("accepted in total: %d key(s), %d site(s); still counted as debt: %d key(s), %d site(s)" % (
        res["totals"].get("magic_accepted_key", 0), res["totals"].get("magic_accepted_site", 0),
        res["totals"].get("magic_key", 0), res["totals"].get("magic_site", 0)))
    return 1 if problems else 0


def census(args):
    if args.from_raw:
        try:
            raw, units_n = load_raw(args.from_raw, check=True, allow_stale=args.allow_stale)
        except StaleCensus as exc:
            sys.exit("readability: %s (--allow-stale reads it anyway)" % exc)
        errors = []
    else:
        stamp = census_stamp()
        raw, errors, units_n = extract(args.jobs, args.only)
        if args.raw:
            save_raw(args.raw, raw, units_n, stamp)
    if errors:
        for p, e in errors:
            print("readability: parse failed: %s: %s" % (p, e), file=sys.stderr)
    args.census_records = raw            # `--migrate-owners` reads them again: one walk, not two
    args.enums = PE.scan(txn.Tree(REPO))
    return aggregate(raw, units_n, enums=args.enums), errors


def write_identities(ids):
    p = REPO / MO.IDENTITIES
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(MO.dumps(ids).encode("utf-8"))


def census_raw(args):
    return args.census_records


def site_multiset_hash(raw):
    """SHA-256 of every literal and named site of the census (file, line, column, key, context, value): the thing an owner migration must not change."""
    h = hashlib.sha256()
    for cat in ("magic", "named"):
        for rec in sorted(raw[cat], key=repr):
            h.update((cat + repr(rec) + "\n").encode("utf-8"))
    return h.hexdigest()


def migrate_owners(args, raw, snap_now, base):
    """`--migrate-owners`: the explicit migration of the key owners, with its proof (see magic_owner.py). Writes only the magic_key rows of the baseline and the identities."""
    if base is None:
        print("readability: no baseline yet: --init first")
        return 1
    units_n = 0
    old = aggregate(raw, units_n, owners={}, owner_rule="first-site")
    new = aggregate(raw, units_n, owners={}, owner_rule="anchor")
    s_old, s_new = snapshot(old), snapshot(new)
    problems = []
    if s_old["totals"] != s_new["totals"]:
        problems.append("the totals differ between the two rules: %s" % {k: (s_old["totals"].get(k), s_new["totals"].get(k)) for k in s_old["totals"] if s_old["totals"].get(k) != s_new["totals"].get(k)})
    for k in ("magic_site",):
        for a in set(s_old["areas"]) | set(s_new["areas"]):
            if s_old["areas"].get(a, {}).get(k, 0) != s_new["areas"].get(a, {}).get(k, 0):
                problems.append("magic_site of area %s differs between the rules" % a)
    other = {k for k in s_old["totals"] if k not in ("magic_key",)}
    for k in sorted(other):
        for table in ("areas", "units"):
            for e in set(s_old[table]) | set(s_new[table]):
                if s_old[table].get(e, {}).get(k, 0) != s_new[table].get(e, {}).get(k, 0):
                    problems.append("%s of %s %s differs between the rules" % (k, table[:-1], e))
    fails, _w, _b = compare(s_old, base)
    if fails:
        problems.append("the committed baseline is not the old rule's counts of this tree (%d count(s) above it: %s): migrate on the tree the baseline was lowered on" % (len(fails), fails[0]))
    slack = {k: base["totals"].get(k, 0) - s_old["totals"].get(k, 0) for k in s_old["totals"] if base["totals"].get(k, 0) != s_old["totals"].get(k, 0)}
    print("readability: owner migration proof (site multiset sha256 %s, %d literal + %d named sites)" % (site_multiset_hash(raw)[:16], len(raw["magic"]), len(raw["named"])))
    print("  totals under both rules identical: %s; magic_key total %d, magic_site total %d" % (s_old["totals"] == s_new["totals"], s_new["totals"].get("magic_key", 0), s_new["totals"].get("magic_site", 0)))
    print("  baseline vs the old rule's counts: %s" % ("identical" if not slack else "slack in %s" % slack))
    moved = []
    for table in ("areas", "units"):
        for e in sorted(set(s_old[table]) | set(s_new[table])):
            a, b = s_old[table].get(e, {}).get("magic_key", 0), s_new[table].get(e, {}).get("magic_key", 0)
            if a != b:
                moved.append((table[:-1], e, a, b))
    print("  magic_key rows that move owner (old -> new): %d; net change per table: %s" % (
        len(moved), {t: sum(b - a for tt, _e, a, b in moved if tt == t) for t in ("area", "unit")}))
    for t, e, a, b in moved[:30]:
        print("    %-5s %-48s %4d -> %4d" % (t, e, a, b))
    if problems:
        print("readability: refusing to migrate:")
        for pr in problems:
            print("  " + pr)
        return 1
    areas = {a: dict(c) for a, c in base["areas"].items()}
    units = {u: dict(c) for u, c in base["units"].items()}
    for table, target, snapn in (("areas", areas, s_new["areas"]), ("units", units, s_new["units"])):
        for e in sorted(set(target) | set(snapn)):
            row = target.setdefault(e, {})
            v = snapn.get(e, {}).get("magic_key", 0)
            if v:
                row["magic_key"] = v
            else:
                row.pop("magic_key", None)
        for e in [e for e, r in target.items() if not r]:
            del target[e]
    migrated = {"totals": dict(base["totals"]), "areas": dict(sorted(areas.items())), "units": dict(sorted(units.items()))}
    write_baseline(migrated)
    write_identities(new["identities"])
    print("readability: migrated: baseline magic_key rows rewritten under the anchored rule, %s written (%d key owners, %d tracked objects)" % (
        MO.IDENTITIES, len(new["identities"].get("magic_key", {})), sum(len(v) for k, v in new["identities"].items() if k != "magic_key")))
    return 0


def move_drifted_owners(args, raw, base, base_ids):
    """`--move-owners KEY...`: the explicit migration of the NAMED magic keys whose DERIVED owner moved away from the persisted one ("owner drift"), with its proof.

    A key is owned by the file that declares its struct / callee / global (tools/magic_owner.py) but the owner is persisted, so a change of the derivation
    (here: a field key of an anonymous record now anchors to its NAMED struct, `F:Struct::(anonymous:x).f`, where the old line-based spelling had no anchor and
    fell back to the first site) shows up as drift and nothing moves until this command does. It moves exactly the keys it is given (each must have drifted;
    the other drifted keys stay and are listed): their identity row's owner
    and the baseline's `magic_key` counts of the two units (and areas) by the same amount, never lowering anything, and proves that nothing else changed
    (site multiset, every other category in every total / area / unit, the totals themselves, the other identity rows). Refuses when the baseline is not at
    least this tree's counts."""
    if base is None or base_ids is None:
        print("readability: --move-owners needs %s and %s" % (BASELINE.relative_to(REPO), MO.IDENTITIES))
        return 1
    cur = aggregate(raw, 0)                        # the persisted owners: what the committed baseline counts
    all_drift = cur["tree"].get("magic_owner_drift", [])
    problems = []
    wanted = list(args.move_owners)
    drift = [d for d in all_drift if d[0] in wanted]
    problems += ["%s has not drifted from its persisted owner (nothing to move)" % k for k in wanted if k not in {d[0] for d in all_drift}]
    resolver = MO.Resolver(read_sources())
    idents = {MO.key_identity(k, resolver) for k, _kept, _derived in drift}
    owners = {i: e for i, e in MO.persisted_owners(base_ids).items() if i not in idents}
    new = aggregate(raw, 0, owners=owners)         # the persisted owners, except the named keys at their derived owner
    s_cur, s_new = snapshot(cur), snapshot(new)
    if s_cur["totals"] != s_new["totals"]:
        problems.append("the totals differ between the persisted and the derived owners")
    for table in ("areas", "units"):
        for e in sorted(set(s_cur[table]) | set(s_new[table])):
            a, b = s_cur[table].get(e, {}), s_new[table].get(e, {})
            for k in sorted(set(a) | set(b)):
                if k != "magic_key" and a.get(k, 0) != b.get(k, 0):
                    problems.append("%s of %s %s differs between the two owner maps" % (k, table[:-1], e))
    fails, _w, _b = compare(s_cur, base, cur["identities"], base_ids)
    if fails:
        problems.append("the committed baseline is not at least this tree's counts (%d count(s) above it: %s)" % (len(fails), fails[0]))
    moved = []
    out = {"totals": dict(base["totals"]), "areas": {a: dict(c) for a, c in base["areas"].items()}, "units": {u: dict(c) for u, c in base["units"].items()}}
    for table in ("areas", "units"):
        for e in sorted(set(s_cur[table]) | set(s_new[table])):
            a, b = s_cur[table].get(e, {}).get("magic_key", 0), s_new[table].get(e, {}).get("magic_key", 0)
            if a == b:
                continue
            moved.append((table[:-1], e, a, b))
            v = out[table].setdefault(e, {}).get("magic_key", 0) + b - a
            if v < b:
                problems.append("%s %s: the baseline row would end below the tree's count" % (table[:-1], e))
            if v > 0:
                out[table][e]["magic_key"] = v
            else:
                out[table][e].pop("magic_key", None)
    for table in ("areas", "units"):
        out[table] = {e: dict(sorted(r.items())) for e, r in sorted(out[table].items()) if r}
    ids = {c: dict(v) for c, v in base_ids.items()}
    rows_new = new["identities"].get("magic_key", {})
    for ident in sorted(idents):
        if ident not in ids.get("magic_key", {}) or ident not in rows_new:
            problems.append("identity %s is not in both the identities file and the census" % ident)
        elif ids["magic_key"][ident][1] != rows_new[ident][1]:
            problems.append("identity %s: %d site(s) in the file, %d in the census" % (ident, ids["magic_key"][ident][1], rows_new[ident][1]))
        else:
            ids["magic_key"][ident] = rows_new[ident]
    for ident, row in base_ids.get("magic_key", {}).items():
        if ident not in idents and rows_new.get(ident, row) != row:
            problems.append("identity %s would change although it has not drifted: %s -> %s" % (ident, row, rows_new[ident]))
    print("readability: owner move proof (site multiset sha256 %s, %d literal + %d named sites)" % (site_multiset_hash(raw)[:16], len(raw["magic"]), len(raw["named"])))
    print("  totals identical under both owner maps: %s; every other category in every area and unit identical: %s" % (
        s_cur["totals"] == s_new["totals"], not any("differs between" in p for p in problems)))
    print("  moving %d key(s): %s" % (len(drift), "; ".join("%s: %s -> %s" % d for d in drift)))
    rest = [d for d in all_drift if d[0] not in wanted]
    if rest:
        print("  still drifted (not moved): %s" % "; ".join("%s: %s -> %s" % d for d in rest))
    for t, e, a, b in moved:
        print("    %-5s %-48s %4d -> %4d  (baseline %s -> %s)" % (t, e, a, b, (base["areas"] if t == "area" else base["units"]).get(e, {}).get("magic_key", 0),
                                                              out["areas" if t == "area" else "units"].get(e, {}).get("magic_key", 0)))
    if problems:
        print("readability: refusing to move owners:")
        for pr in problems:
            print("  " + pr)
        return 1
    write_baseline(out)
    write_identities(ids)
    print("readability: moved %d key owner(s): %s and %s rewritten (magic_key rows only)" % (len(idents), BASELINE.relative_to(REPO), MO.IDENTITIES))
    return 0


#: What a change of the placeholder rule (`is_placeholder` / `is_addr_named`) can move: the counts and identities of the names it classifies and of the references to
#: placeholders. `fn_named` / `data_named` are the informational counts of the names that are none of the placeholder kinds.
PLACEHOLDER_RULE_CATEGORIES = ("fn_placeholder", "fn_addr_named", "fn_named", "fn_ph_refs", "data_placeholder", "data_addr_named", "data_named", "data_ph_refs", "type_addr_named")


@contextlib.contextmanager
def placeholder_rule(patterns):
    """Run with `patterns` as the PLACEHOLDER list (is_placeholder / is_addr_named read it)."""
    saved = list(PLACEHOLDER)
    PLACEHOLDER[:] = patterns
    try:
        yield
    finally:
        PLACEHOLDER[:] = saved


def raw_under_rule(raw, patterns):
    """`raw` (a census taken under the current rule) as the census under an older, NARROWER placeholder rule would have recorded it. Only the references to
    placeholders depend on the rule when the tree is walked (Walker.decl_ref); every other record is rule-free and is classified in aggregate()."""
    out = dict(raw)
    for cat in ("fn_ph_ref", "data_ph_ref"):
        keep = [r for r in raw[cat] if any(rx.match(r[3]) for rx in patterns)]
        out[cat] = set(keep) if isinstance(raw[cat], set) else keep
    return out


def migrate_census(args, raw, base, base_ids):
    """`--migrate-census`: the CENSUS CORRECTION for the gp spellings, a MEASUREMENT fix (the same class as `--migrate-owners`), not new debt.

    Gate 593's PLACEHOLDER rule knew `iGp|uGp|fGp|sGp` only; `pbGpffffabe8` / `psGpffffabf0` (first-party gp pointers) were never counted as placeholders, so a
    provisional name given to them later had no placeholder to convert. The rule now takes one to three lower-case letters before `Gp` (PLACEHOLDER; the old rule
    stays in PLACEHOLDER_GATE593 for this command). Run it on the tree the committed baseline was lowered on (gate 593's): it recounts that tree under the old rule
    (the references the walk recorded are filtered to the old patterns) and under the new one, proves that nothing but the names the rule classifies moves
    (PLACEHOLDER_RULE_CATEGORIES: every other category, every magic key and every other identity is identical), lists each newly counted object, and writes the
    baseline and identities as `committed + (new rule - old rule)`: exactly the newly counted placeholders, no other count touched. Refuses when the committed
    baseline is not at least the old rule's counts of this tree, or when the corrected baseline would not accept this tree. A tree the rule moves nothing in is a no-op."""
    if base is None:
        print("readability: no baseline yet: --init first")
        return 1
    with placeholder_rule(PLACEHOLDER_GATE593):
        old = aggregate(raw_under_rule(raw, PLACEHOLDER_GATE593), 0)
    new = aggregate(raw, 0)
    s_old, s_new = snapshot(old), snapshot(new)
    problems = []

    def diff(a, b):
        return {k: b.get(k, 0) - a.get(k, 0) for k in set(a) | set(b) if b.get(k, 0) != a.get(k, 0)}

    other = []                       # everything that moved and is not a name the rule classifies: must stay empty
    moves = diff(old["totals"], new["totals"])
    other += ["category %s moves (%+d) under the new rule: not a placeholder-rule category" % (k, moves[k]) for k in sorted(moves) if k not in PLACEHOLDER_RULE_CATEGORIES]
    delta = {"totals": diff(s_old["totals"], s_new["totals"]), "areas": {}, "units": {}}
    for table in ("areas", "units"):
        for e in sorted(set(s_old[table]) | set(s_new[table])):
            d = diff(s_old[table].get(e, {}), s_new[table].get(e, {}))
            if d:
                delta[table][e] = d
                other += ["%s %s: %s moves under the new rule" % (table[:-1], e, k) for k in sorted(d) if k not in PLACEHOLDER_RULE_CATEGORIES]
    old_ids, new_ids = old["identities"], new["identities"]
    if old_ids.get("magic_key") != new_ids.get("magic_key"):
        other.append("the magic key identities differ between the two rules")
    ids_out = {c: dict(v) for c, v in (base_ids or {}).items()}
    added, removed = [], []
    for cat in MO.OBJECT_CATEGORIES:
        o, n = old_ids.get(cat, {}), new_ids.get(cat, {})
        for ident in sorted(set(o) | set(n)):
            if o.get(ident) == n.get(ident):
                continue
            if cat not in PLACEHOLDER_RULE_CATEGORIES:
                other.append("%s %s differs between the two rules" % (cat, ident))
            elif ident not in o:
                added.append((cat, ident) + tuple(n[ident]))
            elif ident not in n:
                removed.append((cat, ident) + tuple(o[ident]))
            else:
                problems.append("%s %s changes from %s to %s under the new rule: not a newly counted object" % (cat, ident, o[ident], n[ident]))
    sites = {}
    for cat in sorted(set(old["sites"]) | set(new["sites"])):
        gained = collections.Counter(map(tuple, new["sites"].get(cat, ()))) - collections.Counter(map(tuple, old["sites"].get(cat, ())))
        lost = collections.Counter(map(tuple, old["sites"].get(cat, ()))) - collections.Counter(map(tuple, new["sites"].get(cat, ())))
        if gained or lost:
            sites[cat] = (sorted(gained.elements()), sorted(lost.elements()))
    problems += other
    if (moves or added or removed) and not compare(s_new, base)[0]:
        problems.append("the committed baseline already accepts this tree under the new rule (corrected already? a second run would add the same objects again)")
    fails, _w, _b = compare(s_old, base)
    if fails:
        problems.append("the committed baseline is not the old rule's counts of this tree (%d count(s) above it: %s): migrate on the tree the baseline was lowered on" % (len(fails), fails[0]))
    slack = {k: base["totals"].get(k, 0) - s_old["totals"].get(k, 0) for k in s_old["totals"] if base["totals"].get(k, 0) != s_old["totals"].get(k, 0)}
    if not moves and not added and not removed:
        print("readability: no count moves under the new placeholder rule on this tree: nothing to migrate")
        return 1 if problems else 0
    out_totals = dict(base["totals"])
    for k, d in delta["totals"].items():
        out_totals[k] = out_totals.get(k, 0) + d
    out = {"totals": out_totals, "areas": {a: dict(c) for a, c in base["areas"].items()}, "units": {u: dict(c) for u, c in base["units"].items()}}
    for table in ("areas", "units"):
        for e, d in delta[table].items():
            row = out[table].setdefault(e, {})
            for k, v in d.items():
                row[k] = row.get(k, 0) + v
                if not row[k]:
                    del row[k]
            if not row:
                del out[table][e]
    for table, rows in (("total", {"": out["totals"]}), ("area", out["areas"]), ("unit", out["units"])):
        for e, r in rows.items():
            problems += ["corrected %s %s %s would be negative" % (table, e, k) for k, v in r.items() if v < 0]
    out["areas"], out["units"] = dict(sorted(out["areas"].items())), dict(sorted(out["units"].items()))
    for cat, ident, entity, n in removed:
        if ident in ids_out.get(cat, {}):
            del ids_out[cat][ident]
    for cat, ident, entity, n in added:
        if ident in ids_out.get(cat, {}):
            problems.append("%s %s is already in %s" % (cat, ident, MO.IDENTITIES))
        else:
            ids_out.setdefault(cat, {})[ident] = (entity, n)
    fails2, _w2, _b2 = compare(s_new, out)
    if fails2:
        problems.append("the corrected baseline would not accept this tree under the new rule (%d count(s): %s)" % (len(fails2), fails2[0]))
    print("readability: census correction (placeholder rule: gp spellings `[a-z]{1,3}Gp<hex>` beside `iGp|uGp|fGp|sGp`), proof on this tree:")
    print("  categories that move (new rule - old rule): %s" % (", ".join("%s %+d" % (k, v) for k, v in sorted(moves.items())) or "none"))
    print("  every other category, every magic key identity and every other identity identical under both rules: %s" % (not other))
    print("  baseline vs the old rule's counts of this tree: %s" % ("identical" if not slack else "slack in %s" % slack))
    for cat in sorted(sites):
        for rel, text in sites[cat][0]:
            print("  newly counted %-17s %s:%s" % (cat, rel, text))
        for rel, text in sites[cat][1]:
            print("  no longer counted %-13s %s:%s" % (cat, rel, text))
    for cat, ident, entity, n in added:
        print("  identity added   %-17s %s  (owner %s, %d site(s))" % (cat, ident, entity, n))
    for cat, ident, entity, n in removed:
        print("  identity removed %-17s %s  (owner %s, %d site(s))" % (cat, ident, entity, n))
    for table in ("areas", "units"):
        for e, d in sorted(delta[table].items()):
            print("  %-5s %-48s %s" % (table[:-1], e, ", ".join("%s %+d" % (k, v) for k, v in sorted(d.items()))))
    if problems:
        print("readability: refusing to migrate:")
        for pr in problems:
            print("  " + pr)
        return 1
    write_baseline(out)
    if base_ids is not None:
        write_identities(ids_out)
    print("readability: corrected: %s%s rewritten (%d total(s), %d area row(s), %d unit row(s) moved; %d identity row(s) added, %d removed)" % (
        BASELINE.relative_to(REPO), " and " + MO.IDENTITIES if base_ids is not None else "", len(delta["totals"]), len(delta["areas"]), len(delta["units"]), len(added), len(removed)))
    return 0


def object_sites(rows, ident):
    """The site count of one object identity in {category: {identity: (entity, count)}}: the largest count of its state rows (a placeholder row, a provisional
    row, ...). A known-wrong verdict is not a site of the object."""
    return max((r[ident][1] for c, r in rows.items() if c in MO.OBJECT_CATEGORIES and c != "prov_known_wrong" and ident in r), default=0)


def rekey(specs, ids, base_ids):
    """`--rekey OLD=NEW` (repeatable): the RENAME MIGRATION of config/readability_identities.txt. An identity whose object was renamed keeps its rows (category,
    owner entity, site count) under the new identity: a magic key (a struct field or local that was renamed, `F:Old.state=F:Old.phase`) or a tracked object
    (`field:EvtPayload00367190+0x4=field:EvtControlCameraCommitPayload+0x4` after a type rename; `data:name:uGpffffabec=data:007cd8dc` after a gp-spelled
    placeholder got a registry address). Every spec is validated first (nothing is written when one fails):
      * OLD is a persisted identity, NEW is not tracked yet (two objects are never merged: their counts would have to be added) and is of the same kind,
      * the census holds NEW with the SAME site count OLD had at the baseline (a magic key: the same site count; an object: the largest count of its state rows),
    and the proof is printed: rows before and after, the multiset of (category, owner, count) unchanged; the baseline JSON is never touched."""
    specs = [specs] if isinstance(specs, str) else list(specs)
    if base_ids is None:
        print("readability: no %s: nothing to rekey" % MO.IDENTITIES)
        return 1
    out = {c: dict(v) for c, v in base_ids.items()}
    done, problems = [], []
    for spec in specs:
        old, _, new = spec.partition("=")
        if not old or not new or old == new:
            problems.append("%s: want OLD=NEW with two different identities" % spec)
            continue
        if old in out.get("magic_key", {}):
            entity, n = out["magic_key"][old]
            if new not in ids.get("magic_key", {}):
                problems.append("%s: the census has no flagged key %s" % (spec, new))
            elif new in out["magic_key"]:
                problems.append("%s: %s is already a persisted key (two keys are never merged)" % (spec, new))
            elif ids["magic_key"][new][1] != n:
                problems.append("%s: %s has %d site(s), %s had %d: not a rename, refusing" % (spec, new, ids["magic_key"][new][1], old, n))
            else:
                del out["magic_key"][old]
                out["magic_key"][new] = (entity, n)
                done.append(("magic_key", old, new, entity, n))
            continue
        cats = [c for c in MO.OBJECT_CATEGORIES if old in out.get(c, {})]
        if not cats:
            problems.append("%s: %s is not a persisted magic key or tracked object identity" % (spec, old))
        elif old.split(":", 1)[0] != new.split(":", 1)[0] or old.split(":", 1)[0] not in ("fn", "data", "field"):
            problems.append("%s: an object identity is `fn:`, `data:` or `field:` and OLD and NEW must be of the same kind" % spec)
        elif any(new in out.get(c, {}) for c in MO.OBJECT_CATEGORIES):
            problems.append("%s: %s is already a tracked object (two objects are never merged)" % (spec, new))
        elif not object_sites(ids, new):
            problems.append("%s: the census has no object %s" % (spec, new))
        elif object_sites(ids, new) != object_sites(out, old):
            problems.append("%s: %s has %d site(s) in the census, %s had %d: not a rename, refusing" % (spec, new, object_sites(ids, new), old, object_sites(out, old)))
        else:
            for c in cats:
                entity, n = out[c].pop(old)
                out[c][new] = (entity, n)
                done.append((c, old, new, entity, n))
    if problems:
        print("readability: refusing to rekey:")
        for pr in problems:
            print("  " + pr)
        return 1
    flat = lambda d: sorted((c, e, n) for c, rows in d.items() for _i, (e, n) in rows.items())       # noqa: E731
    same = flat(base_ids) == flat(out)
    if not same:                                                  # cannot happen by construction: a guard against a future edit
        print("readability: internal error: the rekey changed the multiset of rows")
        return 1
    write_identities(out)
    print("readability: rekeyed %d identity row(s) in %s:" % (len(done), MO.IDENTITIES))
    for c, old, new, entity, n in done:
        print("  %-18s %s -> %s  (owner %s, %d site(s))" % (c, old, new, entity, n))
    print("  proof: %d row(s) before, %d after; the multiset of (category, owner, count) is unchanged: %s; %s is not touched" % (
        len(flat(base_ids)), len(flat(out)), same, BASELINE.relative_to(REPO)))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--gate", action="store_true", help="exit 1 when a count rose above config/readability_baseline.json")
    ap.add_argument("--update", action="store_true", help="lower the baseline to the current counts (never raises)")
    ap.add_argument("--init", action="store_true", help="write the baseline from the current counts")
    ap.add_argument("--enum-base", default="HEAD", help="before revision for provisional literal conversions (default HEAD)")
    ap.add_argument("--adopt", metavar="CATEGORY[,CATEGORY]",
                    help="add NEW ratcheted categories (not in the baseline yet) at their current counts; refuses a category the baseline has")
    ap.add_argument("--write-docs", action="store_true", help="regenerate docs/readability.md")
    ap.add_argument("--list", metavar="CATEGORY", help="print the sites of one category")
    ap.add_argument("--accepted", action="store_true",
                    help="print config/magic_accepted.txt: every listed key with its reason, reviewer and the sites it covers (stale lines marked)")
    ap.add_argument("--unit", help="restrict --list / the table to one unit (repo-relative path)")
    ap.add_argument("--json", metavar="FILE", help="write the aggregate as JSON")
    ap.add_argument("--raw", metavar="FILE", help="save the merged raw AST records (re-aggregate with --from-raw)")
    ap.add_argument("--from-raw", metavar="FILE", help="aggregate saved raw records instead of parsing (refused when its stamp is not this tree's)")
    ap.add_argument("--allow-stale", action="store_true", help="with --from-raw: read a census whose stamp differs from the tree (a warning is printed)")
    ap.add_argument("--migrate-owners", action="store_true",
                    help="the ONE-TIME migration of the magic-key owners from the old first-site rule to the anchored rule (tools/magic_owner.py): recompute the old "
                         "baseline under the new rule, prove the site multiset and every total are unchanged, rewrite only the magic_key rows and write "
                         "config/readability_identities.txt. Refuses when the committed baseline is not the old rule's counts of this tree")
    ap.add_argument("--move-owners", nargs="+", metavar="KEY",
                    help="OWNER DRIFT MIGRATION: move the named magic keys, whose derived owner differs from the persisted one (the 'owner drift' warnings of --gate), to the "
                         "derived owner: their identity rows and the baseline magic_key rows of the two units / areas, nothing else; prints its proof, refuses when anything else "
                         "would move or a key has not drifted")
    ap.add_argument("--rekey", metavar="OLD=NEW", action="append",
                    help="RENAME MIGRATION (repeatable): rename an identity in config/readability_identities.txt, a magic key (a struct field or local that was renamed) or a tracked "
                         "object (`field:`/`data:`/`fn:`: a renamed struct type, a gp-spelled placeholder that got an address); requires the census to hold NEW with the same "
                         "site count as OLD had, never merges two identities, prints its proof")
    ap.add_argument("--migrate-census", action="store_true",
                    help="CENSUS CORRECTION (a measurement fix, once, on the tree the baseline was lowered on): recount the tree under the old and the new placeholder rule, prove only "
                         "the names the rule classifies move, list the newly counted objects, and write committed baseline + (new - old) and the new identity rows")
    ap.add_argument("-j", "--jobs", type=int, default=4)
    ap.add_argument("--only", default="", help="parse only units whose path contains this text")
    ap.add_argument("--no-vendor", action="store_true", help="skip the vendor appendix of --write-docs")
    ap.add_argument("--report", metavar="VERIFY_JSON", help="a tools/verify.py report: --write-docs then says where our tree keeps each missing retail unit")
    args = ap.parse_args(argv)

    t0 = time.time()
    res, errors = census(args)
    snap = snapshot(res)
    base = read_baseline()

    if args.list:
        for rel, text in sorted(res["sites"].get(args.list, [])):
            if args.unit and entity_of(rel) != args.unit:
                continue
            print("%s:%s" % (rel, text))
        return 0
    accepted, accepted_problems = read_magic_accepted()
    if args.accepted:
        return print_accepted(res, accepted, accepted_problems)
    if args.json:
        Path(args.json).write_text(json.dumps(res, indent=1, sort_keys=True), encoding="utf-8")
    ids = res.get("identities", {})
    base_ids, ids_problems = MO.read(REPO / MO.IDENTITIES)
    if args.migrate_owners:
        return migrate_owners(args, census_raw(args), snap, base)
    if args.migrate_census:
        return migrate_census(args, census_raw(args), base, base_ids)
    if args.move_owners:
        return move_drifted_owners(args, census_raw(args), base, base_ids)
    if args.rekey:
        return rekey(args.rekey, ids, base_ids)
    if args.init:
        write_baseline(snap)
        write_identities(ids)
        print("readability: wrote %s and %s" % (BASELINE.relative_to(REPO), MO.IDENTITIES))
        return 0
    if args.write_docs:
        vendor = None
        if not args.no_vendor and not args.from_raw:
            vraw, verr, _n = extract(args.jobs, args.only, vendor=True)
            vendor = {t: dict(c) for t, c in vendor_summary(vraw).items()}
            vl, vu = vendor_lines()
            for t in vendor:
                vendor[t]["lines"] = vl.get(t, 0)
                vendor[t]["units"] = vu.get(t, 0)
        DOC.write_text(render(res, base, vendor, retail_units_info(args.report)), encoding="utf-8", newline="")
        print("readability: wrote %s" % DOC.relative_to(REPO))
    print("readability: %d units, %s debt hours (%.0fs)" % (res["units"], fmt(round(hours(res["totals"]))), time.time() - t0))
    if accepted:
        print("readability: %d accepted key line(s) in %s cover %s keys / %s sites (informational, not debt)" % (
            len(accepted), MAGIC_ACCEPTED, fmt(res["totals"].get("magic_accepted_key", 0)), fmt(res["totals"].get("magic_accepted_site", 0))))
    for key, group, label, ratch in CATEGORIES:
        print("  %-26s %9s  %s" % (key, fmt(res["totals"].get(key, 0)), label))
    if args.unit:
        c = res["rows"].get(args.unit, {})
        print(json.dumps(c, indent=1, sort_keys=True))
    if args.adopt:
        if base is None:
            print("readability: no baseline yet: --init first")
            return 1
        try:
            keys = [k for k in args.adopt.split(",") if k]
            new = adopted(snap, base, keys)
            enum_keys = set(keys) & {PE.USES, PE.DEFS}
            if enum_keys:
                if enum_keys != {PE.USES, PE.DEFS} or not base_ids or ids_problems or res["tree"]["enum_problems"]:
                    raise ValueError("adopt both enum categories together on a clean registry and identities file")
                write_identities({**base_ids, **{k: ids.get(k, {}) for k in enum_keys}})
        except ValueError as exc:
            print("readability: %s" % exc)
            return 1
        write_baseline(new)
        print("readability: adopted %s into %s" % (args.adopt, BASELINE.relative_to(REPO)))
        return 0
    credits = {}
    if args.gate or args.update:
        entries, problems = args.enums
        if not base_ids and (ids.get(PE.DEFS) or (base or {}).get("totals", {}).get(PE.DEFS)):
            print(f"readability: missing {MO.IDENTITIES} for provisional constants")
            return 1
        if problems or ids_problems:
            for name, msg in problems:
                print(f"provisional: {name}: {msg}")
            for msg in ids_problems:
                print(f"{MO.IDENTITIES}: {msg}")
            return 1
        tree = txn.Tree(REPO)
        if PE.stage_index(tree, entries) and not args.update:
            print(f"stale {PE.INDEX}: run python tools/provisional.py enums")
            return 1
        if base is not None and base_ids is not None:
            try:
                credits = PE.credits(tree, entries, ids, base_ids, args.enum_base)
            except (ValueError, OSError) as exc:
                print(f"provisional conversion check: {exc}")
                return 1
            base = enum_caps(base, ids, base_ids, credits)
    if args.update:
        if base is None:
            print("readability: no baseline yet: --init first")
            return 1
        fails, warns, better = compare(snap, base, ids, base_ids, credits)
        if fails:
            print("readability: refusing to update, counts rose:")
            for f in fails[:40]:
                print("  " + f)
            return 1
        txn.Transaction(tree, [PE.INDEX]).commit()
        write_baseline(lowered(snap, base))
        write_identities(MO.lowered_ids(ids, base_ids) if base_ids is not None else ids)
        print("readability: baseline lowered (%d totals fell)" % len(better))
        return 0
    if args.gate:
        if base is None:
            print("readability gate: no config/readability_baseline.json (run --init)")
            return 1
        if errors:
            print("readability gate: %d unit(s) did not parse" % len(errors))
            return 1
        if accepted_problems:       # a malformed allowlist line is ignored by the census, so the counts would silently rise or stay: fail loudly
            print("readability gate: %s has %d problem(s):" % (MAGIC_ACCEPTED, len(accepted_problems)))
            for pr in accepted_problems:
                print("  " + pr)
            return 1
        fails, warns, better = compare(snap, base, ids, base_ids, credits)
        if base_ids is None:
            warns.append("%s is missing: the ratchet runs on counts only (no per-key / per-object identity); python tools/readability.py --migrate-owners adopts it" % MO.IDENTITIES)
        for key, kept, derived in res["tree"].get("magic_owner_drift", [])[:5]:
            warns.append("owner drift: %s is kept in %s, its declaration is now in %s (`--migrate-owners` moves it explicitly)" % (key, kept, derived))
        fails += ["provisional field offset: " + m for m in res["tree"].get("field_offset_problems", [])]
        for b in better:
            print("  better: " + b)
        for wn in warns[:15]:
            print("  warn:   " + wn)
        if len(warns) > 15:
            print("  warn:   ... %d more unit-level rises (the area/total check decides)" % (len(warns) - 15))
        if fails:
            print("\nreadability gate: %d count(s) rose above config/readability_baseline.json" % len(fails))
            for f in fails[:40]:
                print("  " + f)
            print("(`python tools/readability.py --list <category> --unit <path>` lists the sites)")
            return 1
        print("\nreadability gate: no count above the baseline")
    return 0


if __name__ == "__main__":
    sys.exit(main())
