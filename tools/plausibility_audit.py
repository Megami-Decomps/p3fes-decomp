#!/usr/bin/env python3
"""Flag function bodies that read like decompiler output rather than plausible source.

The Megami-Decomps matching rules (dds-decomp docs/CONTRIBUTING.md, "Matching
rules") credit a function only when plausible, ordinary C reproduces it: structs
for recurring layouts, real types, meaningful names, natural control flow. This
audit counts the constructs that rule excludes, per marked function:

  raw_offset    *(T *)((u8 *)p + 0x18), *(T *)(p + 0x18), p + 0x18 used as an address,
                including the address of a global: (u8 *)&gObj + 0x12a, (u8 *)gArr + 0x40
  sum_deref     a dereference of a pointer cast over a sum that holds a literal offset and anything else:
                *(T *)(g + i * 8 + 0x150), *(u32 *)((c << 2) + gArr + 0xb58), ((T *)(p + 0x20))->x. The raw_offset
                pattern sees only `base + 0x18`; this sees the same offset behind a stride, a shift or a
                global that is a plain integer (see sum_deref_sites). Never grandfathered.
  wide_sig      a u64/s64/long in the signature of a MATCH definition (return or parameter): the register-wide spelling a
                decompiler gives what it cannot name. Never grandfathered; a value that really is 64 bits wide is listed in
                config/wide_sig_allowlist.txt (see wide_sig_sites).
  fnptr_call    a call through a cast function pointer, `((void (*)(s32, void *))callback)(flag, data)` or
                `((void *(*)(u8, u32))rwGlobals.memFuncs.RwMalloc)(size, hint)`: the cast re-types the callee for this one call
                (an argument that is not widened, a result that is not narrowed) and hides that the callee's declared type
                is wrong. Declare the pointer (or the table field) with its real type. Never grandfathered; a reviewed
                site is listed in config/fnptr_call_allowlist.txt (see fnptr_call_sites).
  fnptr_cast    a function (or a local) cast to a callback type, `(KwlnTaskUpdateFunc)func_00183410`, `(void (*)())FldRc_ScaleAtomicMaterialColors`: the callee
                is defined with a type the API's callback type does not have, and the cast hides the difference at the one place the
                pointer is handed over. Give the callee the API's callback type (or the API the callee's), or list the function in
                config/fnptr_cast_allowlist.txt with the reason. Never grandfathered (see fnptr_cast_sites).
  argcast       (--argcast) a pointer cast, or a pointer/integer cast, on a call argument or a returned value: `f((DatUnit*)unit)` with a
                `u32 unit`, `return (NmContext*)task;`, `g((void*)0x44)`, `g((A*)b)` with a `B* b`. The cast makes one call compile
                against a callee whose declared type is not the value's; type the parameter, the local, the field or the callee. Exempt:
                a value-converting integer cast, NULL, and a `void *` viewed as a struct pointer. Never grandfathered; a reviewed cast
                is one line of config/argcast_allowlist.txt (file | function | cast | reason), the list may only shrink (see argcast_sites).
  byte_cursor   a byte-pointer local (u8/s8/char/void *) assigned a raw sum and dereferenced through a pointer cast:
                `entry = base + 8; entry += offset; v = *(u32 *)entry;`. Never grandfathered; runtime-data parsers are listed in
                config/byte_cursor_allowlist.txt (see byte_cursor_sites).
  word_work     (repo-level, always in --gate) a file-scope `u32 *gXxxWork`: a work pointer typed as a word pointer instead of the
                module's struct. Never grandfathered; reviewed in config/word_work_allowlist.txt (see word_work_decls).
  byte_index    a literal index over a byte cast of a typed object (or a void *): `((u8 *)panel)[0x17] = 0`; the same offset as
                byte_cursor/raw_offset one bracket pair away. Never grandfathered; reviewed byte-stream parsers are listed in
                config/byte_index_allowlist.txt (see byte_index_sites).
  steer_cast    a pointer cast applied straight to a cast through u8/char/void:
                *(float **)(u8 *)DAT_009571bc_abs. The inner cast exists only to hide the
                object's type from the compiler; give the object its real declaration
  flat_cursor   byteAddressAdd(...), MEMBER(...), (u8 *)base + i * stride
  typed_alias   #pragma alias / extern names like FUN_x_p, FUN_x_typed, FUN_x_i2f1
  ghidra_name   iVar1, uVar2, param_3, local_10, pauVar14, auStack_20, ...
  volatile      volatile qualifiers inside the body
  goto          goto statements (not counted: a `shared exit:` goto, and a reviewed `direct jump:` goto listed in
                config/goto_allowlist.txt)
  asm_hardreg   inline asm whose text names a GPR, $sp or $gp ($0 and VU $vfN/$viN
                are fine), directly or through a header helper that does, except a helper
                preceded by a `/* fixed-register idiom: ... */` note that names no stack,
                global or frame register (dds-decomp: "unless the SDK macro hard-codes them")
  asm_barrier   empty asm statement with operands (`asm("" : "+m"(x))`) used to
                steer allocation or ordering

  comma_expr    a comma operator in a body: (a = x, b = y), if ((t = p->a, t < n)), return a, b;
                or a statement `a = 1, b = 2;`. Call arguments, `for (...)` headers, declarators and
                initialisers are not comma operators. A first-party macro whose expansion holds one
                counts at each use. Never grandfathered.

With --rawaddr, also (see raw_address_hits; the file's own macros are expanded first):

  literal_deref *(T *)0x0083aa98, ((T *)0x0083aa98)[i], U32(0x0083a730) through a macro
  literal_ptr   an address in RAM cast to a pointer and held or passed on
  byte_offset   (u8 *)X + k, (char *)&X - k where X is a declared object of a non-byte type
  macro_raw     a raw_offset/steer_cast/flat_cursor that only appears after macro expansion

    python tools/plausibility_audit.py --report build/report.json [--since build/baseline.json]
        [--status MATCH] [--out build/plausibility.json]

With --since, only functions that are MATCH in --report but were not MATCH in
the older report are listed (i.e. what a session newly landed).

    python tools/plausibility_audit.py --gate     # CI / `ninja plausibility`
    python tools/plausibility_audit.py --gate --unions    # ... and the repo-level union gates (both passes)
    python tools/plausibility_audit.py --unions   # list the union findings, build/union_findings.json
    python tools/plausibility_audit.py --gate --pragmas   # ... and the pragma scope check (tools/pragma_scope.py)
    python tools/plausibility_audit.py --rwslots  # report only: pointer locals to rwGlobals.device members and
                                                  # second names of rwGlobals slots (D_009600A0_abs ...)

With --unions the unions of include/ and src/ are laid out and compared (see union_findings_of): an
integer and a pointer over the same bytes (int_ptr), a 64-bit integer over narrower or float members
(wide_int), a signed and an unsigned member of one width (sign_twin) are dual views of one field. A
union whose opening line carries a `tagged: <field>` block comment (members for different kinds of
object, chosen by that discriminant field) is exempt; the gate has no grandfathered list for them.
    python tools/plausibility_audit.py --rawaddr [--report build/verify.json]   # build/rawaddr_findings.json
    python tools/plausibility_audit.py --gate --rawaddr     # the gate with the raw-address checks

--gate needs no compiler or retail image: it reads the markers, treats every
first-party marker without NONMATCHING/STUB as a MATCH claim, and fails on a
flagged claim that is not in config/plausibility_grandfathered.txt (functions
that were already MATCH before the rule was enforced; that list only shrinks).
"""
import argparse
import json
import re
from collections import Counter, namedtuple
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]


def _byte_typedefs():
    """Names typedef'd to a byte type anywhere in the tree (`typedef u8 FooByte;`). A cast
    through such an alias steers codegen exactly like a cast through u8, so the patterns
    below treat them as byte types too."""
    names = set()
    pat = re.compile(r"\btypedef\s+(?:unsigned\s+char|signed\s+char|char|u8|s8)\s+(\w+)\s*;")
    for root in ("src", "include"):
        for path in (REPO / root).rglob("*.[ch]"):
            names.update(pat.findall(path.read_text(encoding="utf-8", errors="replace")))
    return names - {"u8", "s8", "char"}


BYTE_NAMES = r"u8|s8|char|unsigned\s+char" + "".join("|" + re.escape(n) for n in sorted(_byte_typedefs()))
# Same as verify.MARKER_RE: no word boundary, so `// FUN_xxxxxxxx_y2` style markers are seen too.
MARK = re.compile(r"^\s*//\s*FUN_([0-9A-Fa-f]{8})")
PATTERNS = {
    # `&` and member/index chains are allowed on the base so that the address of a global
    # (`(u8 *)&gGlobalWork + 0x12a`, `(u8 *)gTable[2].name + 0x10`) is seen like a pointer local.
    "raw_offset": re.compile(r"\*\s*\(\s*[A-Za-z_][\w\s]*\*+\s*\)\s*\(\s*(?:\([^()]*\*\s*\)\s*)?&?\s*[A-Za-z_]\w*(?:->\w+|\.\w+|\[[^\]]*\])*\s*\+\s*(?:0x[0-9A-Fa-f]+|\d+)\s*\)"
                             r"|\(\s*(?:const\s+|volatile\s+)*(?:" + BYTE_NAMES + r"|void|int|u32|s32)\s*(?:const\s*)?\*\s*\)\s*&?\s*[A-Za-z_]\w*(?:->\w+|\.\w+|\[[^\]]*\])*\s*[-+]\s*0x[0-9A-Fa-f]+"),
    # (T *)(u8 *)x: a cast whose only job is to steer codegen by hiding x's declared type.
    "steer_cast": re.compile(r"\(\s*[A-Za-z_][\w\s]*\*+\s*\)\s*\(*\s*\(\s*(?:const\s+|volatile\s+)*(?:" + BYTE_NAMES + r"|void)\s*(?:const\s*)?\*\s*\)\s*[&A-Za-z_(]"),
    # The last alternative is pointer arithmetic done in an integer: (T *)((u32)p + stride).
    "flat_cursor": re.compile(r"\bbyteAddressAdd\s*\(|\bMEMBER\s*\(|\(\s*(?:" + BYTE_NAMES + r")\s*\*\s*\)\s*\w+\s*\+\s*\w+\s*\*\s*(?:0x[0-9A-Fa-f]+|\d+)"
                              # ... also behind literal terms and with a parenthesised factor: (u8 *)gWork + 0xe20 + (index) * 0x510
                              r"|\(\s*(?:" + BYTE_NAMES + r")\s*\*\s*\)\s*[A-Za-z_]\w*(?:->\w+|\.\w+)*\s*\+(?:\s*(?:0x[0-9A-Fa-f]+|\d+)\s*\+)*\s*(?:[A-Za-z_]\w*|\([^()]*\))\s*\*\s*(?:0x[0-9A-Fa-f]+|\d+)"
                              r"|\(\s*[A-Za-z_][\w\s]*\*+\s*\)\s*\(\s*\(\s*(?:u32|s32|int|unsigned\s+int|unsigned|long|unsigned\s+long|uintptr_t)\s*\)\s*&?[A-Za-z_][\w.\->\[\]]*\s*[-+]"
                              # ... and with the integer-cast pointer second: (T *)(offset + (s32)p). MWCC emits
                              # base-first addu for every typed spelling (p + off, off + p, &p[i]), so where retail
                              # adds offset-first the integer form is the measured original idiom; it is allowed
                              # only with a same-line `addu order:` comment recording that measurement.
                              r"|\(\s*[A-Za-z_][\w\s]*\*+\s*\)\s*\([^;()]*[-+]\s*\(\s*(?:u32|s32|int|unsigned\s+int|unsigned|long|unsigned\s+long|uintptr_t)\s*\)\s*&?[A-Za-z_][\w.\->\[\]]*\s*\)(?![^\n]*addu order:)"),
    # A word/halfword array indexed by a byte offset divided by the element size,
    # `work[0xb4 / 4]`: a raw offset spelled as an index (the object needs its struct).
    "offset_index": re.compile(r"\[\s*0x[0-9A-Fa-f]+\s*/\s*(?:2|4|8|16|sizeof\s*\([^()]*\))\s*\]"),
    "typed_alias": re.compile(r"\b(?:FUN|func)_[0-9A-Fa-f]{8}_\w+"),
    "ghidra_name": re.compile(r"\b(?:[a-z]{1,3}Var\d+|param_\d+|local_[0-9a-f]+|[a-z]{1,3}Stack_[0-9a-f]+|pa[a-z]{0,2}Var\d+|unaff_\w+|extraout_\w+|in_\w+_lo)\b"),
    # `__asm__ volatile (...)` in a VU0/COP2 helper is not a volatile object.
    "volatile": re.compile(r"(?<!asm)(?<!asm )(?<!__)\bvolatile\b(?!\s*\()"),
    # A single forward goto to a shared exit is allowed when its line carries a measured
    # `/* shared exit: ... */` note (Megami rule: plain returns or flags measurably differ).
    # A goto to a second label is counted here and taken off again by reviewed_jumps() only when its line carries a
    # `/* direct jump: ... */` note AND config/goto_allowlist.txt lists (file, function, label).
    "goto": re.compile(r"\bgoto\b(?![^\n]*shared exit:)"),
    # An empty asm statement used as a register/memory barrier steers codegen.
    # dds-decomp allows a localized constraint only with recorded compiler
    # evidence and independent review; the gate treats it as a claim to review.
    "asm_barrier": re.compile(r"\b(?:__asm__|asm)\s*(?:volatile\s*|__volatile__\s*)?\(\s*\"\"\s*:"),
}


def bodies(path):
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    marks = [(i, m.group(1).lower()) for i, l in enumerate(lines) for m in [MARK.match(l)] if m]
    for n, (i, addr) in enumerate(marks):
        j = marks[n + 1][0] if n + 1 < len(marks) else len(lines)
        yield addr, i + 1, "\n".join(lines[i:j])


THIRD_PARTY = ("src/rw/", "src/cri/", "src/sce/", "src/lib/", "src/libc_core.c", "src/crt0.c",
               "src/libcdvd.c")
GRANDFATHERED = REPO / "config" / "plausibility_grandfathered.txt"


# dds-decomp allows instruction-emitting asm only for COP2/VU0/MMI operations C
# cannot express, with compiler-allocated operands. A literal GPR, $sp or $gp
# in the asm text pins allocation or a stack slot by hand.
ASM_KEY = re.compile(r"\b(?:__asm__|asm)\b")
ASM_STR = re.compile(r'"((?:[^"\\]|\\.)*)"')
ASM_GPR = re.compile(r"\$(?:[1-9]|[12][0-9]|3[01]|sp|gp|fp|ra|at|[vatsk][0-9])\b")
HELPER_DEF = re.compile(r"^\s*(?:static\s+)?(?:inline\s+|__inline\s+)+[\w\s\*]*?\b(\w+)\s*\(", re.M)
_HARDREG_HELPERS = None


def asm_hardreg_lines(text):
    lines, n, in_asm = text.splitlines(), 0, 0
    for line in lines:
        if ASM_KEY.search(line):
            in_asm = 12  # asm statements span a few lines of string literals
        if in_asm:
            in_asm -= 1
            if any(ASM_GPR.search(s) for s in ASM_STR.findall(line)):
                n += 1
    return n


# dds-decomp's rule: COP2/MMI asm takes its operands from C "unless the SDK macro hard-codes
# them". A shared include/ helper that reproduces such a fixed-register idiom is allowed when
# its definition is preceded by a `/* fixed-register idiom: <retail pattern; measured floor> */`
# comment and its asm names only scratch GPRs: never the stack, global, frame pointer or $ra.
FIXED_IDIOM = re.compile(r"fixed-register idiom:")
ASM_FRAME_REG = re.compile(r"\$(?:sp|gp|fp|ra|29|28|30|31)\b")


def _fixed_idiom_helper(text, start, end):
    head = text[max(0, start - 600):start]
    tail = head[head.rfind("}") + 1:] if "}" in head else head  # only the comment block above this definition
    if not FIXED_IDIOM.search(tail):
        return False
    body = text[start:end]
    return not any(ASM_FRAME_REG.search(s) for s in ASM_STR.findall(body))


def hardreg_helpers():
    """Names of inline helpers in include/ whose asm names a GPR/$sp/$gp, except approved
    fixed-register idiom helpers (see FIXED_IDIOM)."""
    global _HARDREG_HELPERS
    if _HARDREG_HELPERS is None:
        _HARDREG_HELPERS = set()
        for path in (REPO / "include").rglob("*.h"):
            text = path.read_text(encoding="utf-8", errors="replace")
            defs = list(HELPER_DEF.finditer(text))
            for k, m in enumerate(defs):
                end = defs[k + 1].start() if k + 1 < len(defs) else len(text)
                if asm_hardreg_lines(text[m.start():end]) and not _fixed_idiom_helper(text, m.start(), end):
                    _HARDREG_HELPERS.add(m.group(1))
    return _HARDREG_HELPERS


def unit_text(path):
    """The text the compiler sees for PATH's declarations: the whole unit (the file and the
    `#include "x.c"` parts of its unit, tools/srcunits.py). A part uses the aliases and macros
    its unit declares, and the unit uses the ones its parts declare."""
    import sys
    sys.path.insert(0, str(REPO / "tools"))
    import srcunits
    files = srcunits.unit_files(srcunits.unit_of(Path(path)))
    return "\n".join(f.read_text(encoding="utf-8", errors="replace") for f in files)


def scan(path, rawaddr=False, evidence=None, callcast=False, puns=False, launder=False, argcast=False):
    """-> {addr: hits} for one file's marked bodies. With RAWADDR the raw-address checks
    (raw_address_hits) are included."""
    found = {}
    helpers = hardreg_helpers()
    helper_call = re.compile(r"\b(?:" + "|".join(map(re.escape, sorted(helpers))) + r")\s*\(") if helpers else None
    # `#pragma alias X_abs X` is inert in mwcc: X_abs is just a second extern for the same
    # retail object with a different declared type (array, function pointer, ...), chosen to
    # steer addressing or argument widths. A use of such a name is a per-call typed alias.
    src_text = unit_text(path)
    aliases = {a for a, b in PRAGMA_ALIAS.findall(src_text) if a != b and not TYPED_ALIAS_NAME.match(a)}
    alias_use = re.compile(r"\b(?:" + "|".join(map(re.escape, sorted(aliases))) + r")\b") if aliases else None
    macros = flagged_macros(path)
    if alias_use:  # a macro that expands to an alias name hides the alias the same way
        for m in MACRO_DEF.finditer(src_text):
            n = len(alias_use.findall(m.group(3)))
            if n:
                hits = dict(macros.get(m.group(1), {}))
                hits["typed_alias"] = hits.get("typed_alias", 0) + n
                macros[m.group(1)] = hits
    macro_call = re.compile(r"\b(" + "|".join(map(re.escape, sorted(macros))) + r")\s*\(") if macros else None
    is_type, comma_macs = known_type(path), comma_macros(path)
    try:
        rel_path = path.relative_to(REPO).as_posix()
    except ValueError:                      # a scratch file outside the tree (tests)
        rel_path = path.as_posix()
    pun_macro_use = None
    pun_decls = pun_declarations(path) if puns else None
    if puns:
        pm = pun_macros(path)
        if pm:
            pun_macro_use = (pm, re.compile(r"\b(" + "|".join(map(re.escape, sorted(pm))) + r")\s*\("))
    callcast_use = None
    if callcast:
        cast_names = self_call_cast_macros(unit_text(path))
        if cast_names:
            callcast_use = re.compile(r"\b(?:" + "|".join(map(re.escape, sorted(cast_names))) + r")\s*\(")
    for addr, _line, window in bodies(path):
        text = function_extent(window)
        hits = {k: len(p.findall(text)) for k, p in PATTERNS.items()}
        if hits["goto"]:
            hits["goto"] -= reviewed_jumps(text, rel_path, addr)
        hits["asm_hardreg"] = asm_hardreg_lines(text) + (len(helper_call.findall(text)) if helper_call else 0)
        if alias_use:
            n = len(alias_use.findall(_blank_comments(text)))
            if n:
                hits["typed_alias"] = hits.get("typed_alias", 0) + n
        if macro_call:
            for name in macro_call.findall(_blank_comments(text)):
                for k, v in macros[name].items():
                    hits[k] = hits.get(k, 0) + v
        hits["comma_expr"] = comma_count(text, is_type) + comma_macro_uses(_blank_comments(text), comma_macs)
        hits["sum_deref"] = sum_deref_count(_blank_comments(text), rel_path, addr)
        hits["byte_cursor"] = byte_cursor_count(_blank_comments(text), rel_path, addr)
        hits["byte_index"] = byte_index_count(_blank_comments(text), rel_path, addr, path)
        hits["wide_sig"] = wide_sig_count(text, rel_path, addr)
        hits["fnptr_call"] = fnptr_call_count(_blank_comments(text), rel_path, addr)
        hits["fnptr_cast"] = fnptr_cast_count(_blank_comments(text), rel_path, addr)
        if callcast_use:
            n = len(callcast_use.findall(_blank_comments(text)))
            if n:
                hits["self_call_cast"] = n
        if launder:
            n = launder_count(text, rel_path, addr)
            if n:
                hits["launder"] = n
        if argcast:
            n = argcast_count(_blank_comments(text), rel_path, addr, path)
            if n:
                hits["argcast"] = n
        if puns:
            n = pun_count(text, rel_path, addr, pun_decls)
            if pun_macro_use:
                n += sum(pun_macro_use[0][name] for name in pun_macro_use[1].findall(_blank_comments(text)))
            if n:
                hits["pun"] = n
        if rawaddr:
            ev = [] if evidence is not None else None
            hits.update(raw_address_hits(text, path, ev))
            if ev:
                evidence[addr] = ev
        found[addr] = {k: v for k, v in hits.items() if v}
    return found


VENDOR_HEADERS = ("rw/", "cri/", "cri_", "sce/", "libm.h")
PRAGMA_ALIAS = re.compile(r"^[ \t]*#[ \t]*pragma[ \t]+alias[ \t]+(\w+)[ \t]+(\w+)", re.M)
TYPED_ALIAS_NAME = re.compile(r"(?:FUN|func)_[0-9A-Fa-f]{8}_\w+$")  # already counted by its own pattern
MACRO_DEF = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+)\(([^)]*)\)((?:[^\n]*\\\n)*[^\n]*)", re.M)

# `#define F(...) ((T (*)(...))F)(__VA_ARGS__)`: every call of F becomes an unprototyped call
# through a cast function pointer, so the callee's real prototype is invisible at the call site.
# That is a per-call ABI cast in macro form - banned in a MATCH like `#pragma alias`, which mwcc
# also ignores. Only the unit's own macros count: a header macro is the header's business.
def self_call_cast_macros(text):
    """Names of the unit-local macros that call their own name through a function-pointer cast."""
    out = set()
    for m in MACRO_DEF.finditer(text):
        name, body = m.group(1), m.group(3)
        if not re.search(r"\(\s*\*\s*\)\s*\(", body):                 # a (*)(...) cast
            continue
        if re.search(r"\b" + re.escape(name) + r"\s*\)\s*\(", body):  # ... NAME)(args)
            out.add(name)
    return out
_HEADER_MACROS = None


def _macro_hits(text):
    out = {}
    for m in MACRO_DEF.finditer(text):
        body = m.group(3)
        hits = {k: len(p.findall(body)) for k, p in PATTERNS.items()}
        hits = {k: v for k, v in hits.items() if v}
        if hits:
            out[m.group(1)] = hits
    return out


def flagged_macros(path):
    """Function-like macros (in this file or any header) whose expansion contains a flagged
    construct. A use of one inside a body counts as that construct: wrapping
    `*(u16 *)((u8 *)(p) + (o))` in BR_U16(p, o) does not make the access typed."""
    global _HEADER_MACROS
    if _HEADER_MACROS is None:
        _HEADER_MACROS = {}
        for h in (REPO / "include").rglob("*.h"):
            rel = h.relative_to(REPO / "include").as_posix()
            if rel.startswith(VENDOR_HEADERS):
                continue  # SDK macros (rwLLLinkGetData, RWPLUGINOFFSET) are the vendor's API
            _HEADER_MACROS.update(_macro_hits(h.read_text(encoding="utf-8", errors="replace")))
    out = dict(_HEADER_MACROS)
    out.update(_macro_hits(unit_text(path)))
    return out


def _blank_comments(text, strings=True):
    """Replace comments (and, unless strings=False, string/char literals) with spaces,
    keeping offsets and newlines."""
    out, i, n = list(text), 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j += 1
            if not strings:
                i = j
                continue
        else:
            i += 1
            continue
        for k in range(i, min(j, n)):
            if out[k] != "\n":
                out[k] = " "
        # E.5a: a measured `addu order:` note survives as a bare tag (offsets kept, prose
        # dropped) so the flat_cursor pattern can see it on the same line.
        for note in (ADDU_NOTE, EXIT_NOTE, JUMP_NOTE):
            if text.startswith("/*", i) and note in text[i:j] and j - i >= len(note):
                out[i:i + len(note)] = note
                break
        i = j
    return "".join(out)


ADDU_NOTE = "addu order:"
EXIT_NOTE = "shared exit:"
JUMP_NOTE = "direct jump:"

# Reviewed direct jumps. b210 never threads a jump (tools/jump_thread_lab.py), so a branch that retail takes from inside
# one region straight into another is a jump the source wrote. Where no structured form reproduces it and it needs a label
# of its own, the goto is reviewed site by site in config/goto_allowlist.txt:
#
#   file | FUN address | label | reason
#
# Only `goto LABEL;` followed on the same line by a `/* direct jump: ... */` note, in the listed function of the listed
# file, to the listed label, is taken off the goto count, and only one such goto per entry (a second site to the same
# label fails). Anything else still fails: an unlisted function or label, a
# missing note, a note on another line, a goto in an unmarked helper.
GOTO_ALLOWLIST = REPO / "config" / "goto_allowlist.txt"
DIRECT_JUMP = re.compile(r"\bgoto[ \t]+([A-Za-z_]\w*)[ \t]*;[ \t]*" + re.escape(JUMP_NOTE))
_GOTO_CACHE = {}


def _goto_allowlist():
    if "allow" not in _GOTO_CACHE:
        rows = set()
        if GOTO_ALLOWLIST.is_file():
            for line in GOTO_ALLOWLIST.read_text(encoding="utf-8").splitlines():
                if line.strip() and not line.startswith("#"):
                    parts = [x.strip() for x in line.split("|")]
                    if len(parts) >= 4 and parts[3]:
                        rows.add((parts[0], parts[1].lower(), parts[2]))
        _GOTO_CACHE["allow"] = rows
    return _GOTO_CACHE["allow"]


def goto_allowed(rel, key, label):
    return (rel, key.lower(), label) in _goto_allowlist()


def reviewed_jumps(text, rel, key):
    """How many gotos of a marked function's extent TEXT (comments blanked, note tags kept) are reviewed direct jumps: one per
    list entry (a second `goto L;` to the same listed label still counts, so an entry reviews one site, not the label)."""
    return len({m.group(1) for m in DIRECT_JUMP.finditer(text) if goto_allowed(rel, key, m.group(1))})


def function_extent(window):
    """The marked function itself: from the marker through the closing brace of the first
    function definition in the window, comments blanked (string literals kept for the asm
    scan). Declarations, pragmas and prose between that brace and the next marker belong to
    no function and are not that function's code; helpers defined there are audited on their
    own (preamble_helpers). Falls back to the whole window when no definition is found."""
    text = _blank_comments(window, strings=False)
    plain = _blank_comments(window)
    depth, last = 0, 0
    for i, c in enumerate(plain):
        if c == "{":
            if depth == 0:
                m = DEF_HEAD.search(plain[last:i])
                if m and m.group(1) not in NOT_FUNC:
                    d, j = 0, i
                    while j < len(plain):
                        if plain[j] == "{":
                            d += 1
                        elif plain[j] == "}":
                            d -= 1
                            if d == 0:
                                return text[:j + 1]
                        j += 1
                    return text
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                last = i + 1
        elif c == ";" and depth == 0:
            last = i + 1
    return text


DEF_HEAD = re.compile(r"\b([A-Za-z_]\w*)\s*\((?:[^()]|\([^()]*\))*\)\s*$", re.S)
NOT_FUNC = {"if", "for", "while", "switch", "return", "sizeof"}


def unmarked_defs(path):
    """-> [(name, body)] for every function definition in the file that is not the first
    definition after a `// FUN_xxxxxxxx` marker: inline/static helpers anywhere in the file,
    whether in the preamble or inside another function's marker window."""
    raw = path.read_text(encoding="utf-8", errors="replace")
    text = _blank_comments(raw)
    marks = [m.start() for m in re.finditer(r"^[ \t]*//[ \t]*FUN_[0-9A-Fa-f]{8}", raw, re.M)]
    defs, depth, last, i = [], 0, 0, 0
    while i < len(text):
        c = text[i]
        if c == "{":
            if depth == 0:
                head = text[last:i]
                m = DEF_HEAD.search(head)
                if (m and m.group(1) not in NOT_FUNC
                        and "=" not in head[:m.start()].split("\n")[-1]
                        and not head.lstrip().startswith("#")):
                    j, d = i, 0
                    while j < len(text):
                        if text[j] == "{":
                            d += 1
                        elif text[j] == "}":
                            d -= 1
                            if d == 0:
                                break
                        j += 1
                    defs.append((last + m.start(), m.group(1), raw[last + m.start():j + 1]))
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                last = i + 1
        elif c == ";" and depth == 0:
            last = i + 1
        elif c == "#" and depth == 0 and (i == 0 or text[i - 1] == "\n"):
            # a preprocessor line ends whatever came before it and is no part of what follows: the definition after a
            # `#define` / `#pragma` line starts after the directive (and its backslash continuations), or its head would begin
            # with the `#` and the definition would be skipped as a macro
            j = i
            while j < len(text):
                end = text.find("\n", j)
                end = len(text) if end < 0 else end
                if not text[j:end].rstrip().endswith(chr(92)):
                    break
                j = end + 1
            nl = text.find("\n", j)
            last = len(text) if nl < 0 else nl
            i = last
            continue
        i += 1
    marked = set()
    for mpos in marks:
        nxt = next((d for d in defs if d[0] > mpos), None)
        if nxt is not None:
            marked.add(nxt[0])
    return [(name, body) for pos, name, body in defs if pos not in marked]


def preamble_helpers(path, rawaddr=False, evidence=None, puns=False, launder=False, argcast=False):
    """-> {"inline:<file>:<name>": hits} for unmarked helper definitions anywhere in a
    file. A helper the compiler inlines has no retail window of its own, but its body is
    still emitted into the MATCH functions that call it, so it must be plausible too;
    moving a raw body out of a marker window, or into a NONMATCHING one, must not hide it
    from the gate. (The name predates the extension beyond the preamble.)"""
    rel = path.relative_to(REPO).as_posix()
    out = {}
    defs = unmarked_defs(path)
    is_type, comma_macs = (known_type(path), comma_macros(path)) if defs else (None, None)
    for name, body in defs:
        hits = {kk: len(p.findall(body)) for kk, p in PATTERNS.items()}
        hits["asm_hardreg"] = asm_hardreg_lines(body)
        hits["comma_expr"] = comma_count(body, is_type) + comma_macro_uses(_blank_comments(body), comma_macs)
        hits["sum_deref"] = sum_deref_count(_blank_comments(body), rel, f"inline:{rel}:{name}")
        hits["byte_cursor"] = byte_cursor_count(_blank_comments(body), rel, f"inline:{rel}:{name}")
        hits["byte_index"] = byte_index_count(_blank_comments(body), rel, f"inline:{rel}:{name}", path)
        if launder:
            hits["launder"] = launder_count(_blank_comments(body, strings=False), rel, f"inline:{rel}:{name}")
        if argcast:
            hits["argcast"] = argcast_count(_blank_comments(body, strings=False), rel, f"inline:{rel}:{name}", path)
        if puns:
            hits["pun"] = pun_count(_blank_comments(body, strings=False), rel, f"inline:{rel}:{name}", pun_declarations(path))
        if rawaddr:
            ev = [] if evidence is not None else None
            hits.update(raw_address_hits(_blank_comments(body, strings=False), path, ev))
            if ev:
                evidence[f"inline:{rel}:{name}"] = ev
        hits = {kk: v for kk, v in hits.items() if v}
        if hits:
            out[f"inline:{rel}:{name}"] = hits
    return out


def claimed_flagged(rawaddr=False, third_party=False, evidence=None, callcast=False, puns=False, launder=False, argcast=False):
    """First-party functions whose marker claims a match (no NONMATCHING/STUB tag)
    and whose body has a flagged construct, plus flagged inline helpers in a file's
    preamble. Needs no compiler or retail input. RAWADDR adds the raw-address checks;
    THIRD_PARTY also visits the vendor trees the gate leaves alone."""
    out = {}
    for path in sorted((REPO / "src").rglob("*.c")):
        rel = path.relative_to(REPO).as_posix()
        if rel.startswith(THIRD_PARTY) and not third_party:
            continue
        lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
        tags = {m.group(1).lower(): l for l in lines for m in [MARK.match(l)] if m}
        for addr, hits in scan(path, rawaddr, evidence, callcast, puns, launder, argcast).items():
            tag = tags.get(addr, "")
            if hits and "NONMATCHING" not in tag and "STUB" not in tag:
                out[addr] = (rel, hits)
        for key, hits in preamble_helpers(path, rawaddr, evidence, puns, launder, argcast).items():
            out[key] = (rel, hits)
    global BYTE_CURSOR_SCANNED, BYTE_INDEX_SCANNED, ARGCAST_SCANNED
    BYTE_CURSOR_SCANNED = True
    BYTE_INDEX_SCANNED = True
    ARGCAST_SCANNED = bool(argcast) and not third_party
    return out


# ---------------------------------------------------------------------------------------------
# Raw-address access (--rawaddr). The regex patterns above see a literal spelling; these checks
# see what the spelling means, after the file's own macros are expanded:
#
#   literal_deref  *(T *)0x0083aa98, ((T *)0x0083aa98)[i], ((T *)0x0083aa98)->f, and the same through
#                  any macro whose expansion casts its parameter to a pointer (U32(0x0083a730))
#   literal_ptr    an in-image address literal cast to a pointer and not dereferenced on the spot
#                  (HFoo *p = (HFoo *)0x0083a730; f((void *)0x00957100)): the object has an address,
#                  so declare it
#   byte_offset    (u8 *)X + k, (char *)&X - k, (u8 *)X.f[i] + k where X is a declared object of a
#                  non-byte type: a field offset or an element stride spelled in bytes over an
#                  object that has a type
#
# An address is "in image" when it is inside EE RAM below the top of the 32 MB (0x00100000 to
# 0x02000000): hardware registers (0x1000xxxx), the scratchpad (0x7000xxxx) and the uncached
# aliases are real addresses a program may name. Offsets over a void * or a byte buffer are
# ordinary buffer arithmetic and are not flagged; neither is an offset over an integer variable.

IMAGE_LO, IMAGE_HI = 0x00100000, 0x02000000
_TOKEN = re.compile(r"""[ \t\r\n]*(?:
    (?P<id>[A-Za-z_]\w*)
  | (?P<num>0[xX][0-9A-Fa-f]+[uUlL]*|\d+[uUlL]*)
  | (?P<str>"(?:[^"\\\n]|\\.)*"|'(?:[^'\\\n]|\\.)*')
  | (?P<op>->|<<=|>>=|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|[^\s]))""", re.X)
_QUALIFIERS = {"const", "volatile", "unsigned", "signed"}
_NOT_AFTER_UNARY = {"return", "case", "else", "do", "goto", "sizeof", "typeof"}
_INT_NAMES = {"u8", "s8", "u16", "s16", "u32", "s32", "u64", "s64", "int", "unsigned", "signed", "short",
              "long", "char", "uintptr_t", "intptr_t", "size_t", "ptrdiff_t", "const", "volatile"}
_PLAIN_SCALARS = {"u16", "s16", "u32", "s32", "u64", "s64", "int", "unsigned", "signed", "short", "long",
                  "uintptr_t", "intptr_t", "size_t", "f32", "float", "f64", "double", "bool", "BOOL"}
_RAW_MACRO = re.compile(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)(\(([^)]*)\))?[ \t]*((?:[^\n]*\\\n)*[^\n]*)", re.M)
_DECL = re.compile(r"(?<![\w.>$])((?:(?:unsigned|signed|const|static|extern|struct|union|enum|volatile|register)\s+)*"
                   r"[A-Za-z_]\w*)(\s*\*+\s*|\s+)([A-Za-z_]\w*)\s*((?:\[[^\]\n]*\]\s*)*)(?=[;=,)])")
_NOT_TYPE = {"return", "else", "case", "goto", "sizeof", "do", "if", "while", "for", "switch", "typedef", "define"}
_RAW_INDEX = {}


def tokenize(text):
    """Tokens of C text (preprocessor lines dropped; comments should already be blanked)."""
    text = re.sub(r"^[ \t]*#[^\n]*(?:\\\n[^\n]*)*", "", text, flags=re.M)
    out, pos, n = [], 0, len(text)
    while pos < n:
        m = _TOKEN.match(text, pos)
        if not m or m.end() == pos:
            break
        pos = m.end()
        out.append(m.group(m.lastgroup))
    return out


def _is_ident(tok):
    return bool(tok) and (tok[0].isalpha() or tok[0] == "_")


def _is_num(tok):
    return bool(tok) and tok[0].isdigit()


def _int_value(tok):
    try:
        return int(tok.rstrip("uUlL"), 0)
    except ValueError:
        return None


def _in_image(tok):
    v = _int_value(tok) if _is_num(tok) else None
    # the cached (0x80...), uncached (0xA0..., 0x20...) and accelerated (0x30...) aliases of RAM count
    return v is not None and IMAGE_LO <= (v & 0x1FFFFFFF) < IMAGE_HI


def parse_cast(toks, i):
    """(index of the closing paren, type words, stars) when toks[i] opens `(type *...*)`."""
    n = len(toks)
    if toks[i] != "(" or (i and toks[i - 1] == "sizeof"):
        return None
    j, words = i + 1, []
    while j < n and _is_ident(toks[j]):
        words.append(toks[j])
        j += 1
    k = j
    while k < n and toks[k] == "*":
        k += 1
    if not words or k == j or k >= n or toks[k] != ")":
        return None
    return k, words, k - j


def _match_close(toks, i):
    """Index of the paren/bracket that closes the opener at toks[i] (or len(toks))."""
    open_, close = toks[i], {"(": ")", "[": "]", "{": "}"}[toks[i]]
    depth = 0
    for j in range(i, len(toks)):
        if toks[j] == open_:
            depth += 1
        elif toks[j] == close:
            depth -= 1
            if depth == 0:
                return j
    return len(toks)


def _macro_defs(text):
    """{name: (params or None, body tokens)} for the #defines in TEXT."""
    out = {}
    for m in _RAW_MACRO.finditer(text):
        body = _blank_comments(m.group(4).replace("\\\n", " "))
        params = None
        if m.group(2) is not None:
            params = [p.strip() for p in m.group(3).split(",") if p.strip()]
        out[m.group(1)] = (params, tokenize(body))
    return out


def _has_ptr_cast(toks):
    return any(toks[i] == "(" and parse_cast(toks, i) for i in range(len(toks)))


def _expandable(defs):
    """The macros worth expanding: object-like ones that are an in-image address, and any macro whose
    body casts to a pointer or uses a macro that does."""
    keep = set()
    for name, (params, body) in defs.items():
        flat = [t for t in body if t not in "()"]
        if params is None and len(flat) == 1 and _in_image(flat[0]):
            keep.add(name)
        elif _has_ptr_cast(body):
            keep.add(name)
    changed = True
    while changed:
        changed = False
        for name, (params, body) in defs.items():
            if name not in keep and any(t in keep and t != name for t in body):
                keep.add(name)
                changed = True
    return {n: defs[n] for n in keep}


def _macro_set(path):
    """The expandable macros visible to PATH's unit: its own, then the non-vendor headers'."""
    key = str(path)
    if key not in _RAW_INDEX:
        defs = {}
        if "headers" not in _RAW_INDEX:
            heads = {}
            decls = {}
            for h in (REPO / "include").rglob("*.h"):
                rel = h.relative_to(REPO / "include").as_posix()
                text = h.read_text(encoding="utf-8", errors="replace")
                if not rel.startswith(VENDOR_HEADERS):
                    heads.update(_macro_defs(text))
                _index_decls(_blank_comments(text), decls)
            _RAW_INDEX["headers"], _RAW_INDEX["header_decls"] = heads, decls
        defs.update(_RAW_INDEX["headers"])
        text = unit_text(path)
        defs.update(_macro_defs(text))
        unit_decls, unit_ret = {}, {}
        _index_decls(_blank_comments(text), unit_decls)
        _index_returns(_blank_comments(text), unit_ret)
        _RAW_INDEX[key] = (_expandable(defs), unit_decls, unit_ret)
    return _RAW_INDEX[key]


def _index_decls(text, into):
    """name -> [(base type, is pointer, is array)] for every declaration-looking statement in TEXT
    (globals, struct members, locals and parameters alike)."""
    for m in _DECL.finditer(text):
        words = m.group(1).split()
        base = words[-1]
        if words[0] in _NOT_TYPE or base in _NOT_TYPE:
            continue
        into.setdefault(m.group(3), []).append((base, "*" in m.group(2), "[" in m.group(4)))


def expand(toks, macros, depth=0, active=()):
    """TOKS with every use of an expandable macro replaced by its body (arguments substituted)."""
    out, i, n = [], 0, len(toks)
    while i < n:
        t = toks[i]
        d = macros.get(t) if _is_ident(t) and t not in active and depth < 6 else None
        if d is None:
            out.append(t)
            i += 1
            continue
        params, body = d
        if params is None:
            out.extend(expand(body, macros, depth + 1, active + (t,)))
            i += 1
            continue
        if i + 1 >= n or toks[i + 1] != "(":
            out.append(t)
            i += 1
            continue
        close = _match_close(toks, i + 1)
        args, cur, level = [], [], 0
        for a in toks[i + 2:close]:
            if a in "([{":
                level += 1
            elif a in ")]}":
                level -= 1
            if a == "," and level == 0:
                args.append(cur)
                cur = []
            else:
                cur.append(a)
        if cur or args:
            args.append(cur)
        if len(args) != len(params):
            out.append(t)
            i += 1
            continue
        sub = dict(zip(params, args))
        body_out = []
        for b in body:
            body_out.extend(["("] + sub[b] + [")"] if b in sub else [b])
        out.extend(expand(body_out, macros, depth + 1, active + (t,)))
        i = close + 1
        if len(out) > 20000:
            break
    return out


def _deref_context(toks, i, end):
    """True when the pointer produced by the cast at toks[i], whose operand ends at toks[end - 1], is
    dereferenced right there: `*(T *)x`, `((T *)x)[i]`, `((T *)x)->f`."""
    p = i - 1
    while p >= 0 and toks[p] == "(":
        p -= 1
    if p >= 0 and toks[p] == "*":
        before = toks[p - 1] if p else ""
        if not (before and (before in (")", "]") or _is_num(before)
                or (_is_ident(before) and before not in _NOT_AFTER_UNARY))):
            return True
    q = end
    while q < len(toks) and toks[q] == ")":
        q += 1
    return q < len(toks) and toks[q] in ("[", "->")


def _cast_operand(toks, k, nested=None):
    """(first token of the operand, index just past the operand) of the cast whose `)` is at k - 1,
    looking through integer casts and redundant parentheses. The starts of pointer casts it looks
    through (`(T *)(u8 *)0x1000`) are added to NESTED: the outermost cast reports the expression."""
    n, wrappers = len(toks), 0
    while k < n:
        if toks[k] == "(":
            c = parse_cast(toks, k)
            if c is None:
                # ( (u32) ... ) : a cast to an integer type
                j = k + 1
                words = []
                while j < n and _is_ident(toks[j]):
                    words.append(toks[j])
                    j += 1
                if words and j < n and toks[j] == ")" and all(w in _INT_NAMES for w in words):
                    k = j + 1
                    continue
                wrappers += 1
                k += 1
                continue
            if nested is not None:
                nested.add(k)
            k = c[0] + 1
            continue
        break
    first = toks[k] if k < n else ""
    end = k + 1
    for _ in range(wrappers):
        while end < n and toks[end] != ")":
            end += 1
        end += 1
    return first, end


def _chain_head(toks, k):
    """(name, last member, `&` seen, index past the chain) of `[&]NAME(.m|->m|[..])*` at toks[k], or None."""
    n, amp, opens = len(toks), False, 0
    while k < n and toks[k] == "(":
        k, opens = k + 1, opens + 1
    if k < n and toks[k] == "&":
        amp = True
        k += 1
    while k < n and toks[k] == "(":
        k, opens = k + 1, opens + 1
    if k >= n or not _is_ident(toks[k]):
        return None
    head, member, k = toks[k], None, k + 1
    while k < n:
        if toks[k] in (".", "->") and k + 1 < n and _is_ident(toks[k + 1]):
            member = toks[k + 1]
            k += 2
        elif toks[k] == "[":
            k = _match_close(toks, k) + 1
        else:
            break
    if k < n and toks[k] in ("+", "-") and opens:
        return None     # (u8 *)(x + 1): the sum is taken in elements before the cast
    for _ in range(opens):
        if k < n and toks[k] == ")":
            k += 1
    return head, member, amp, k


def _object_types(name, local, unit, header):
    for table in (local, unit, header):
        if name in table:
            return table[name]
    return None


def _typed_object(toks, k, local, unit, header):
    """Is the chain at toks[k] a declared, non-byte, non-opaque object? None when it cannot be told."""
    c = _chain_head(toks, k)
    if c is None:
        return None
    head, member, amp, _end = c
    types = _object_types(member if member else head, local, unit, header)
    if types is None:
        return None
    bytes_ = set(_byte_set())
    for base, is_ptr, is_arr in types:
        if base in bytes_ or base == "void":
            continue
        if member is None and not amp and not is_ptr and not is_arr and base in _PLAIN_SCALARS:
            continue    # an integer variable that holds an address: a flat cursor, not an object
        return True
    return False


# --- call results ---------------------------------------------------------- #
# A byte cast of a *call* is the same evasion one step removed: the callee hands back an object
# or an integer address, and the caller walks into it in bytes.
_CALL_RET = re.compile(
    r"(?<![\w.>$])((?:(?:unsigned|signed|const|static|extern|struct|union|enum|volatile|inline)"
    r"\s+)*[A-Za-z_]\w*)(\s*\*+\s*|\s+)([A-Za-z_]\w*)\s*\([^;{)]*\)\s*[;{]")
_BYTE_VIEW_RET = re.compile(
    r"\breturn\s*\(\s*(?:u8|s8|char|uchar|byte|BYTE)\s*\*\s*\)\s*(?!\()"
    r"([A-Za-z_]\w*)\s*;")
_FUNC_HEAD = re.compile(r"^[ \t]*(?:static[ \t]+)?(?:inline[ \t]+)?[A-Za-z_][\w \t\*]*?"
                        r"\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*$", re.M)


def _enclosing_function(text, pos):
    """Name of the function whose body contains POS (the last head-shaped line before it)."""
    name = ""
    for m in _FUNC_HEAD.finditer(text, 0, pos):
        name = m.group(1)
    return name


def _scan_vendor_maps():
    """Return types and byte-view accessors, read once from the non-vendor headers and the units."""
    if "ret_types" in _RAW_INDEX:
        return _RAW_INDEX["ret_types"], _RAW_INDEX["byte_views"]
    ret, views, seen = {}, {}, set()
    for h in (REPO / "include").rglob("*.h"):
        if h.relative_to(REPO / "include").as_posix().startswith(VENDOR_HEADERS):
            continue
        text = _blank_comments(h.read_text(encoding="utf-8", errors="replace"))
        _index_returns(text, ret)
    for path in sorted((REPO / "src").rglob("*.c")):
        rel = path.relative_to(REPO).as_posix()
        if rel.startswith(THIRD_PARTY) or str(path) in seen:
            continue
        seen.add(str(path))
        text = _blank_comments(path.read_text(encoding="utf-8", errors="replace"))
        _index_returns(text, ret)
        for m in _BYTE_VIEW_RET.finditer(text):
            name = _enclosing_function(text, m.start())
            if name:
                views.setdefault(name, m.group(1))
    _RAW_INDEX["ret_types"], _RAW_INDEX["byte_views"] = ret, views
    return ret, views


def _index_returns(text, into):
    for m in _CALL_RET.finditer(text):
        words = m.group(1).split()
        base = words[-1]
        if words[0] in _NOT_TYPE or base in _NOT_TYPE:
            continue
        into.setdefault(m.group(3), (base, m.group(2).count("*")))


def _call_operand(toks, k):
    """(callee, index past the call) when toks[k] starts `NAME ( ... )`."""
    if k >= len(toks) or not _is_ident(toks[k]) or toks[k] in _NOT_AFTER_UNARY:
        return None
    if k + 1 >= len(toks) or toks[k + 1] != "(":
        return None
    close = _match_close(toks, k + 1)
    if close >= len(toks):
        return None
    return toks[k], close + 1


def _call_offset_suspect(callee, ret, views):
    """Why an offset over CALL's result is a raw offset, or None."""
    if callee in views:
        return "byte_view"
    info = ret.get(callee)
    if info is None:
        return "call_offset"     # unknown callee: cannot prove it hands back bytes
    base, stars = info
    if stars == 1 and (base in _byte_set() or base == "void"):
        return None
    return "call_offset"


_BYTE_SET = None


def _byte_set():
    global _BYTE_SET
    if _BYTE_SET is None:
        _BYTE_SET = {"u8", "s8", "char", "uchar", "byte", "BYTE"} | {
            n for n in re.split(r"\|", BYTE_NAMES) if re.fullmatch(r"\w+", n)}
    return _BYTE_SET


def _simplify(toks):
    """TOKS without the parentheses a macro expansion adds around arguments and bodies: `( x )`,
    `( ( ... ) )`, `( * ... )` and `( ( T * ) x )` when nothing postfix follows."""
    toks = list(toks)
    changed = True
    while changed:
        changed = False
        i = 0
        while i < len(toks):
            if toks[i] == "(":
                j = _match_close(toks, i)
                if j >= len(toks):
                    break
                inner = toks[i + 1:j]
                prev = toks[i - 1] if i else ""
                nxt = toks[j + 1] if j + 1 < len(toks) else ""
                called = (_is_ident(prev) and prev not in _NOT_AFTER_UNARY) or prev == "]"
                if prev == ")":     # a call result `f(a)(b)`, unless that paren closes a cast
                    depth, k = 0, i - 1
                    while k >= 0:
                        depth += toks[k] == ")"
                        depth -= toks[k] == "("
                        if depth == 0:
                            break
                        k -= 1
                    called = not (k >= 0 and parse_cast(toks, k) is not None)
                if inner and not called:
                    one = len(inner) == 1
                    wrapped = inner[0] == "(" and _match_close(inner, 0) == len(inner) - 1
                    unary = inner[0] == "*"
                    cast = inner[0] == "(" and parse_cast(inner, 0) is not None
                    if one or wrapped or ((unary or cast) and nxt not in ("[", "->", ".", "(")):
                        toks[i:j + 1] = inner
                        changed = True
                        continue
            i += 1
    return toks


def _render(toks):
    """Text of TOKS spaced only where two words meet, so the regex patterns read it like source."""
    out = []
    for t in toks:
        if out and (_is_ident(t) or _is_num(t)) and (_is_ident(out[-1]) or _is_num(out[-1])):
            out.append(" ")
        out.append(t)
    return "".join(out)


def raw_address_hits(text, path, evidence=None):
    """-> {kind: count} for the raw-address constructs in TEXT (one marked function's code).
    EVIDENCE, a list, receives `kind: source` for each hit."""
    macros, unit_decls, unit_ret = _macro_set(path)
    toks = tokenize(text)
    if not toks:
        return {}
    plain = _render(_simplify(toks))
    toks = expand(toks, macros)
    local = {}
    _index_decls(_blank_comments(text), local)
    header = _RAW_INDEX["header_decls"]
    hits, nested = {}, set()
    for i, t in enumerate(toks):
        if t != "(":
            continue
        cast = parse_cast(toks, i)
        if cast is None:
            continue
        close, words, stars = cast
        first, end = _cast_operand(toks, close + 1, nested)
        if i in nested:     # inside a cast that already reported the literal
            first = ""
        if _in_image(first):
            kind = "literal_deref" if _deref_context(toks, i, end) else "literal_ptr"
            hits[kind] = hits.get(kind, 0) + 1
            if evidence is not None:
                evidence.append(f"{kind}: {_render(toks[max(0, i - 3):end + 3])}")
            continue
        if stars == 1 and all(w in _byte_set() or w in _QUALIFIERS for w in words):
            call = _call_operand(toks, close + 1)
            if call is not None:
                callee, after = call
                p = after
                while p < len(toks) and toks[p] in ("->", ".", "["):
                    p = _match_close(toks, p) + 1 if toks[p] == "[" else p + 2
                if p < len(toks) and toks[p] in ("+", "-"):
                    ret, views = _scan_vendor_maps()
                    why = _call_offset_suspect(callee, {**ret, **unit_ret}, views)
                    if why:
                        hits[why] = hits.get(why, 0) + 1
                        if evidence is not None:
                            evidence.append(f"{why}: {_render(toks[max(0, i - 2):p + 4])}")
            c = _chain_head(toks, close + 1)
            distance = (c is not None and c[3] + 1 < len(toks) and toks[c[3]] == "-"
                        and toks[c[3] + 1] == "(" and parse_cast(toks, c[3] + 1) is not None)
            if c is not None and c[3] < len(toks) and toks[c[3]] in ("+", "-") and not distance \
                    and _typed_object(toks, close + 1, local, unit_decls, header):     # (u8 *)a - (u8 *)b is a distance
                hits["byte_offset"] = hits.get("byte_offset", 0) + 1
                if evidence is not None:
                    evidence.append(f"byte_offset: {_render(toks[max(0, i - 2):c[3] + 4])}")
    # an accessor that hands out a byte view of a typed object: callers then walk into it
    for m in _BYTE_VIEW_RET.finditer(_blank_comments(text)):
        name = m.group(1)
        types = _object_types(name, local, unit_decls, header)
        if types is not None and all(base in _byte_set() for base, _p, _a in types):
            continue        # a byte buffer, not a typed object
        hits["byte_view"] = hits.get("byte_view", 0) + 1
        if evidence is not None:
            evidence.append(f"byte_view: {m.group(0)}")
    # a raw offset the macros hid: U32(DAT_0083a6ec + 4) is *(u32 *)(DAT_0083a6ec + 4) once expanded
    expanded = _render(_simplify(toks))
    if expanded != plain:
        for key in ("raw_offset", "steer_cast", "flat_cursor"):
            extra = len(PATTERNS[key].findall(expanded)) - len(PATTERNS[key].findall(plain))
            if extra > 0:
                hits["macro_raw"] = hits.get("macro_raw", 0) + extra
                if evidence is not None:
                    seen = {m.group(0) for m in PATTERNS[key].finditer(plain)}
                    evidence.extend(f"macro_raw({key}): {m.group(0)}" for m in PATTERNS[key].finditer(expanded)
                                    if m.group(0) not in seen)
    return hits


# --- BEGIN puns ---

# Type puns (--puns): `*(T *)&lvalue` reads or writes an object through a pointer of another type, and
# `table[i * 0xNN]` indexes a byte-typed table by a byte stride. Both hide the object's real type from
# the compiler (the field or array needs its real declaration, or a struct copy of the same type).
# Exempt by type and nothing else:
#   - the RwRGBA packed-word idiom: a view AS `RwRGBA` of any word, or a 32-bit integer view of an
#     lvalue whose declared type is RwRGBA (RenderWare treats RwRGBA as a packed RwUInt32);
#   - real qword transfers through `u_long128` / `long128` (a VU0 load or store the macro needs).
# A byte-stride index is an element index, not a byte offset, when the indexed array is declared with a
# non-byte element type (the flattened grid `path[x + y * 0x10]`), and an array-size declaration
# (`static u8 buf[0x34 * 0x100];`) is no access. Everything else goes in config/pun_allowlist.txt:
#     file | FUN address or inline:file:name | snippet of the expression | reason
PUN_ALLOWLIST = REPO / "config" / "pun_allowlist.txt"
PUN_QWORD_TYPES = {"u_long128", "long128", "u128", "int128"}
PUN_WORD_TYPES = {"u32", "s32", "RwUInt32", "RwInt32", "int", "unsigned int", "unsigned"}
PUN_SITES = {}          # (file, key) -> [snippet, ...] of the last scan (reported by the gate)
_PUN_CACHE = {}


def _pun_norm(text):
    return re.sub(r"\s+", "", text)


def _lvalue_end(text, i):
    """Index just past the lvalue expression that starts at TEXT[i] (identifiers, `.`, `->`, balanced
    `[...]` and `(...)` groups)."""
    n, depth = len(text), 0
    while i < n:
        c = text[i]
        if c in "([":
            depth += 1
        elif c in ")]":
            if depth == 0:
                break
            depth -= 1
        elif depth == 0:
            if c.isalnum() or c in "_.":
                pass
            elif text.startswith("->", i):
                i += 1
            else:
                break
        i += 1
    return i


def _last_name(lvalue):
    """The member or variable an lvalue names: `config->palette[0]` -> palette."""
    s = re.sub(r"(?:\[[^\]\[]*\])+\s*$", "", lvalue.strip())
    m = re.search(r"(\w+)\s*$", s)
    return m.group(1) if m else ""


_PUN_DECL = re.compile(r"(?m)^[ \t]*((?:(?:static|extern|const|volatile|register|struct|union|enum|signed|unsigned)\s+)*)"
                       r"([A-Za-z_]\w*)[ \t]*(\*+[ \t]*)?(\w+)[ \t]*((?:\[[^\]\n]*\][ \t]*)*)(?:=[^;\n]*)?[;,]")
_PUN_NOTTYPE = {"return", "else", "goto", "case", "break", "continue", "do", "sizeof", "typedef", "define", "if", "while", "for", "switch"}


def _file_decls(path):
    """{name: set(declared type token)} of one file (comments blanked), cached."""
    key = ("file", str(path))
    if key not in _PUN_CACHE:
        decls = {}
        text = _blank_comments(Path(path).read_text(encoding="utf-8", errors="replace"), strings=False)
        for m in _PUN_DECL.finditer(text):
            tname = m.group(2)
            if tname in _PUN_NOTTYPE:
                continue
            decls.setdefault(m.group(4), set()).add(tname + ("*" if m.group(3) else ""))
        _PUN_CACHE[key] = decls
    return _PUN_CACHE[key]


_PUN_INCLUDE = re.compile(r'^[ 	]*#[ 	]*include[ 	]*"([^"]+)"', re.M)


def visible_files(path):
    """The files the compiler sees for PATH: its unit's files and every first-party header they include."""
    import sys
    sys.path.insert(0, str(REPO / "tools"))
    import srcunits
    seen, stack = [], list(srcunits.unit_files(srcunits.unit_of(Path(path))))
    done = set()
    while stack:
        f = Path(stack.pop())
        if f in done or not f.is_file():
            continue
        done.add(f)
        seen.append(f)
        for name in _PUN_INCLUDE.findall(f.read_text(encoding="utf-8", errors="replace")):
            h = REPO / "include" / name.replace(chr(92), "/")
            if h not in done and not name.replace(chr(92), "/").startswith(("rw/", "cri/", "sce/")):   # vendor names (palette, path) collide
                stack.append(h)
    return seen


def pun_declarations(path):
    """{name: set(declared type token)} over the files visible to PATH. Used to recognise RwRGBA lvalues and the
    element type of an indexed array."""
    key = ("vis", str(path))
    if key not in _PUN_CACHE:
        out = {}
        for f in visible_files(path):
            for name, types in _file_decls(f).items():
                out.setdefault(name, set()).update(types)
        _PUN_CACHE[key] = out
    return _PUN_CACHE[key]


def _pun_rgba_name(name, decls):
    types = decls.get(name)
    return bool(types) and all(t.rstrip("*") == "RwRGBA" for t in types)


def _pun_byte_types():
    if "byte" not in _PUN_CACHE:
        _PUN_CACHE["byte"] = {"u8", "s8", "char"} | set(_byte_typedefs())
    return _PUN_CACHE["byte"]


def _pun_allowlist():
    if "allow" not in _PUN_CACHE:
        rows = []
        if PUN_ALLOWLIST.is_file():
            for line in PUN_ALLOWLIST.read_text(encoding="utf-8").splitlines():
                if line.strip() and not line.startswith("#"):
                    parts = [x.strip() for x in line.split("|")]
                    if len(parts) >= 4:
                        rows.append((parts[0], parts[1].lower(), _pun_norm(parts[2])))
        _PUN_CACHE["allow"] = rows
    return _PUN_CACHE["allow"]


def pun_allowed(rel, key, snippet):
    norm = _pun_norm(snippet)
    return any(f == rel and k == key.lower() and s in norm for f, k, s in _pun_allowlist())


PUN_VIEW = re.compile(r"\*\s*\(\s*((?:const\s+|volatile\s+)*)([A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)*)\s*\*\s*\)\s*&(?!&)\s*")
PUN_STRIDE = re.compile(r"\b(\w+)\s*\[(?=[^\]\[]*\*\s*0x[0-9A-Fa-f]+\s*\])[^\]\[]*\]")


def pun_sites(text, decls):
    """-> [(offset, snippet)] of the pun expressions in TEXT (comments already blanked) that no type
    exemption excuses."""
    out = []
    for m in PUN_VIEW.finditer(text):
        ctype = re.sub(r"\s+", " ", m.group(2).strip())
        end = _lvalue_end(text, m.end())
        lvalue = text[m.end():end]
        if not lvalue.strip():
            continue
        if ctype == "RwRGBA" or ctype in PUN_QWORD_TYPES:
            continue
        if ctype in PUN_WORD_TYPES:
            name = _last_name(lvalue)
            # a local `RwRGBA name;` in this very body wins over same-named objects elsewhere in the unit
            if name and re.search(r"\bRwRGBA\s+(?:[^;{}()]*[\s,*])?" + re.escape(name) + r"\b", text):
                continue
            if _pun_rgba_name(name, decls):
                continue
        out.append((m.start(), text[m.start():end]))
    byte = _pun_byte_types()
    for m in PUN_STRIDE.finditer(text):
        name = m.group(1)
        head = text[max(0, m.start() - 40):m.start()]
        if re.search(r"(?:\b(?:" + "|".join(sorted(map(re.escape, byte))) + r")|\bchar)\s*\**\s*$", head):
            continue                                  # a declarator: `static u8 buf[0x34 * 0x100];`
        types = decls.get(name)
        if types and all(t.rstrip("*") not in byte for t in types):
            continue                                  # an element index into a typed array
        out.append((m.start(), m.group(0)))
    return sorted(out)


def pun_count(text, rel, key, decls):
    """The number of un-allowlisted puns in a function body TEXT (comments blanked); the sites land in
    PUN_SITES[(rel, key)] for the gate's report."""
    sites = []
    for off, snip in pun_sites(text, decls):
        if not pun_allowed(rel, key, snip):
            sites.append(re.sub(r"\s+", " ", snip))
    if sites:
        PUN_SITES[(rel, key)] = sites
    return len(sites)


_PUN_HEADER_MACROS = None


def _pun_macro_counts(text, decls):
    out = {}
    for m in MACRO_DEF.finditer(text):
        n = len(pun_sites(_blank_comments(m.group(3), strings=False), decls))
        if n:
            out[m.group(1)] = n
    return out


def pun_macros(path):
    """{macro name: puns in its expansion} for the function-like macros of this unit and of the first-party
    headers: a use of one counts as that many puns."""
    global _PUN_HEADER_MACROS
    if _PUN_HEADER_MACROS is None:
        _PUN_HEADER_MACROS = {}
        for h in (REPO / "include").rglob("*.h"):
            rel = h.relative_to(REPO / "include").as_posix()
            if rel.startswith(VENDOR_HEADERS):
                continue
            _PUN_HEADER_MACROS.update(_pun_macro_counts(h.read_text(encoding="utf-8", errors="replace"), _file_decls(h)))
    out = dict(_PUN_HEADER_MACROS)
    out.update(_pun_macro_counts(unit_text(path), pun_declarations(path)))
    return out


def pun_findings(out):
    """List every pun the gate would fail on, build/pun_findings.json."""
    flagged = {k: v for k, v in claimed_flagged(True, puns=True).items() if "pun" in v[1]}
    rows = [{"function": k, "file": rel, "sites": PUN_SITES.get((rel, k), [])} for k, (rel, _h) in sorted(flagged.items())]
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_text(json.dumps(rows, indent=1))
    for r in rows:
        for s in r["sites"]:
            print(f"PUN {r['file']} {r['function']}: {s}")
    print(f"type puns: {len(rows)} function(s) with a pun in a claimed-MATCH body; wrote {out}")
    return 1 if rows else 0


# --- END puns ---

# --- BEGIN sumderef ---

# Offset sums (always on): `*(T *)(g + i * 8 + 0x150)`, `*(u32 *)(((c != 0x119) << 2) + gBuf + 0xb58)` and `((T *)(p + 0x20))->x` reach
# a member of an object through the object's address plus a literal byte offset. raw_offset catches only the shortest spelling,
# `base + 0x18`; here the operand of a pointer cast is split at its top-level `+` and `-`, and it is a raw offset when one term is
# a nonzero literal and another is neither a literal nor a sizeof (a stride, a shift, a pointer, or an integer global that holds
# an address). The object needs its struct: write `gBtl->unitLists[i].head`, not the offset. Never grandfathered.
_SUM_CAST = re.compile(r"\(\s*(?:const\s+|volatile\s+)*[A-Za-z_][\w\s]*?\*+\s*(?:const\s*)?\)\s*\(")
_SUM_LITERAL = re.compile(r"^\(*\s*(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*\s*\)*$")
_SUM_SIZEOF = re.compile(r"^\(*\s*sizeof\b")
_SUM_OPERATORS = "*/%<>=&|^!?:~,"
SUM_DEREF_SITES = {}


def _sum_terms(expr):
    """The top-level additive terms of EXPR: [text]. A `+` or `-` that is unary, part of `++`, `--` or `->` is no separator."""
    terms, depth, cur, i, n = [], 0, "", 0, len(expr)
    while i < n:
        c = expr[i]
        if c in "([":
            depth += 1
        elif c in ")]":
            depth -= 1
        if depth == 0 and c in "+-":
            nxt = expr[i + 1:i + 2]
            prev = cur.rstrip()
            if nxt == c or (c == "-" and nxt == ">") or not prev or prev[-1] in _SUM_OPERATORS:
                cur += c
                i += 1
                continue
            terms.append(cur)
            cur = ""
            i += 1
            continue
        cur += c
        i += 1
    terms.append(cur)
    return terms


def _strided(term):
    """True when TERM multiplies (or shifts) something non-literal by a nonzero literal at its top level: `i * 0x364`, `0x14 * j`, `(i + 1) << 4`."""
    s = term.strip()
    while s.startswith("(") and s.endswith(")"):        # `(i << 2)`: look inside one enclosing pair
        depth_in, whole = 0, True
        for k, c in enumerate(s):
            depth_in += (c == "(") - (c == ")")
            if depth_in == 0 and k < len(s) - 1:
                whole = False
                break
        if not whole:
            break
        s = s[1:-1].strip()
    depth, cuts = 0, []
    for i, c in enumerate(s):
        if c in "([":
            depth += 1
        elif c in ")]":
            depth -= 1
        elif depth == 0 and (c == "*" or s.startswith("<<", i)) and not (c == "*" and (s[i - 1:i] == "*" or s[i + 1:i + 2] in "*=")):
            cuts.append(i)
    for i in cuts:
        width = 2 if s.startswith("<<", i) else 1
        left, right = s[:i].strip(), s[i + width:].strip()
        for lit, other in ((right, left), (left, right)):
            if width == 2 and lit is left:
                continue
            if _SUM_LITERAL.match(lit) and int(re.sub(r"[uUlL()\s]", "", lit), 0) != 0 and other and not _SUM_LITERAL.match(other):
                return True
    return False


def _is_raw_sum(expr):
    terms = _sum_terms(expr)
    if len(terms) < 2:
        return False
    literal = [t for t in terms if _SUM_LITERAL.match(t.strip()) and int(re.sub(r"[uUlL()\s]", "", t), 0) != 0]
    other = [t for t in terms if t.strip() and not _SUM_LITERAL.match(t.strip()) and not _SUM_SIZEOF.match(t.strip())]
    if literal and other:
        return True
    # pure stride math: a base plus index terms scaled by a literal, `base + pcId * 0x364 + slot * 0x14`
    strided = [t for t in other if _strided(t)]
    return bool(strided) and len(other) > len(strided)


def sum_deref_sites(text):
    """-> [snippet] of the dereferences of a pointer cast over an offset sum in TEXT (comments and strings blanked)."""
    found = []
    for m in _SUM_CAST.finditer(text):
        i = m.end() - 1                     # the operand: the balanced parentheses that open at the end of the cast
        depth, j, n = 0, i, len(text)
        while j < n:
            if text[j] == "(":
                depth += 1
            elif text[j] == ")":
                depth -= 1
                if depth == 0:
                    break
            j += 1
        if j >= n or not _is_raw_sum(text[i + 1:j]):
            continue
        before = text[:m.start()].rstrip()
        after = text[j + 1:].lstrip()
        deref = False
        if before.endswith("*"):            # `*(T *)(...)`: a `*` before a pointer cast is always a dereference (nothing multiplies by a pointer)
            deref = True
        elif before.endswith("(") and after.startswith(")"):     # `((T *)(...))->m`, `[i]`, `.m`
            tail = after[1:].lstrip()
            deref = tail.startswith("->") or tail.startswith("[") or bool(re.match(r"\.\s*[A-Za-z_]", tail))
        if deref:
            start = m.start() - 1 if before.endswith("*") else m.start()
            found.append(re.sub(r"\s+", " ", text[start:j + 1]).strip())
    return found


def sum_deref_count(text, rel, key):
    """The number of offset-sum dereferences in a function body TEXT (comments blanked); the sites land in
    SUM_DEREF_SITES[(rel, key)] for the gate's report."""
    sites = sum_deref_sites(text)
    if sites:
        SUM_DEREF_SITES[(rel, key)] = sites
    return len(sites)


def sum_deref_findings(out):
    """List every offset-sum dereference the gate would fail on, build/sum_deref_findings.json."""
    flagged = {k: v for k, v in claimed_flagged(True).items() if "sum_deref" in v[1]}
    rows = [{"function": k, "file": rel, "sites": SUM_DEREF_SITES.get((rel, k), [])} for k, (rel, _h) in sorted(flagged.items())]
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_text(json.dumps(rows, indent=1))
    for r in rows:
        for s in r["sites"]:
            print(f"SUMDEREF {r['file']} {r['function']}: {s}")
    print(f"offset-sum dereferences: {len(rows)} function(s) in claimed-MATCH bodies; wrote {out}")
    return 1 if rows else 0


# --- END sumderef ---

# --- BEGIN bytecursor ---

# Byte cursors (always on): `u8 *entry = base + 8; entry += offset; v = *(u32 *)entry;` hides a raw offset in a byte-pointer local:
# neither sum_deref (the cast sees only `entry`) nor the stride check sees it. A byte-pointer local (u8/s8/char/void *) that is assigned a
# raw sum (a nonzero literal term, or an index scaled by a literal, over a non-literal base) and later dereferenced through a pointer cast
# (`*(T *)entry`, `((T *)entry)->m`, `((T *)entry)[i]`, `*(T *)(entry + k)`) is a byte cursor. Honest forms: the object's struct and a
# subscript. A parser of runtime data (a variable-length file or blob whose offsets are read from the data) is genuine; it is listed one
# per line in config/byte_cursor_allowlist.txt (file | FUN address | reason) and the list may only shrink: a line whose function no
# longer has a cursor fails the gate.
BYTE_CURSOR_ALLOWLIST = REPO / "config" / "byte_cursor_allowlist.txt"
BYTE_CURSOR_SITES = {}
BYTE_CURSOR_USED = set()
BYTE_CURSOR_SCANNED = False        # set once claimed_flagged walked the tree: only then can an allowlist line be called stale
_CURSOR_DECL = re.compile(r"(?:^|[;{}(),]|\n)\s*(?:const\s+|volatile\s+)*(?:" + BYTE_NAMES + r"|void)\s*(?:const\s*)?\*\s*(?:const\s+)?([A-Za-z_]\w*)\s*(?==|;|,|\))")
_CURSOR_STMT = re.compile(r"^(?:(?:" + BYTE_NAMES + r"|void)\s*\*\s*)?([A-Za-z_]\w*)\s*(\+=|-=|=)\s*(.+)$", re.S)


def _statements(text):
    out, cur, depth = [], [], 0
    for c in text:
        if c in "([":
            depth += 1
        elif c in ")]":
            depth -= 1
        if c in ";{}" and depth == 0:
            out.append("".join(cur))
            cur = []
        else:
            cur.append(c)
    out.append("".join(cur))
    return out


def byte_cursor_sites(text):
    """-> [(local, its raw assignment, the dereference)] in TEXT (a function body, comments blanked)."""
    names = {m.group(1) for m in _CURSOR_DECL.finditer(text)}
    if not names:
        return []
    raw, hits = {}, []
    for stmt in _statements(text):
        s = stmt.strip()
        m = _CURSOR_STMT.match(s)
        if m and m.group(1) in names and m.group(2) == "=" and not re.search(r"(?<![=!<>])=(?!=)", m.group(3)):
            v, rhs = m.group(1), m.group(3)
            if _is_raw_sum(rhs):
                raw[v] = re.sub(r"\s+", " ", s)[:80]
            elif v in raw and not re.search(r"\b%s\b" % re.escape(v), rhs):
                del raw[v]
        for v in list(raw):
            for dm in re.finditer(r"\*\s*\(\s*[A-Za-z_][\w\s]*?\*+\s*\)\s*\(?\s*%s\b|\(\s*\(\s*[A-Za-z_][\w\s]*?\*+\s*\)\s*%s\s*\)\s*(?:->|\[|\.)"
                                  % (re.escape(v), re.escape(v)), stmt):
                hits.append((v, raw[v], re.sub(r"\s+", " ", dm.group(0))))
    return hits


def _byte_cursor_allowlist():
    rows = {}
    if BYTE_CURSOR_ALLOWLIST.is_file():
        for line in BYTE_CURSOR_ALLOWLIST.read_text(encoding="utf-8").splitlines():
            if line.strip() and not line.startswith("#"):
                parts = [x.strip() for x in line.split("|")]
                if len(parts) >= 3:
                    rows[(parts[0], parts[1].lower())] = parts[2]
    return rows


def byte_cursor_count(text, rel, key):
    """The number of un-allowlisted byte cursors in a function body TEXT; sites land in BYTE_CURSOR_SITES[(rel, key)]."""
    sites = byte_cursor_sites(text)
    if not sites:
        return 0
    if (rel, key.lower()) in _byte_cursor_allowlist():
        BYTE_CURSOR_USED.add((rel, key.lower()))
        return 0
    BYTE_CURSOR_SITES[(rel, key)] = [f"{raw} ... {use}" for _v, raw, use in sites]
    return len(sites)


def byte_cursor_stale():
    """Allowlist lines whose function no longer holds a byte cursor (empty until the whole tree was scanned)."""
    if not BYTE_CURSOR_SCANNED:
        return []
    return sorted(set(_byte_cursor_allowlist()) - BYTE_CURSOR_USED)


def byte_cursor_findings(out):
    """List every byte cursor the gate would fail on, build/byte_cursor_findings.json."""
    flagged = {k: v for k, v in claimed_flagged(True).items() if "byte_cursor" in v[1]}
    rows = [{"function": k, "file": rel, "sites": BYTE_CURSOR_SITES.get((rel, k), [])} for k, (rel, _h) in sorted(flagged.items())]
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_text(json.dumps(rows, indent=1))
    for r in rows:
        for s in r["sites"]:
            print(f"BYTECURSOR {r['file']} {r['function']}: {s}")
    print(f"byte cursors: {len(rows)} function(s) in claimed-MATCH bodies; wrote {out}")
    for rel, key in byte_cursor_stale():
        print(f"stale byte_cursor_allowlist line: {rel} | {key}")
    return 1 if rows or byte_cursor_stale() else 0


# --- END bytecursor ---

# --- BEGIN byteindex ---

# A byte index over a typed object (always on): `((u8 *)panel)[0x17] = 0`, `((s8 *)first)[0x19] = -1`, `((u8 *)unit->mdl)[0x388] |= 0x20`.
# The pointer cast hides the object's real type from the compiler and the literal index is a field offset written in bytes: the
# object has a struct (or needs one), the index is a member. The other raw-offset checks see `*(T *)(p + 0x18)` and `(u8 *)p + 0x18`;
# none of them saw this spelling, which is the same offset one bracket pair away. A cast over a byte buffer (a u8 array, a char
# string, a u8 * the unit declares) is no object view and is not flagged; neither is index 0 (`((u8 *)&x)[0]` is a pun, --puns).
# A void * is NOT a byte buffer here: a record handed over as void * and then indexed by literal bytes is exactly the opaque view
# this check exists for. A runtime-data parser that really walks a byte stream is reviewed one function per line in
# config/byte_index_allowlist.txt (file | FUN address or inline:file:name | reason); the list may only shrink and a stale line fails.
BYTE_INDEX_ALLOWLIST = REPO / "config" / "byte_index_allowlist.txt"
BYTE_INDEX_SITES = {}
BYTE_INDEX_USED = set()
BYTE_INDEX_SCANNED = False
_BYTE_INDEX_PRE = re.compile(r"\)\s*\[\s*(?:0[xX][0-9A-Fa-f]+|\d+)\s*\]")


def byte_index_sites(text, path=None):
    """-> [snippet] of the `((byte *)obj)[literal]` accesses in TEXT (a function body, comments blanked) whose OBJ is declared as
    something other than a byte buffer. PATH, a file inside the tree, supplies the unit's and the headers' declarations."""
    if not _BYTE_INDEX_PRE.search(text):
        return []
    toks = tokenize(text)
    if not toks:
        return []
    if path is not None:
        _macros, unit_decls, _ret = _macro_set(path)
        header = _RAW_INDEX["header_decls"]
    else:
        unit_decls, header = {}, {}
    local = {}
    _index_decls(text, local)
    found = []
    for i, t in enumerate(toks):
        if t != "(" or i + 1 >= len(toks) or toks[i + 1] != "(":
            continue
        cast = parse_cast(toks, i + 1)
        if cast is None:
            continue
        close, words, stars = cast
        if stars != 1 or not all(w in _byte_set() or w in _QUALIFIERS for w in words):
            continue
        c = _chain_head(toks, close + 1)
        if c is None:
            continue
        head, member, amp, end = c
        if not (end + 3 < len(toks) and toks[end] == ")" and toks[end + 1] == "[" and _is_num(toks[end + 2]) and toks[end + 3] == "]"):
            continue
        if _int_value(toks[end + 2]) == 0:
            continue
        types = _object_types(member if member else head, local, unit_decls, header)
        if types is None:
            continue
        # a declared byte buffer (u8 *, char[], ...) is no typed object; a void * or any other type is
        if all(base in _byte_set() for base, _p, _a in types):
            continue
        found.append(_render(toks[i:end + 4]))
    return found


def _byte_index_allowlist():
    rows = {}
    if BYTE_INDEX_ALLOWLIST.is_file():
        for line in BYTE_INDEX_ALLOWLIST.read_text(encoding="utf-8").splitlines():
            if line.strip() and not line.startswith("#"):
                parts = [x.strip() for x in line.split("|")]
                if len(parts) >= 3:
                    rows[(parts[0], parts[1].lower())] = parts[2]
    return rows


def byte_index_count(text, rel, key, path=None):
    """The number of un-allowlisted byte indexes over typed objects in a function body TEXT; sites land in BYTE_INDEX_SITES[(rel, key)]."""
    sites = byte_index_sites(text, path)
    if not sites:
        return 0
    if (rel, key.lower()) in _byte_index_allowlist():
        BYTE_INDEX_USED.add((rel, key.lower()))
        return 0
    BYTE_INDEX_SITES[(rel, key)] = sites
    return len(sites)


def byte_index_stale():
    """Allowlist lines whose function no longer holds a byte index (empty until the whole tree was scanned)."""
    if not BYTE_INDEX_SCANNED:
        return []
    return sorted(set(_byte_index_allowlist()) - BYTE_INDEX_USED)


def byte_index_findings(out):
    """List every byte index the gate would fail on, build/byte_index_findings.json."""
    flagged = {k: v for k, v in claimed_flagged(True).items() if "byte_index" in v[1]}
    rows = [{"function": k, "file": rel, "sites": BYTE_INDEX_SITES.get((rel, k), [])} for k, (rel, _h) in sorted(flagged.items())]
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_text(json.dumps(rows, indent=1))
    for r in rows:
        for s in r["sites"]:
            print(f"BYTEINDEX {r['file']} {r['function']}: {s}")
    print(f"byte indexes: {len(rows)} function(s) in claimed-MATCH bodies; wrote {out}")
    for rel, key in byte_index_stale():
        print(f"stale byte_index_allowlist line: {rel} | {key}")
    return 1 if rows or byte_index_stale() else 0


# --- END byteindex ---

# --- BEGIN wordwork ---

# A shared work pointer typed as a word pointer (always on): `extern u32* gBpResWork;`, `static u32* sBrpSeq;`. The pointer names the
# work area of a module, the module's functions then read it through casts to the real struct (`(BrpSeqWork*)gBrpSeqWork`) or through
# raw word indexes (`work[0x1cb5]`): the global has one real type, the struct that every one of those casts names. Typing it
# removes the casts and lets the raw views go. The check reads the file-scope declarations of first-party src/ and include/ whose
# type is a word, halfword or int pointer and whose name ends in Work, Task, Panel, Root, Ctx or Manager. A pointer into a real word
# array (a table of u32, a handle list) does not carry such a name; one that does and has no struct yet is reviewed one declaration per
# line in config/word_work_allowlist.txt (file | name | reason); the list may only shrink and a stale line fails the gate.
WORD_WORK_ALLOWLIST = REPO / "config" / "word_work_allowlist.txt"
_WORD_WORK_DECL = re.compile(
    r"^(?:extern[ \t]+|static[ \t]+)?(?:const[ \t]+)?(?:u32|s32|u16|s16|int|unsigned(?:[ \t]+int)?)[ \t]*\*[ \t]*(?:const[ \t]+)?"
    r"([A-Za-z_]\w*(?:Work|Task|Panel|Root|Ctx|Manager))[ \t]*(?=[;=\[])", re.M)


def word_work_decls(text):
    """-> [name] of the word-pointer work declarations at file scope in TEXT (comments blanked)."""
    return [m.group(1) for m in _WORD_WORK_DECL.finditer(text)]


def _word_work_allowlist():
    rows = {}
    if WORD_WORK_ALLOWLIST.is_file():
        for line in WORD_WORK_ALLOWLIST.read_text(encoding="utf-8").splitlines():
            if line.strip() and not line.startswith("#"):
                parts = [x.strip() for x in line.split("|")]
                if len(parts) >= 3:
                    rows[(parts[0], parts[1])] = parts[2]
    return rows


def word_work_findings():
    """-> ([(file, name)] declared and not allowlisted, [stale allowlist keys]) over the first-party tree."""
    allow, used, bad = _word_work_allowlist(), set(), []
    files = list((REPO / "src").rglob("*.c")) + list((REPO / "include").rglob("*.h"))
    for path in sorted(files):
        rel = path.relative_to(REPO).as_posix()
        if rel.startswith(THIRD_PARTY) or any(rel.startswith(v) for v in ("include/" + x for x in VENDOR_HEADERS)):
            continue
        for name in word_work_decls(_blank_comments(path.read_text(encoding="utf-8", errors="replace"))):
            if (rel, name) in allow:
                used.add((rel, name))
            else:
                bad.append((rel, name))
    return sorted(set(bad)), sorted(set(allow) - used)


def word_work_gate():
    bad, stale = word_work_findings()
    for rel, name in bad:
        print(f"WORDWORK {rel}: {name} is a word pointer to a work area; declare it as a pointer to the module's struct")
    for rel, name in stale:
        print(f"WORD_WORK allowlist line no longer matches a declaration, delete it: {rel} | {name}")
    print(f"word-work gate: {len(bad)} word-pointer work declaration(s) outside config/word_work_allowlist.txt, {len(stale)} stale line(s)")
    return 1 if bad or stale else 0


# --- END wordwork ---

# --- BEGIN widesig ---

# A 64-bit integer in a MATCH signature (always on): `u64 f(NmContext *ctx, NmNode *node)`, `void g(u64 unused, Foo *x)`,
# `void h(long enabled)`. mwcc's `long`, `u64` and `s64` are all one 64-bit register type. A decompiler spells every register-wide
# return and every argument it cannot name as one; the source did not. The u64 view also changes bytes (a zero-extension, a
# doubleword move) that the real narrow type would not, so a body can measure better under it, and that is why it is banned: find the
# real type from the callers (a caller that only tests the result against 0 means an int or u32 return, an unused first argument of a
# callback is the pointer the table passes, a handle is a pointer) and keep the function MATCH, or demote it with a Residual
# comment that records the u64 spelling and the bytes. Never grandfathered. A value that really is 64 bits wide (a 64-bit mask a
# caller builds from a 64-bit constant, a doubleword pair read through two registers) is reviewed one function per line in
# config/wide_sig_allowlist.txt (file | FUN address | reason); the list may only shrink, and a line whose function no longer has
# a wide signature fails the gate. `u_long128` / `u128` qword idioms and pointers to u64 data (`u64 *out`: a GIF-tag array) are not 64-bit
# integers and are not flagged.
WIDE_SIG_ALLOWLIST = REPO / "config" / "wide_sig_allowlist.txt"
WIDE_SIG_SITES = {}
WIDE_SIG_USED = set()
_WIDE_SIG_TYPE = re.compile(r"\b(?:u64|s64|int64_t|uint64_t|__int64|u_long|(?:unsigned\s+|signed\s+)?long(?:\s+long)?)\b(?!\s*\*)")


def wide_sig_sites(text):
    """-> [wide type spellings] in the signature of the function definition TEXT (comments already blanked): everything before the
    first `{`, with preprocessor lines dropped. The body is not looked at: a `u64` local is another check's business."""
    i = text.find("{")
    head = text[:i] if i >= 0 else text
    head = "\n".join(l for l in head.splitlines() if not l.lstrip().startswith("#"))
    return [re.sub(r"\s+", " ", m.group(0)) for m in _WIDE_SIG_TYPE.finditer(head)]


def _wide_sig_allowlist():
    rows = {}
    if WIDE_SIG_ALLOWLIST.is_file():
        for line in WIDE_SIG_ALLOWLIST.read_text(encoding="utf-8").splitlines():
            if line.strip() and not line.startswith("#"):
                parts = [x.strip() for x in line.split("|")]
                if len(parts) >= 3:
                    rows[(parts[0], parts[1].lower())] = parts[2]
    return rows


def wide_sig_count(text, rel, key):
    """The number of 64-bit integer types in a MATCH definition's signature (0 for an allowlisted function); the spellings land in
    WIDE_SIG_SITES[(rel, key)]."""
    sites = wide_sig_sites(text)
    if not sites:
        return 0
    if (rel, key.lower()) in _wide_sig_allowlist():
        WIDE_SIG_USED.add((rel, key.lower()))
        return 0
    WIDE_SIG_SITES[(rel, key)] = sites
    return len(sites)


def wide_sig_stale():
    """Allowlist lines whose function no longer has a wide signature (empty until the whole tree was scanned)."""
    if not BYTE_CURSOR_SCANNED:
        return []
    return sorted(set(_wide_sig_allowlist()) - WIDE_SIG_USED)


# --- BEGIN fnptr_call ---

# A call through a cast function pointer (always on): `((void (*)(s32, void *))callFunc)(isRestored, data)`. The cast gives this one call
# a type the callee does not have (so an argument is not narrowed to the callee's `u8`, or a result is read as another width) instead of
# declaring the pointer, the table field or the callee with the type retail's callers really use. It is the call-site cousin of a local
# prototype that disagrees with the definition (tools/proto_conflicts.py). Never grandfathered; a reviewed site is one line in
# config/fnptr_call_allowlist.txt (file | FUN address | reason), the list may only shrink, and a line whose function no longer
# calls through such a cast fails the gate. A function pointer passed as an ARGUMENT (`RpClumpForAllAtomics(c, (void (*)())fn, d)`) is a
# callback type, not a call, and is not flagged here.
FNPTR_CALL_ALLOWLIST = REPO / "config" / "fnptr_call_allowlist.txt"
FNPTR_CALL_SITES = {}
FNPTR_CALL_USED = set()
_FNPTR_CALL = re.compile(r"\(\s*\(\s*[A-Za-z_][\w\s\*]*\(\s*\*\s*\)\s*\([^()]*\)\s*\)\s*[\w.\->\[\]]+\s*\)\s*\(")


def fnptr_call_sites(text):
    """Every call through a cast function pointer in a function body TEXT (comments blanked)."""
    return [re.sub(r"\s+", " ", m.group(0)) for m in _FNPTR_CALL.finditer(text)]


def _fnptr_call_allowlist():
    rows = {}
    if FNPTR_CALL_ALLOWLIST.is_file():
        for line in FNPTR_CALL_ALLOWLIST.read_text(encoding="utf-8").splitlines():
            if line.strip() and not line.startswith("#"):
                parts = [x.strip() for x in line.split("|")]
                if len(parts) >= 3:
                    rows[(parts[0], parts[1].lower())] = parts[2]
    return rows


def fnptr_call_count(text, rel, key):
    """The number of calls through a cast function pointer in a MATCH body (0 for an allowlisted function); sites land in
    FNPTR_CALL_SITES[(rel, key)]."""
    sites = fnptr_call_sites(text)
    if not sites:
        return 0
    if (rel, key.lower()) in _fnptr_call_allowlist():
        FNPTR_CALL_USED.add((rel, key.lower()))
        return 0
    FNPTR_CALL_SITES[(rel, key)] = sites
    return len(sites)


def fnptr_call_stale():
    """Allowlist lines whose function no longer calls through a cast function pointer (empty until the whole tree was scanned)."""
    if not BYTE_CURSOR_SCANNED:
        return []
    return sorted(set(_fnptr_call_allowlist()) - FNPTR_CALL_USED)


# --- END fnptr_call ---

# --- BEGIN fnptr_cast ---

# A function (or a local) cast to a callback type (always on): `(KwlnTaskUpdateFunc)func_00183410`, `(void (*)())FldRc_ScaleAtomicMaterialColors`,
# `(code)mdlAppendUniqueListEntry`. The function is handed to an API whose callback type it does not have, and the cast hides the
# mismatch at the one call that hands it over: either the callee is declared with the wrong type or the API's callback type is. The
# cast of NULL/0 and a cast in a typedef are not flagged. Never grandfathered; a reviewed function is one line in
# config/fnptr_cast_allowlist.txt (file | FUN address | reason), the list may only shrink, and a line whose function no longer
# casts to a callback type fails the gate. The callback types are the function-pointer typedefs of the first-party headers and sources.
FNPTR_CAST_ALLOWLIST = REPO / "config" / "fnptr_cast_allowlist.txt"
FNPTR_CAST_SITES = {}
FNPTR_CAST_USED = set()
_FNPTR_TYPEDEF = re.compile(r"typedef\s+[\w\s\*]+\(\s*\*\s*(\w+)\s*\)\s*\(")
_FNPTR_CAST_DIRECT = r"\(\s*[A-Za-z_][\w\s\*]*\(\s*\*\s*\)\s*\([^()]*\)\s*\)"
_FNPTR_CAST_RE = None


def _fnptr_cast_regex():
    global _FNPTR_CAST_RE
    if _FNPTR_CAST_RE is None:
        names = set()
        for base in ("src", "include"):
            for path in (REPO / base).rglob("*"):
                if path.suffix not in (".c", ".h"):
                    continue
                rel = path.relative_to(REPO).as_posix()
                if rel.startswith(THIRD_PARTY + ("include/rw/", "include/cri", "include/sce/", "include/mw_")):
                    continue
                names.update(m.group(1) for m in _FNPTR_TYPEDEF.finditer(path.read_bytes().decode("latin-1")))
        typedefs = "|".join(map(re.escape, sorted(names)))
        alt = _FNPTR_CAST_DIRECT + (r"|\(\s*(?:%s)\s*\)" % typedefs if typedefs else "")
        _FNPTR_CAST_RE = re.compile(r"(?:%s)\s*&?\s*[A-Za-z_]\w*\b(?!\s*[(\[.>-])" % alt)
    return _FNPTR_CAST_RE


def fnptr_cast_sites(text):
    """Every function or local cast to a callback type in a function body TEXT (comments blanked)."""
    sites = []
    for m in _fnptr_cast_regex().finditer(text):
        # a cast of a call result or of a member reached through `->`/`.` ends in `(`/`.`/`>`: excluded by the lookahead
        sites.append(re.sub(r"\s+", " ", m.group(0)))
    return sites


def _fnptr_cast_allowlist():
    rows = {}
    if FNPTR_CAST_ALLOWLIST.is_file():
        for line in FNPTR_CAST_ALLOWLIST.read_text(encoding="utf-8").splitlines():
            if line.strip() and not line.startswith("#"):
                parts = [x.strip() for x in line.split("|")]
                if len(parts) >= 3:
                    rows[(parts[0], parts[1].lower())] = parts[2]
    return rows


def fnptr_cast_count(text, rel, key):
    """The number of casts to a callback type in a MATCH body (0 for an allowlisted function); sites land in FNPTR_CAST_SITES[(rel, key)]."""
    sites = fnptr_cast_sites(text)
    if not sites:
        return 0
    if (rel, key.lower()) in _fnptr_cast_allowlist():
        FNPTR_CAST_USED.add((rel, key.lower()))
        return 0
    FNPTR_CAST_SITES[(rel, key)] = sites
    return len(sites)


def fnptr_cast_stale():
    """Allowlist lines whose function no longer casts to a callback type (empty until the whole tree was scanned)."""
    if not BYTE_CURSOR_SCANNED:
        return []
    return sorted(set(_fnptr_cast_allowlist()) - FNPTR_CAST_USED)


# --- END fnptr_cast ---


def wide_sig_findings(out):
    """List every wide signature the gate would fail on, build/wide_sig_findings.json."""
    flagged = {k: v for k, v in claimed_flagged(True).items() if "wide_sig" in v[1]}
    rows = [{"function": k, "file": rel, "types": WIDE_SIG_SITES.get((rel, k), [])} for k, (rel, _h) in sorted(flagged.items())]
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_text(json.dumps(rows, indent=1))
    for r in rows:
        print(f"WIDESIG {r['file']} FUN_{r['function']}: {', '.join(r['types'])}")
    print(f"wide signatures: {len(rows)} function(s) in claimed-MATCH definitions; wrote {out}")
    for rel, key in wide_sig_stale():
        print(f"stale wide_sig_allowlist line: {rel} | {key}")
    return 1 if rows or wide_sig_stale() else 0


# --- END widesig ---

# --- BEGIN launder ---

# Pointer/integer laundering (--launder): `(uintptr_t)x`, `(int)(uintptr_t)&arr[i]` and `(u32)&x` hold, compute or pass an
# address through an integer. A pointer stored in an int local or field, an int-returning wrapper that is really a
# pointer-returning function and an `(int)&arr[i]` selection each hide the object's real pointer type; retype the local or
# field, fix the prototype, or use a pointer-typed local. Exempt by use: an address that is only masked or reduced
# (`(u32)p & 0xf`, `(uintptr_t)p % 16`, `(u32)&x >> 4`: alignment tests, hashing). Genuine address-as-integer uses (DMA, VU
# and hardware registers, SDK APIs taking u32 addresses, printing, handles that really are integers) are reviewed one by one in
# config/launder_allowlist.txt:
#     file | FUN address or inline:file:name | snippet of the cast expression | reason
LAUNDER_ALLOWLIST = REPO / "config" / "launder_allowlist.txt"
_LAUNDER_INT = r"(?:u8|s8|u16|s16|u32|s32|u64|s64|int|unsigned|unsigned\s+int|long|unsigned\s+long|size_t|ptrdiff_t|intptr_t)"
LAUNDER_UINTPTR = re.compile(r"\(\s*(?:const\s+)?u?intptr_t\s*\)\s*")
LAUNDER_ADDR = re.compile(r"\(\s*" + _LAUNDER_INT + r"\s*\)\s*&(?!&)\s*")
_LAUNDER_REDUCE = re.compile(r"\s*(?:&\s*(?:0x[0-9A-Fa-f]+|\d+)\b|%\s*\d+|>>\s*\d+)")
_LAUNDER_CACHE = {}


def launder_sites(text):
    """-> [(offset, snippet)] of the pointer/integer laundering casts in TEXT (comments already blanked) that are not
    only masked or reduced."""
    found = {}
    for rx in (LAUNDER_UINTPTR, LAUNDER_ADDR):
        for m in rx.finditer(text):
            i = m.end()
            if rx is LAUNDER_UINTPTR and text[i:i + 1] == "&":
                i += 1
            end = _lvalue_end(text, i)
            if end == i:
                continue
            if _LAUNDER_REDUCE.match(text[end:end + 14]):
                continue
            before = text[max(0, m.start() - 16):m.start()]
            if re.search(r"(?:0x[0-9A-Fa-f]+|\b\d+)\s*&\s*\(?\s*$", before):
                continue
            found.setdefault(m.start(), re.sub(r"\s+", " ", text[m.start():end]))
    return sorted(found.items())


def _launder_allowlist():
    if "allow" not in _LAUNDER_CACHE:
        rows = []
        if LAUNDER_ALLOWLIST.is_file():
            for line in LAUNDER_ALLOWLIST.read_text(encoding="utf-8").splitlines():
                if line.strip() and not line.startswith("#"):
                    parts = [x.strip() for x in line.split("|")]
                    if len(parts) >= 4:
                        rows.append((parts[0], parts[1].lower(), _pun_norm(parts[2])))
        _LAUNDER_CACHE["allow"] = rows
    return _LAUNDER_CACHE["allow"]


def launder_allowed(rel, key, snippet):
    norm = _pun_norm(snippet)
    return any(f == rel and k == key.lower() and s in norm for f, k, s in _launder_allowlist())


LAUNDER_SITES = {}


def launder_count(text, rel, key):
    """The number of un-allowlisted laundering casts in a function body TEXT (comments blanked); the sites land in
    LAUNDER_SITES[(rel, key)] for the gate's report."""
    sites = []
    for _off, snip in launder_sites(text):
        if not launder_allowed(rel, key, snip):
            sites.append(snip)
    if sites:
        LAUNDER_SITES[(rel, key)] = sites
    return len(sites)


def launder_findings(out):
    """List every laundering site the gate would fail on, build/launder_findings.json."""
    flagged = {k: v for k, v in claimed_flagged(True, launder=True).items() if "launder" in v[1]}
    rows = [{"function": k, "file": rel, "sites": LAUNDER_SITES.get((rel, k), [])} for k, (rel, _h) in sorted(flagged.items())]
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_text(json.dumps(rows, indent=1))
    for r in rows:
        for s in r["sites"]:
            print(f"LAUNDER {r['file']} {r['function']}: {s}")
    print(f"pointer/integer laundering: {len(rows)} function(s) in claimed-MATCH bodies; wrote {out}")
    return 1 if rows else 0


# --- END launder ---

# --- BEGIN argcast ---

# A POINTER cast, or a cast between a pointer and an integer, on a call ARGUMENT or on a returned value (--argcast):
# `FUN_003c5220((NmContext*)gFclCombineContext)`, `f((DatUnit*)unit)` with a `u32 unit`, `return (NmContext*)task;`, `g((void*)0x44)`,
# `h((u32)&x)`. A cast on the argument is the caller's way of making the call compile against a callee whose declared type is
# not what the value has: the parameter, the local that carries the value, the field or the return type is typed wrongly, or the
# value really is another type and the cast hides it. Every one of them is a per-call steering cast; type the parameter, the local
# or the callee instead. Exempt: a value-converting integer cast (`(u8)x`, `(s16)y`: the operand is no pointer), the cast of
# NULL/0, and a cast from a void * to a struct pointer (a void * has no type of its own: a work area or payload viewed as its
# real struct is not steering). A cast of a void * to a byte or scalar pointer is not exempt (that is a re-typed view of the same
# bytes), nor is a cast between two struct pointers, an integer in a pointer slot, a pointer in an integer slot or an identity cast.
# Never grandfathered; a reviewed site is one line of config/argcast_allowlist.txt:
#     file | FUN address or inline:file:name | cast expression as written | reason (what removing the cast does)
# A line that no longer matches a site fails the gate; the list may only shrink.
ARGCAST_ALLOWLIST = REPO / "config" / "argcast_allowlist.txt"
ARGCAST_SITES = {}
ARGCAST_USED = set()
ARGCAST_SCANNED = False
_ARGCAST_CACHE = {}
_AC_FLOAT = {"float", "double"}
_AC_VOIDP_PRODUCERS = {"RwMalloc", "RwCalloc", "RwRealloc", "malloc", "calloc", "realloc"}
_AC_BINOPS = {"+", "-", "*", "/", "%", "&", "|", "^", "<<", ">>", "&&", "||", "==", "!=", "<", ">", "<=", ">=", "?", ":", "=",
              ",", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}
_AC_UNARY = ("&", "*", "-", "+", "!", "~", "++", "--")
_AcTy = namedtuple("_AcTy", "spec ptr dims fn")
ArgcastSite = namedtuple("ArgcastSite", "expr why line callee arg")
_AC_INT_TY = _AcTy(("words", ["int"]), 0, (), False)


def _ac_resolve(scope, ty):
    """Follow typedef names and struct tags of TY (an _AcTy): the result's spec is words, an Agg, an enum or an unknown name."""
    spec, ptr, dims, fn = ty
    for _ in range(16):
        if spec and spec[0] == "name":
            td = scope._find("typedefs", spec[1])
            if td is None:
                break
            sp2, decl = td
            ptr += decl.ptr
            dims = tuple(decl.dims) + tuple(dims)
            fn = fn or decl.fnptr
            spec = sp2
        else:
            break
    if spec and spec[0] == "tag":
        agg = scope._find("aggs", spec[1])
        if agg is not None:
            spec = ("agg", agg)
    return _AcTy(spec, ptr, tuple(dims), fn)


def _ac_kind(scope, ty):
    """voidp | ptr | int | float | agg | fn | None (unknown) for the type TY."""
    if not isinstance(ty, _AcTy):
        return None
    spec, ptr, dims, fn = _ac_resolve(scope, ty)
    if fn:
        return "fn"
    if ptr > 0 or dims:
        if ptr == 1 and not dims and spec and spec[0] == "words" and spec[1] == ["void"]:
            return "voidp"
        return "ptr"
    if spec is None:
        return None
    if spec[0] == "words":
        words = set(spec[1])
        if words & _AC_FLOAT:
            return "float"
        return None if words == {"void"} else "int"
    if spec[0] == "enum":
        return "int"
    if spec[0] == "agg":
        return "agg"
    if spec[0] == "name":
        info = _SCALAR_NAMES.get(spec[1])
        if info:
            return "float" if info[1] == "float" else "int"
    return None


def _ac_points_to_struct(scope, ty):
    spec, ptr, dims, _fn = _ac_resolve(scope, ty)
    return bool(spec and spec[0] == "agg" and (ptr >= 1 or dims))


def _ac_scratch(scope):
    """A throwaway child of SCOPE for parsing declarations: the parser keeps its position and the struct bodies it meets in the scope
    it runs on, which must not be the shared header scope (the union gate reads that one)."""
    tmp = CTypes(scope)
    tmp.file, tmp.vendor, tmp.lines = "argcast", False, []
    return tmp


def _ac_decls(scope, toks, a, b, env):
    """Record every declaration found at a statement start in toks[a:b] into ENV {name: _AcTy}."""
    scope.toks = toks
    i, start = a, True
    while i < b:
        t = toks[i]
        if t.text in (";", "{", "}"):
            start = True
            i += 1
            continue
        if start and t.kind == "id" and t.text not in ("return", "else", "goto"):
            stmt = []
            for tk in toks[i:i + 10]:
                if tk.text == ";":
                    break
                stmt.append(tk)
            if _is_declaration(stmt):
                spec, j = scope._spec(i)
                if spec is not None:
                    while j < b and toks[j].text != ";":
                        decl, j2 = scope._declarator(j)
                        if decl.name:
                            env[decl.name] = _AcTy(spec, decl.ptr, tuple(decl.dims), decl.fnptr)
                        j = j2
                        if j < b and toks[j].text == ",":
                            j += 1
                        elif j < b and toks[j].text != ";":
                            j += 1
                    i, start = j, False
                    continue
        start = False
        i += 1


def _ac_env(scope, toks):
    """{name: _AcTy} of the parameters and the locals of the function whose tokens are TOKS."""
    env = {}
    scope = _ac_scratch(scope)
    scope.toks = toks
    n = len(toks)
    brace = next((i for i, t in enumerate(toks) if t.text == "{"), n)
    popen = next((i for i, t in enumerate(toks[:brace]) if t.text == "("), None)
    if popen is not None:
        pclose = scope._skip_balanced(popen)
        j = popen + 1
        while j < pclose - 1:
            spec, j2 = scope._spec(j)
            if spec is not None:
                decl, j3 = scope._declarator(j2)
                if decl.name:
                    env[decl.name] = _AcTy(spec, decl.ptr, tuple(decl.dims), decl.fnptr)
                j = j3
            else:
                j = j2 + 1
            while j < pclose - 1 and toks[j].text != ",":
                j += 1
            j += 1
        _ac_decls(scope, toks, pclose, brace, env)          # K&R parameter declarations
    _ac_decls(scope, toks, brace, n, env)
    return env


def _ac_params(scope, toks, popen, pclose):
    """[_AcTy] of the parameters of the declarator whose parentheses are toks[popen:pclose]."""
    out, j = [], popen + 1
    while j < pclose - 1:
        spec, j2 = scope._spec(j)
        if spec is not None:
            decl, j3 = scope._declarator(j2)
            out.append(_AcTy(spec, decl.ptr, tuple(decl.dims), decl.fnptr))
            j = j3
        else:
            j = j2 + 1
        while j < pclose - 1 and toks[j].text != ",":
            j += 1
        j += 1
    return out


def _ac_top_symbols(scope, text):
    """{name: ("var", _AcTy, None) | ("fn", return _AcTy, [parameter _AcTy])} of the top-level declarations in TEXT."""
    out = {}
    scope = _ac_scratch(scope)
    toks = [t for t in lex(text) if t.kind != "pp"]
    scope.toks = toks
    n, i = len(toks), 0
    while i < n:
        t = toks[i]
        if t.text in (";", "}"):
            i += 1
            continue
        if t.text == "{":
            i = scope._skip_balanced(i)
            continue
        if t.kind == "id" and t.text == "typedef":
            while i < n and toks[i].text != ";":
                i = scope._skip_balanced(i) if toks[i].text in ("(", "[", "{") else i + 1
            continue
        if t.kind != "id":
            i += 1
            continue
        spec, j = scope._spec(i)
        if spec is None:
            i += 1
            continue
        while j < n and toks[j].text not in (";", "{"):
            k, ptr = j, 0
            while k < n and (toks[k].text == "*" or toks[k].text in _QUAL):
                ptr += toks[k].text == "*"
                k += 1
            if k + 1 < n and toks[k].kind == "id" and toks[k + 1].text == "(":
                end = scope._skip_balanced(k + 1)
                out.setdefault(toks[k].text, ("fn", _AcTy(spec, ptr, (), False), _ac_params(scope, toks, k + 1, end)))
                j = end
                while j < n and toks[j].text not in (";", "{", ","):
                    j += 1
                if j < n and toks[j].text == ",":
                    j += 1
                continue
            decl, j2 = scope._declarator(j)
            if decl.name:
                out.setdefault(decl.name, ("var", _AcTy(spec, decl.ptr, tuple(decl.dims), decl.fnptr), None))
            j = j2
            if j < n and toks[j].text == ",":
                j += 1
            elif j < n and toks[j].text not in (";", "{"):
                j += 1
        if j < n and toks[j].text == "{":
            j = scope._skip_balanced(j)
        i = j + (j < n and toks[j].text == ";")
    return out


def _ac_header_symbols():
    if "headers" not in _ARGCAST_CACHE:
        scope = _header_types()
        syms, vendor = {}, {}
        for path in sorted((REPO / "include").rglob("*.h")):
            rel = path.relative_to(REPO / "include").as_posix()
            for name, v in _ac_top_symbols(scope, path.read_text(encoding="utf-8", errors="replace")).items():
                syms.setdefault(name, v)
                if v[0] == "fn" and _is_vendor_header(rel):
                    vendor.setdefault(name, v[2])
        _ARGCAST_CACHE["headers"] = syms
        _ARGCAST_CACHE["vendor"] = vendor
    return _ARGCAST_CACHE["headers"]


def _ac_is_type(scope):
    return lambda name: name in _SCALAR_NAMES or scope._find("typedefs", name) is not None


def argcast_context(path):
    """-> (scope, symbols, is_type) of PATH's unit: the headers' types and symbols plus the unit's own (cached per unit)."""
    import sys
    sys.path.insert(0, str(REPO / "tools"))
    import srcunits
    key = str(srcunits.unit_of(Path(path)))
    if key not in _ARGCAST_CACHE:
        scope = CTypes(_header_types())
        text = unit_text(path)
        scope.read(text, "unit", False)
        syms = dict(_ac_header_symbols())
        syms.update(_ac_top_symbols(scope, text))
        _ARGCAST_CACHE[key] = (scope, syms, _ac_is_type(scope))
    return _ARGCAST_CACHE[key]


def _ac_match(toks, i):
    depth = 0
    for j in range(i, len(toks)):
        if toks[j].text in ("(", "[", "{"):
            depth += 1
        elif toks[j].text in (")", "]", "}"):
            depth -= 1
            if depth == 0:
                return j
    return len(toks) - 1


def _ac_unary_end(toks, i, is_type):
    """Index just past the unary (cast) expression that starts at toks[i]."""
    n = len(toks)
    while i < n and toks[i].text in _AC_UNARY:
        i += 1
    if i < n and toks[i].kind == "id" and toks[i].text == "sizeof":
        if i + 1 < n and toks[i + 1].text == "(":
            return _ac_match(toks, i + 1) + 1
        return _ac_unary_end(toks, i + 1, is_type)
    if i < n and toks[i].text == "(":
        close = _ac_match(toks, i)
        if _is_cast_content(toks[i + 1:close], is_type) and close + 1 < n:
            return _ac_unary_end(toks, close + 1, is_type)
        i = close + 1
    elif i < n and toks[i].kind in ("id", "num", "str", "chr"):
        i += 1
    else:
        return i
    while i < n:
        s = toks[i].text
        if s in ("->", ".") and i + 1 < n and toks[i + 1].kind == "id":
            i += 2
        elif s in ("[", "("):
            i = _ac_match(toks, i) + 1
        elif s in ("++", "--"):
            i += 1
        else:
            break
    return i


def _ac_cast_close(toks, k, is_type):
    """Is toks[k] (a `)`) the close of a cast?"""
    depth = 0
    for j in range(k, -1, -1):
        if toks[j].text == ")":
            depth += 1
        elif toks[j].text == "(":
            depth -= 1
            if depth == 0:
                return _is_cast_content(toks[j + 1:k], is_type)
    return False


def _ac_member(agg, name, depth=0):
    for m in agg.members:
        if m.name == name:
            return m
    for m in agg.members:
        if m.name is None and m.spec and m.spec[0] == "agg" and depth < 4:
            found = _ac_member(m.spec[1], name, depth + 1)
            if found:
                return found
    return None


def _ac_cast_type(inner):
    """The _AcTy a cast's type tokens INNER name."""
    ptr = sum(1 for t in inner if t.text == "*")
    ids = [t.text for t in inner if t.kind == "id" and t.text not in _QUAL]
    if ids and ids[0] in ("struct", "union", "enum") and len(ids) >= 2:
        spec = ("enum", ids[1]) if ids[0] == "enum" else ("tag", ids[0] + " " + ids[1])
    elif ids and all(w in _BUILTIN_WORDS for w in ids):
        spec = ("words", ids)
    elif ids:
        spec = ("name", ids[-1])
    else:
        spec = None
    return _AcTy(spec, ptr, (), False)


def _ac_eval(ctx, env, toks, depth=0):
    """The type of the expression TOKS: an _AcTy, "null" for a literal null pointer, or None when it is not known."""
    scope, syms, is_type = ctx
    if depth > 12 or not toks:
        return None
    d, split = 0, None
    for k, t in enumerate(toks):
        if t.text in ("(", "[", "{"):
            d += 1
        elif t.text in (")", "]", "}"):
            d -= 1
        elif d == 0 and t.text in _AC_BINOPS and k > 0:
            prev = toks[k - 1].text
            if t.text in ("&", "*", "-", "+") and (prev in _AC_BINOPS or prev in ("(", "return")):
                continue                                           # a unary operator
            if prev == ")" and _ac_cast_close(toks, k - 1, is_type):
                continue                                           # `(T)-x`, `(T)&x`
            split = k
            break
    if split is not None:
        op = toks[split].text
        if op in ("?", ":", "=", ",") or (op.endswith("=") and op not in ("==", "!=", "<=", ">=")):
            return None
        if op in ("+", "-"):
            for part in (toks[:split], toks[split + 1:]):
                ty = _ac_eval(ctx, env, part, depth + 1)
                if _ac_kind(scope, ty) in ("ptr", "voidp"):
                    return ty
        return _AC_INT_TY
    i, prefix = 0, []
    while i < len(toks) and toks[i].text in _AC_UNARY:
        prefix.append(toks[i].text)
        i += 1
    got = _ac_primary(ctx, env, toks, i, depth)
    if got is None or got[0] is None:
        return None
    ty = got[0]
    for op in reversed(prefix):
        if ty == "null" or not isinstance(ty, _AcTy):
            return None
        if op == "&":
            ty = _AcTy(ty.spec, ty.ptr + 1, tuple(ty.dims[1:]), ty.fn)
        elif op == "*":
            if ty.dims:
                ty = _AcTy(ty.spec, ty.ptr, tuple(ty.dims[1:]), ty.fn)
            elif ty.ptr > 0:
                ty = _AcTy(ty.spec, ty.ptr - 1, (), ty.fn)
            else:
                return None
        elif op == "!":
            return _AC_INT_TY
    return ty


def _ac_primary(ctx, env, toks, i, depth):
    scope, syms, is_type = ctx
    n = len(toks)
    if i >= n:
        return None
    t, ty, j = toks[i], None, i
    if t.kind == "num":
        ty, j = ("null" if re.fullmatch(r"0[uUlL]*", t.text) else _AC_INT_TY), i + 1
    elif t.kind == "chr":
        ty, j = _AC_INT_TY, i + 1
    elif t.kind == "str":
        ty, j = _AcTy(("words", ["char"]), 1, (), False), i + 1
    elif t.text == "(":
        close = _ac_match(toks, i)
        inner = toks[i + 1:close]
        if _is_cast_content(inner, is_type):
            return _ac_cast_type(inner), _ac_unary_end(toks, close + 1, is_type)
        ty, j = _ac_eval(ctx, env, inner, depth + 1), close + 1
    elif t.kind == "id":
        name = t.text
        if name == "NULL":
            ty, j = "null", i + 1
        elif name == "sizeof":
            return _AC_INT_TY, n
        elif name in env:
            ty, j = env[name], i + 1
        elif name in syms:
            kind, vt, _params = syms[name]
            ty, j = (vt if kind == "var" else ("fn", vt)), i + 1
        elif name in _AC_VOIDP_PRODUCERS and i + 1 < n and toks[i + 1].text == "(":
            ty, j = ("fn", _AcTy(("words", ["void"]), 1, (), False)), i + 1
        else:
            return None
    else:
        return None
    while j < n and ty is not None:
        s = toks[j].text
        if s in ("->", ".") and j + 1 < n and toks[j + 1].kind == "id":
            if not isinstance(ty, _AcTy):
                return None
            base = _ac_resolve(scope, ty)
            if not base.spec or base.spec[0] != "agg":
                return None
            member = _ac_member(base.spec[1], toks[j + 1].text)
            if member is None:
                return None
            ty, j = _AcTy(member.spec, member.ptr, tuple(member.dims), member.fnptr), j + 2
        elif s == "[":
            if not isinstance(ty, _AcTy):
                return None
            base = _ac_resolve(scope, ty)
            if base.dims:
                ty = _AcTy(base.spec, base.ptr, tuple(base.dims[1:]), base.fn)
            elif base.ptr > 0:
                ty = _AcTy(base.spec, base.ptr - 1, (), base.fn)
            else:
                return None
            j = _ac_match(toks, j) + 1
        elif s == "(":
            if isinstance(ty, tuple) and not isinstance(ty, _AcTy) and len(ty) == 2 and ty[0] == "fn":
                ty = ty[1]
            else:
                return None
            j = _ac_match(toks, j) + 1
        elif s in ("++", "--"):
            j += 1
        else:
            break
    if isinstance(ty, tuple) and not isinstance(ty, _AcTy):
        return None
    return ty, j


def _ac_text(inner, operand):
    """The cast expression as written, spaced the way C reads (`(NmContext*)task`, `(unsigned char*)data[2]`)."""
    words = []
    for t in inner:
        words.append(t.text)
    typ = re.sub(r"\s+\*", "*", " ".join(words))
    ops = []
    for t in operand:
        ops.append(t.text)
    body = ""
    for k, w in enumerate(ops):
        if k and operand[k - 1].kind in ("id", "num") and operand[k].kind in ("id", "num"):
            body += " "
        body += w
    return "(" + typ + ")" + body


def _ac_sdk_slot(callee, argi):
    """Does the SDK declare the parameter ARGI of CALLEE as a void *? (An SDK entry that takes a void * for an integer value,
    RwRenderStateSet(state, (void*)TRUE), is called with the cast by design; the SDK's prototypes are not ours to retype.)"""
    if callee.startswith("*"):
        return _SDK_VOIDP_FNPTRS.get(callee[1:]) == argi
    _ac_header_symbols()
    params = _ARGCAST_CACHE["vendor"].get(callee)
    return bool(params) and 0 <= argi < len(params) and params[argi].ptr == 1 and params[argi].spec == ("words", ["void"])


# Function-pointer typedefs the vendor headers declare with a void * for an integer value: a call through a variable of one of them,
# (*setState)(rwRENDERSTATEZTESTENABLE, (void*)TRUE), is the SDK's own RwRenderStateSet macro written out and is exempt like it.
_SDK_VOIDP_FNPTRS = {"RwRenderStateSetFunc": 1}


def _ac_fnptr_callee(ctx, env, toks, open_paren):
    """The callee marker "*TypedefName" of the call whose '(' is toks[OPEN_PAREN] when it goes through a `(*name)` variable of a
    function-pointer typedef the vendor headers declare (see _SDK_VOIDP_FNPTRS), else None."""
    k = open_paren - 1
    if k < 3 or toks[k].text != ")" or toks[k - 1].kind != "id" or toks[k - 2].text != "*" or toks[k - 3].text != "(":
        return None
    ty = _ac_eval(ctx, env, [toks[k - 1]])
    if not isinstance(ty, tuple) or ty.spec is None or ty.spec[0] != "name" or ty.spec[1] not in _SDK_VOIDP_FNPTRS:
        return None
    return "*" + ty.spec[1]


def _ac_classify(ctx, env, toks, close, inner, callee=None, argi=-1):
    """-> (cast expression, why) when the cast ending at toks[close] is flagged, else None."""
    scope, _syms, is_type = ctx
    target = _ac_cast_type(inner)
    tkind = _ac_kind(scope, target)
    end = _ac_unary_end(toks, close + 1, is_type)
    operand = toks[close + 1:end]
    if not operand or tkind not in ("ptr", "voidp", "int"):
        return None
    oty = _ac_eval(ctx, env, operand)
    okind = _ac_kind(scope, oty)
    text = _ac_text(inner, operand)
    if tkind == "int":
        return (text, "pointer->integer") if okind in ("ptr", "voidp") else None
    if oty == "null":
        return None
    if tkind == "voidp" and okind in ("int", "float", None) and callee and _ac_sdk_slot(callee, argi):
        return None
    if okind == "voidp" and _ac_points_to_struct(scope, target):
        return None
    if okind in ("ptr", "voidp"):
        a, b = _ac_resolve(scope, oty), _ac_resolve(scope, target)
        if a.spec == b.spec and a.ptr == b.ptr and a.spec is not None:
            return text, "identity"
        return text, ("void*->non-struct pointer" if okind == "voidp" else "pointer->pointer")
    return text, {"int": "integer->pointer", "fn": "function->pointer", "agg": "struct->pointer", "float": "float->pointer",
                  None: "unknown->pointer"}[okind]


def argcast_sites(text, ctx):
    """-> [ArgcastSite(expr, why, line, callee, arg)] for the casts in the function TEXT (comments blanked) that sit on a call
    argument or a returned value and are not exempt (value-converting integer casts, NULL, void * to a struct pointer); LINE counts
    from 1 at the first line of TEXT, CALLEE and ARG name the call and the argument index (None, -1 for a returned value)."""
    toks = [t for t in lex(text) if t.kind != "pp"]
    scope, _syms, is_type = ctx
    env = _ac_env(scope, toks)
    sites, frames, popped, n = [], [], None, len(toks)
    for i, t in enumerate(toks):
        s = t.text
        top = frames[-1] if frames else None
        if t.kind in ("str", "chr", "num"):
            continue
        if t.kind == "id":
            if s in ("else", "do") and top is not None and top.kind in ("block", "top"):
                top.start = i + 1
            continue
        if s == "(":
            kind = _paren_kind(toks, i, popped, is_type)
            if kind == "group":
                close = _ac_match(toks, i)
                inner = toks[i + 1:close]
                if close + 1 < n and _is_cast_content(inner, is_type):
                    prev = toks[i - 1].text if i else ""
                    if (top is not None and top.kind == "call" and prev in ("(", ",")) or prev == "return":
                        callee, argi = None, -1
                        if top is not None and top.kind == "call" and top.open > 0 and toks[top.open - 1].kind == "id":
                            callee = toks[top.open - 1].text
                            depth, argi = 0, 0
                            for k in range(top.open + 1, i):
                                depth += toks[k].text in ("(", "[", "{")
                                depth -= toks[k].text in (")", "]", "}")
                                argi += depth == 0 and toks[k].text == ","
                        if callee is None and top is not None and top.kind == "call" and top.open > 0:
                            depth, argi = 0, 0
                            for k in range(top.open + 1, i):
                                depth += toks[k].text in ("(", "[", "{")
                                depth -= toks[k].text in (")", "]", "}")
                                argi += depth == 0 and toks[k].text == ","
                            callee = _ac_fnptr_callee(ctx, env, toks, top.open)
                        site = _ac_classify(ctx, env, toks, close, inner, callee, argi)
                        if site:
                            sites.append(ArgcastSite("return " + site[0] if prev == "return" else site[0], site[1], t.line, callee, argi))
            frames.append(_Frame(kind, i))
        elif s == "[":
            frames.append(_Frame("index", i))
        elif s in (")", "]"):
            if top is not None and top.kind in _PAREN_FRAMES:
                frames.pop()
                popped = (top.kind, top.open, i)
        elif s == "{":
            frames.append(_Frame(_brace_kind(toks, i, frames, popped), i, i + 1))
        elif s == "}":
            while frames and frames[-1].kind in _PAREN_FRAMES:
                frames.pop()
            if frames and frames[-1].kind in ("block", "record", "init"):
                frames.pop()
    return sites


def argcast_sites_in(text, types=""):
    """The sites of a function TEXT against the type declarations in TYPES alone (tests, a quick look at one snippet)."""
    scope = CTypes()
    scope.read(types, "types", False)
    syms = _ac_top_symbols(scope, types)
    return argcast_sites(_blank_comments(text), (scope, syms, _ac_is_type(scope)))


def _argcast_allowlist():
    if "allow" not in _ARGCAST_CACHE:
        rows = []
        if ARGCAST_ALLOWLIST.is_file():
            for line in ARGCAST_ALLOWLIST.read_text(encoding="utf-8").splitlines():
                if line.strip() and not line.startswith("#"):
                    parts = [x.strip() for x in line.split(" | ")]      # a cast expression may hold a `|`
                    if len(parts) >= 4:
                        rows.append((parts[0], parts[1].lower(), _pun_norm(parts[2])))
        _ARGCAST_CACHE["allow"] = rows
    return _ARGCAST_CACHE["allow"]


def argcast_count(text, rel, key, path):
    """The number of un-allowlisted argument/return casts in a function body TEXT (comments blanked); the sites land in
    ARGCAST_SITES[(rel, key)] for the gate's report, and the allowlist lines that excuse one are marked used."""
    allow = _argcast_allowlist()
    sites = []
    for expr, why, _line, _callee, _arg in argcast_sites(text, argcast_context(path)):
        norm = _pun_norm(expr)
        hit = [row for row in allow if row[0] == rel and row[1] == key.lower() and row[2] == norm]
        if hit:
            ARGCAST_USED.update(hit)
        else:
            sites.append(f"{expr}  [{why}]")
    if sites:
        ARGCAST_SITES[(rel, key)] = sites
    return len(sites)


def argcast_stale():
    """Allowlist lines that excuse no site any more (empty until the whole tree was scanned)."""
    if not ARGCAST_SCANNED:
        return []
    return sorted(set(_argcast_allowlist()) - ARGCAST_USED)


def argcast_findings(out):
    """List every argument/return cast the gate would fail on, build/argcast_findings.json (a count by kind and by file)."""
    global ARGCAST_SCANNED
    flagged = {k: v for k, v in claimed_flagged(True, argcast=True).items() if "argcast" in v[1]}
    ARGCAST_SCANNED = True
    rows = [{"function": k, "file": rel, "sites": ARGCAST_SITES.get((rel, k), [])} for k, (rel, _h) in sorted(flagged.items())]
    kinds, files = Counter(), Counter()
    for r in rows:
        for s in r["sites"]:
            kinds[s.rsplit("[", 1)[-1].rstrip("]")] += 1
            files[r["file"]] += 1
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_text(json.dumps({"functions": len(rows), "sites": sum(files.values()), "by_kind": dict(kinds),
                                      "by_file": dict(files.most_common(40)), "rows": rows}, indent=1))
    for r in rows:
        for s in r["sites"]:
            print(f"ARGCAST {r['file']} {r['function']}: {s}")
    print(f"argument/return casts: {sum(files.values())} site(s) in {len(rows)} claimed-MATCH function(s) "
          f"({', '.join(f'{k} {v}' for k, v in kinds.most_common())}); wrote {out}")
    stale = argcast_stale()
    for rel, key, snippet in stale:
        print(f"stale argcast_allowlist line: {rel} | {key} | {snippet}")
    return 1 if rows or stale else 0


# --- END argcast ---

# --- BEGIN rwslots ---
# ---------------------------------------------------------------------------------------------
# Pointer locals to RenderWare device slots and second names of the engine globals (--rwslots,
# report only). A local that holds the address of a member of rwGlobals.device and is called through,
#
#     setState = &rwGlobals.device.setRenderState;   (*setState)(rwRENDERSTATEZTESTENABLE, NULL);
#
# is the decompiler's reading of the saved register retail keeps for the slot. The SDK spells these
# calls as macros over RWSRCGLOBAL(device) (RwRenderStateSet, RwIm2DRenderPrimitive, RwIm2DRenderLine,
# RwIm2DRenderTriangle, RwIm2DGetNearScreenZ; include/rw/rwplcore.h), and with the macros the compiler
# forms the slot address, keeps it in a saved register and re-forms it per block by itself: h_dbprt
# 001053f0, brp_param 00278550, br_panel 002350f0 and k_spipe 0019ab80 were NONMATCHING on the colours
# of such locals and MATCH with the macros. The check lists every `name = &rwGlobals.device.member`
# in first-party sources (assignments and initialisers), per function, with the marker's status; the
# same holds for `name = &rwGlobals.memFuncs.RwMalloc` (RwMalloc/RwFree/RwRealloc/RwCalloc macros).
#
# The same report lists the second names of the engine globals: an identifier that carries an address
# inside the rwGlobals object (`D_009600A0_abs`, `DAT_0096017c_abs`, `DAT_00960088`; rwGlobals is
# 0x00960070..0x0096019B and RwEngineInstance is its address in this build) declares a slot of
# rwGlobals a second time under another type. The member it stands for is printed next to it.
#
# Alone the report never fails; with --gate the sites in MATCH functions and the file-scope second names
# are a gate (rwslot_gate below). Clean them one unit at a time with tools/verify.py.
RWSLOT_SITE = re.compile(r"\b(\w+)\s*=\s*&\s*rwGlobals\s*\.\s*(?:device|memFuncs)\s*\.\s*(\w+)")
RWGLOBALS_BASE, RWGLOBALS_SIZE = 0x00960070, 0x12C
RWSLOT_ALIAS = re.compile(r"\b([A-Za-z]\w*?_0*(96[0-9A-Fa-f]{4})(?:_\w+)?)\b")
RWGLOBALS_MEMBERS = (
    (0x000, 4, "currCamera"), (0x004, 4, "currWorld"),
    (0x010, 4, "device.gammaCorrection"), (0x014, 4, "device.fpSystem"), (0x018, 4, "device.zBufferNear"),
    (0x01C, 4, "device.zBufferFar"), (0x020, 4, "device.setRenderState"), (0x024, 4, "device.getRenderState"),
    (0x028, 4, "device.fpIm2DRenderLine"), (0x02C, 4, "device.fpIm2DRenderTriangle"),
    (0x030, 4, "device.fpIm2DRenderPrimitive"), (0x034, 4, "device.fpIm2DRenderIndexedPrimitive"),
    (0x048, 0x74, "stdFunc"), (0x0BC, 8, "dirtyFrameList"), (0x0CC, 4, "stringCopy"),
    (0x108, 4, "memFuncs.RwMalloc"), (0x10C, 4, "memFuncs.RwFree"), (0x110, 4, "memFuncs.RwRealloc"),
    (0x114, 4, "memFuncs.RwCalloc"), (0x118, 4, "internalMalloc"), (0x11C, 4, "internalFree"),
    (0x124, 4, "engineInitialized"), (0x128, 4, "resArenaSize"),
)


def rwglobals_member(address):
    """`rwGlobals.member` (or `rwGlobals+0xNN`) for an address inside the object, None outside it."""
    offset = address - RWGLOBALS_BASE
    if not 0 <= offset < RWGLOBALS_SIZE:
        return None
    for start, size, name in RWGLOBALS_MEMBERS:
        if start <= offset < start + size:
            return "rwGlobals." + name + ("" if offset == start else f"+0x{offset - start:x}")
    return f"rwGlobals+0x{offset:x}"


def rwslot_sites(text):
    """(line number, local, device member) of every `local = &rwGlobals.device.member` in TEXT
    (comments and strings blanked by the caller)."""
    return [(text.count(chr(10), 0, m.start()) + 1, m.group(1), m.group(2)) for m in RWSLOT_SITE.finditer(text)]


def rwslot_alias_sites(text):
    """(line number, identifier, member) of every identifier in TEXT whose name carries an address
    inside rwGlobals (comments and strings blanked by the caller)."""
    out = []
    for m in RWSLOT_ALIAS.finditer(text):
        member = rwglobals_member(int(m.group(2), 16))
        if member is not None:
            out.append((text.count(chr(10), 0, m.start()) + 1, m.group(1), member))
    return out


def _rwslot_owner(marks, line):
    owner = [mk for mk in marks if mk[0] <= line]
    if not owner:
        return "file scope", "-"
    _at, addr, tag = owner[-1]
    return addr, "NONMATCHING" if "NONMATCHING" in tag else ("STUB" if "STUB" in tag else "MATCH")


def rwslot_findings(out, quiet=False):
    """Report only: the pointer locals to rwGlobals.device members and the second names of
    rwGlobals slots, build/rwslot_findings.json."""
    rows, aliases = [], []
    paths = sorted((REPO / "src").rglob("*.c")) + sorted((REPO / "src").rglob("*.h")) + sorted((REPO / "include").rglob("*.h"))
    for path in paths:
        rel = path.relative_to(REPO).as_posix()
        if rel.startswith(THIRD_PARTY) or rel.startswith("include/rw/"):
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        if "rwGlobals" not in text and "96" not in text:
            continue
        lines = text.splitlines()
        marks = [(i + 1, m.group(1).lower(), l) for i, l in enumerate(lines) for m in [MARK.match(l)] if m]
        blank = _blank_comments(text)
        for line, local, member in rwslot_sites(blank):
            addr, status = _rwslot_owner(marks, line)
            rows.append({"file": rel, "function": addr, "status": status, "line": line, "local": local, "member": member})
        for line, name, member in rwslot_alias_sites(blank):
            addr, status = _rwslot_owner(marks, line)
            aliases.append({"file": rel, "function": addr, "status": status, "line": line, "name": name, "member": member})
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_text(json.dumps({"locals": rows, "aliases": aliases}, indent=1))
    per_file = Counter(r["file"] for r in rows)
    for rel, n in ([] if quiet else sorted(per_file.items(), key=lambda kv: (-kv[1], kv[0]))):
        funcs = sorted({(r["function"], r["status"]) for r in rows if r["file"] == rel})
        open_ = [f for f, s in funcs if s != "MATCH"]
        note = f" (not MATCH: {', '.join(open_)})" if open_ else ""
        print(f"RWSLOT {rel}: {n} site(s) in {len(funcs)} function(s){note}")
    alias_files = Counter(a["file"] for a in aliases)
    for rel, n in ([] if quiet else sorted(alias_files.items(), key=lambda kv: (-kv[1], kv[0]))):
        names = sorted({(a["name"], a["member"]) for a in aliases if a["file"] == rel})
        uses = sum(1 for a in aliases if a["file"] == rel and a["function"] != "file scope")
        print(f"RWALIAS {rel}: {n} occurrence(s), {uses} inside functions: " + ", ".join(f"{nm} = {mb}" for nm, mb in names))
    functions = {(r["file"], r["function"]) for r in rows}
    matched = {(r["file"], r["function"]) for r in rows if r["status"] == "MATCH"}
    print(f"rwGlobals.device slot pointer locals: {len(rows)} site(s), {len(functions)} function(s) "
          f"({len(matched)} claimed MATCH), {len(per_file)} unit(s)")
    alias_funcs = {(a["file"], a["function"]) for a in aliases if a["function"] != "file scope"}
    alias_matched = {(a["file"], a["function"]) for a in aliases if a["status"] == "MATCH"}
    print(f"second names of rwGlobals slots: {len({a['name'] for a in aliases})} name(s), {len(aliases)} occurrence(s), "
          f"{len(alias_funcs)} function(s) ({len(alias_matched)} claimed MATCH), {len(alias_files)} file(s)")
    print(f"report only; wrote {out}")
    return 0


# The gate (--rwslots with --gate): a site in a MATCH function, or a second name declared at file scope,
# fails unless config/rwslots_allowlist.txt lists it. One line per (file, function, name):
#
#   file | FUN address (or `file scope`) | local or alias name | measured: ... / pending: ...
#
# "measured:" is a function the macro form measurably moves off nd 0 (retail kept the slot in a register);
# "pending:" is a site that has not been cleaned yet. An entry whose site is gone is stale and fails
# too, so the list can only shrink. NONMATCHING functions are not gated.
RWSLOT_ALLOWLIST = REPO / "config" / "rwslots_allowlist.txt"


def rwslot_allowlist():
    rows = {}
    if RWSLOT_ALLOWLIST.is_file():
        for line in RWSLOT_ALLOWLIST.read_text(encoding="utf-8").splitlines():
            if line.strip() and not line.startswith("#"):
                parts = [x.strip() for x in line.split("|")]
                if len(parts) >= 4:
                    rows[(parts[0], parts[1].lower(), parts[2])] = parts[3]
    return rows


def rwslot_gate_rows(locals_, aliases, allow):
    """(sites not in ALLOW, ALLOW keys that match no site) for the --rwslots findings; only MATCH functions and
    file-scope second names count."""
    seen = {}
    for r in locals_:
        if r["status"] == "MATCH":
            seen.setdefault((r["file"], r["function"].lower(), r["local"]), r["line"])
    for a in aliases:
        if a["status"] == "MATCH" or a["function"] == "file scope":
            seen.setdefault((a["file"], a["function"].lower(), a["name"]), a["line"])
    new = sorted((k, line) for k, line in seen.items() if k not in allow)
    stale = sorted(k for k in allow if k not in seen)
    return new, stale


def rwslot_gate(out):
    data = json.load(open(out))
    allow = rwslot_allowlist()
    new, stale = rwslot_gate_rows(data["locals"], data["aliases"], allow)
    for (rel, fn, name), line in new:
        where = fn if fn == "file scope" else "FUN_" + fn
        print(f"RWSLOT {rel}:{line} {where}: {name} is a device-slot pointer local or second name; use the SDK macro "
              "(RwRenderStateSet, RwIm2DRenderTriangle, RwMalloc, ...) or list it in config/rwslots_allowlist.txt with its measured nd")
    for rel, fn, name in stale:
        print(f"RWSLOT allowlist entry no longer matches a site, delete it: {rel} | {fn} | {name}")
    kinds = Counter(v.split(":")[0] for v in allow.values())
    print(f"rwslots gate: {len(new)} un-allowlisted site(s), {len(stale)} stale allowlist entr(ies), "
          f"{len(allow) - len(stale)} allowlisted ({kinds.get('measured', 0)} measured, {kinds.get('pending', 0)} pending)")
    return 1 if (new or stale) else 0


# --- END rwslots ---

# --- BEGIN unions ---
# ---------------------------------------------------------------------------------------------
# Union dual views (--unions). A union that overlays one field's bytes under two types is the
# decompiler's way to read the same data twice: an integer handle and a pointer, a u64 over
# narrower members to pass or copy by value, a signed and an unsigned twin. The honest forms are
# one real type per field, or a real struct passed by value. The check reads the unions of
# include/ and src/ (first-party; vendor trees are skipped), lays every member out (natural
# alignment, 4-byte pointers) and compares the leaves that share bytes:
#
#   int_ptr    an integer leaf and a pointer leaf of different members share bytes
#   wide_int   a 64-bit integer leaf shares bytes with a narrower integer, a float or a pointer
#              leaf of another member
#   sign_twin  two integer leaves of different members cover the same bytes with the same width,
#              one signed and one unsigned
#
# A union is exempt when its opening line (the `union` keyword's, or the `{`'s) carries
# `/* tagged: <field> */`: different members are then used for different kinds of object, selected
# by the discriminant field named there. No grandfathering: a first-party finding fails the gate.

UNION_TAG = re.compile(r"/\*\s*tagged:\s*([A-Za-z_][\w.>\[\]|-]*)\s*\*/")
# A packed word or key (see packed_key_union) is exempt only when its opening line carries `/* packed: <evidence> */` and the
# evidence cites retail's whole-width and field-width access of the same memory: at least two 0x addresses.
UNION_PACKED = re.compile(r"/\*\s*packed:\s*(.+?)\s*\*/")
PACKED_EVIDENCE = re.compile(r"0[xX][0-9A-Fa-f]{5,}")
UNION_KINDS = ("int_ptr", "wide_int", "sign_twin")
UNION_BAD_FIELDS = {"none", "unknown", "todo", "tbd", "null", "nothing", "any", "na", "n"}   # placeholders, not fields
UNION_LEAF_CAP = 512        # leaves kept per layout: an array of 4096 bytes is checked on its first 512

Tok = namedtuple("Tok", "kind text line")
Leaf = namedtuple("Leaf", "off size kind signed label")
Lay = namedtuple("Lay", "size align leaves")

_LEX = re.compile(r"""
    (?P<str>L?"(?:[^"\\\n]|\\.)*")
  | (?P<chr>L?'(?:[^'\\\n]|\\.)*')
  | (?P<num>(?:0[xX][0-9A-Fa-f]+|(?:\d+\.\d*|\.\d+|\d+)(?:[eE][-+]?\d+)?)[uUlLfF]*)
  | (?P<id>[A-Za-z_]\w*)
  | (?P<op>->|\+\+|--|<<=|>>=|\.\.\.|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|.)""", re.X | re.S)


def _pp_end(text, pos):
    """Index of the newline that ends the logical preprocessor line starting at POS."""
    n, i = len(text), pos
    while i < n:
        c = text[i]
        if c == "\\" and text.startswith("\n", i + 1):
            i += 2
        elif c == "\n":
            return i
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
        elif text.startswith("//", i):
            j = text.find("\n", i)
            return n if j < 0 else j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] not in ("\n", c):
                j += 2 if text[j] == "\\" else 1
            i = j + 1 if j < n and text[j] == c else i + 1
        else:
            i += 1
    return n


def lex(text):
    """-> [Tok(kind, text, line)] for C text: kind is id, num, str, chr, op or pp (a whole
    preprocessor line with its continuations, as one token). Comments are dropped; strings and
    character constants are single tokens, so nothing inside them is ever read as code."""
    text = text.replace("\r\n", "\n").replace("\r", "\n")
    toks, pos, n, line, bol = [], 0, len(text), 1, True
    while pos < n:
        c = text[pos]
        if c == "\n":
            line, bol, pos = line + 1, True, pos + 1
        elif c in " \t\f\v":
            pos += 1
        elif text.startswith("//", pos):
            j = text.find("\n", pos)
            pos = n if j < 0 else j
        elif text.startswith("/*", pos):
            j = text.find("*/", pos + 2)
            j = n if j < 0 else j + 2
            line += text.count("\n", pos, j)
            pos = j
        elif c == "#" and bol:
            j = _pp_end(text, pos)
            toks.append(Tok("pp", text[pos:j], line))
            line += text.count("\n", pos, j)
            pos = j
        else:
            bol = False
            m = _LEX.match(text, pos)
            toks.append(Tok(m.lastgroup, m.group(), line))
            line += m.group().count("\n")
            pos = m.end()
    return toks


_QUAL = {"const", "volatile", "register", "static", "extern", "inline", "__inline", "__inline__",
         "auto", "restrict", "__restrict"}
_BUILTIN_WORDS = {"unsigned", "signed", "short", "long", "int", "char", "float", "double", "void", "_Bool"}
# Scalar typedef names the headers define; used when a header that defines one is not in the tree.
_SCALAR_NAMES = {"u8": (1, "int", False), "s8": (1, "int", True), "u16": (2, "int", False),
                 "s16": (2, "int", True), "u32": (4, "int", False), "s32": (4, "int", True),
                 "u64": (8, "int", False), "s64": (8, "int", True), "f32": (4, "float", None),
                 "f64": (8, "float", None), "size_t": (4, "int", False), "uintptr_t": (4, "int", False),
                 "intptr_t": (4, "int", True), "bool": (1, "int", False), "BOOL": (4, "int", True),
                 "u128": (16, "int", False), "s128": (16, "int", True), "u_long128": (16, "int", False)}
# The 128-bit typedefs are `unsigned int ... __attribute__((mode(TI)))`: the words alone say 4 bytes.
_FIXED_NAMES = {"u128", "s128", "u_long128"}


class Agg:
    """A struct or union definition: its members as parsed, resolved to a layout on demand."""
    def __init__(self, kind, tag, members, line, brace_line, file, vendor):
        self.kind, self.tag, self.members = kind, tag, members
        self.line, self.brace_line, self.file, self.vendor = line, brace_line, file, vendor
        self.name = tag          # a typedef name when there is no tag
        self.tagged = None       # the discriminant field named by a `tagged:` comment on the opening line
        self.parent = None       # the struct or union this one is a member of (nested definitions)
        self.packed = None       # the evidence text of a `packed:` comment on the opening line
        self.layout = None       # None: not computed, False: in progress / unresolved


Member = namedtuple("Member", "name spec ptr dims bits fnptr line")
Decl = namedtuple("Decl", "name ptr dims bits fnptr")


class CTypes:
    """Typedef names, struct/union tags, enum constants and object-like macros read from C text.
    A scope chains to its parent (the headers) so a unit's own types shadow the shared ones."""

    def __init__(self, parent=None):
        self.parent = parent
        self.typedefs, self.aggs, self.consts, self.macros = {}, {}, {}, {}
        self.unions = []
        self._aggs = []

    def all_aggs(self):
        """Every struct and union definition read by this scope and its parents."""
        return (self.parent.all_aggs() if self.parent is not None else []) + self._aggs

    # -- lookup
    def _find(self, table, key):
        scope = self
        while scope is not None:
            if key in getattr(scope, table):
                return getattr(scope, table)[key]
            scope = scope.parent
        return None

    # -- reading
    def read(self, text, file, vendor):
        """Parse every typedef, struct, union and enum definition in TEXT (anywhere: a union local
        to a function body is a union too)."""
        self.toks, self.file, self.vendor = lex(text), file, vendor
        self.lines = text.replace("\r\n", "\n").replace("\r", "\n").split("\n")
        toks, i, n = self.toks, 0, len(self.toks)
        while i < n:
            t = toks[i]
            if t.kind == "pp":
                self._macro(t.text)
                i += 1
            elif t.kind == "id" and t.text == "typedef":
                i = self._typedef(i + 1)
            elif t.kind == "id" and t.text in ("struct", "union", "enum"):
                spec, j = self._spec(i)
                i = max(j, i + 1)
            else:
                i += 1

    def _macro(self, text):
        m = re.match(r"#\s*define\s+([A-Za-z_]\w*)(\()?(.*)", text.replace("\\\n", " "), re.S)
        if m and not m.group(2):
            self.macros.setdefault(m.group(1), lex(m.group(3)))

    def _skip_balanced(self, i):
        """Index just past the bracket group opening at toks[i]."""
        toks, depth = self.toks, 0
        while i < len(toks):
            if toks[i].text in ("(", "[", "{"):
                depth += 1
            elif toks[i].text in (")", "]", "}"):
                depth -= 1
                if depth == 0:
                    return i + 1
            i += 1
        return i

    def _typedef(self, i):
        spec, i = self._spec(i)
        toks, n = self.toks, len(self.toks)
        while i < n and toks[i].text != ";":
            decl, i = self._declarator(i)
            if decl.name and spec is not None:
                self.typedefs.setdefault(decl.name, (spec, decl))
            if i < n and toks[i].text == ",":
                i += 1
            elif i < n and toks[i].text != ";":
                i += 1
        return i + 1

    def _spec(self, i):
        """-> (spec, next index). spec: ("words", [..]) | ("agg", Agg) | ("tag", "struct T") |
        ("enum", tag) | ("name", ident) | None."""
        toks, n = self.toks, len(self.toks)
        words, spec = [], None
        while i < n and toks[i].kind == "id":
            w = toks[i].text
            if w in _QUAL:
                i += 1
            elif w == "__attribute__":
                i = self._skip_balanced(i + 1)
            elif w in _BUILTIN_WORDS:
                words.append(w)
                i += 1
            elif w in ("struct", "union", "enum") and not words and spec is None:
                j = i + 1
                tag = None
                if j < n and toks[j].kind == "id":
                    tag = toks[j].text
                    j += 1
                if j < n and toks[j].text == "{":
                    if w == "enum":
                        j = self._enum_body(j)
                        spec = ("enum", tag)
                    else:
                        agg, j = self._body(w, tag, toks[i].line, j)
                        spec = ("agg", agg)
                elif w == "enum":
                    spec = ("enum", tag)
                else:
                    spec = ("tag", w + " " + (tag or ""))
                i = j
            elif not words and spec is None:
                spec = ("name", w)
                i += 1
            else:
                break
        if words:
            spec = ("words", words)
        return spec, i

    def _enum_body(self, i):
        """Record the constants of the enum body opening at toks[i]; -> index past its `}`."""
        toks, end = self.toks, self._skip_balanced(i)
        value, j = 0, i + 1
        while j < end - 1:
            if toks[j].kind == "id":
                name, j = toks[j].text, j + 1
                if j < end and toks[j].text == "=":
                    k = j + 1
                    while k < end - 1 and toks[k].text != ",":
                        k += 1
                    v = self._const(toks[j + 1:k], 0)
                    value = v if v is not None else value
                    j = k
                self.consts.setdefault(name, value)
                value += 1
            else:
                j += 1
        return end

    def _declarator(self, i):
        """-> (Decl, next index) for a declarator starting at toks[i]."""
        toks, n = self.toks, len(self.toks)
        ptr, fnptr, dims, bits, name = 0, False, [], None, None
        while i < n and (toks[i].text == "*" or toks[i].text in _QUAL):
            ptr += toks[i].text == "*"
            i += 1
        if i + 1 < n and toks[i].text == "(" and toks[i + 1].text == "*":
            i += 1
            while i < n and (toks[i].text == "*" or toks[i].text in _QUAL):
                ptr += toks[i].text == "*"
                i += 1
            if i < n and toks[i].kind == "id":
                name = toks[i].text
                i += 1
            while i < n and toks[i].text == "[":
                j = self._skip_balanced(i)
                dims.append(toks[i + 1:j - 1])
                i = j
            if i < n and toks[i].text == ")":
                i += 1
            if i < n and toks[i].text == "(":
                i = self._skip_balanced(i)
            return Decl(name, ptr, dims, None, True), i
        if i < n and toks[i].kind == "id":
            name = toks[i].text
            i += 1
        while i < n and toks[i].text == "[":
            j = self._skip_balanced(i)
            dims.append(toks[i + 1:j - 1])
            i = j
        if i < n and toks[i].text == "(":     # a function declarator: not a data member
            i = self._skip_balanced(i)
            return Decl(None, ptr, dims, None, False), i
        if i < n and toks[i].text == ":":
            j = i + 1
            while j < n and toks[j].text not in (",", ";"):
                j += 1
            bits = self._const(toks[i + 1:j], 0)
            i = j
        if i < n and toks[i].text == "=":
            depth = 0
            while i < n and not (depth == 0 and toks[i].text in (",", ";")):
                depth += toks[i].text in ("(", "{", "[")
                depth -= toks[i].text in (")", "}", "]")
                i += 1
        return Decl(name, ptr, dims, bits, False), i

    def _body(self, kind, tag, line, brace):
        """Parse the struct/union body opening at toks[brace]; -> (Agg, index past `}`)."""
        toks, n = self.toks, len(self.toks)
        members, i = [], brace + 1
        while i < n and toks[i].text != "}":
            if toks[i].kind == "pp":
                self._macro(toks[i].text)
                i += 1
                continue
            mline = toks[i].line
            spec, j = self._spec(i)
            if spec is None:
                while j < n and toks[j].text not in (";", "}"):
                    j += 1
                i = j + (j < n and toks[j].text == ";")
                continue
            if j < n and toks[j].text == ";":
                if spec[0] == "agg":                  # an anonymous struct/union member
                    members.append(Member(None, spec, 0, [], None, False, mline))
                i = j + 1
                continue
            while j < n and toks[j].text not in (";", "}"):
                decl, j = self._declarator(j)
                members.append(Member(decl.name, spec, decl.ptr, decl.dims, decl.bits, decl.fnptr, mline))
                if j < n and toks[j].text == ",":
                    j += 1
                elif j < n and toks[j].text not in (";", "}"):
                    j += 1
            i = j + (j < n and toks[j].text == ";")
        agg = Agg(kind, tag, members, line, toks[brace].line, self.file, self.vendor)
        for k in {line, toks[brace].line}:
            m = UNION_TAG.search(self.lines[k - 1]) if 0 < k <= len(self.lines) else None
            if m and m.group(1).lower() not in UNION_BAD_FIELDS:
                agg.tagged = agg.tagged or m.group(1)
            pm = UNION_PACKED.search(self.lines[k - 1]) if 0 < k <= len(self.lines) else None
            if pm and len(PACKED_EVIDENCE.findall(pm.group(1))) >= 2:
                agg.packed = agg.packed or pm.group(1)
        if tag:
            self.aggs.setdefault(kind + " " + tag, agg)
        if kind == "union":
            self.unions.append(agg)
        self._aggs.append(agg)
        for m in members:
            if m.spec and m.spec[0] == "agg":
                m.spec[1].parent = agg
        return agg, i + 1

    # -- constants
    def _const(self, toks, depth):
        """The integer a constant expression's tokens denote, or None."""
        if depth > 8 or not toks:
            return None
        parts = []
        i = 0
        while i < len(toks):
            t = toks[i]
            if t.kind == "num":
                v = t.text.rstrip("uUlL")
                try:
                    parts.append(str(int(v, 0)))
                except ValueError:
                    return None
            elif t.kind == "id" and t.text == "sizeof":
                j = self._skip_balanced(i + 1) if i + 1 < len(toks) and toks[i + 1].text == "(" else None
                if j is None:
                    return None
                size = self._sizeof(toks[i + 2:j - 1], depth + 1)
                if size is None:
                    return None
                parts.append(str(size))
                i = j
                continue
            elif t.kind == "id":
                value = self._find("consts", t.text)
                if value is None:
                    body = self._find("macros", t.text)
                    value = self._const(body, depth + 1) if body is not None else None
                if value is None:
                    return None
                parts.append(str(value))
            elif t.text in ("+", "-", "*", "%", "(", ")", "<<", ">>", "&", "|", "^", "~"):
                parts.append(t.text)
            elif t.text == "/":
                parts.append("//")
            else:
                return None
            i += 1
        expr = " ".join(parts)
        try:
            value = eval(expr, {"__builtins__": {}}, {})
        except Exception:
            return None
        return value if isinstance(value, int) else None

    def _sizeof(self, toks, depth):
        """sizeof of the type named by TOKS, or None."""
        words = [t.text for t in toks if t.kind == "id" and t.text not in _QUAL]
        stars = sum(1 for t in toks if t.text == "*")
        if stars:
            return 4
        if not words:
            return None
        if words[0] in ("struct", "union") and len(words) == 2:
            spec = ("tag", words[0] + " " + words[1])
        elif all(w in _BUILTIN_WORDS for w in words):
            spec = ("words", words)
        elif len(words) == 1:
            spec = ("name", words[0])
        else:
            return None
        lay = self.spec_layout(spec, depth)
        return lay.size if lay else None

    # -- layouts
    def spec_layout(self, spec, depth=0):
        if spec is None or depth > 12:
            return None
        kind = spec[0]
        if kind == "words":
            return _words_layout(spec[1])
        if kind == "agg":
            return self.agg_layout(spec[1], depth)
        if kind == "tag":
            agg = self._find("aggs", spec[1])
            return self.agg_layout(agg, depth) if agg is not None else None
        if kind == "enum":
            return Lay(4, 4, [Leaf(0, 4, "int", None, "")])
        if kind == "name":
            td = self._find("typedefs", spec[1]) if spec[1] not in _FIXED_NAMES else None
            if td is not None:
                return self.decl_layout(td[0], td[1].ptr, td[1].dims, td[1].fnptr, depth + 1)
            if spec[1] in _SCALAR_NAMES:
                size, k, signed = _SCALAR_NAMES[spec[1]]
                return Lay(size, min(size, 8), [Leaf(0, size, k, signed, "")])
        return None

    def decl_layout(self, spec, ptr, dims, fnptr, depth=0):
        if ptr or fnptr:
            lay = Lay(4, 4, [Leaf(0, 4, "ptr", None, "")])
        else:
            lay = self.spec_layout(spec, depth)
            if lay is None:
                return None
        for dim in reversed(dims):
            count = 1 if not dim else self._const(dim, 0)
            if count is None:
                return None
            lay = _repeat(lay, count)
        return lay

    def agg_layout(self, agg, depth=0):
        if agg.layout is not None:
            return agg.layout or None
        agg.layout = False
        scope = self
        members = []
        offset, align, size = 0, 1, 0
        bit_unit = None         # (unit offset, unit size, bits used) of the open bitfield run
        leaves = []
        for m in agg.members:
            if m.bits is not None:
                base = scope.decl_layout(m.spec, m.ptr, m.dims, m.fnptr, depth + 1)
                if base is None:
                    return None
                ub = base.size
                if agg.kind == "struct":
                    if bit_unit is None or bit_unit[1] != ub or bit_unit[2] + m.bits > ub * 8:
                        offset = _round(offset if bit_unit is None else bit_unit[0] + bit_unit[1], ub)
                        bit_unit = (offset, ub, 0)
                    start = bit_unit[0]
                    bit_unit = (bit_unit[0], ub, bit_unit[2] + m.bits)
                    offset = start + ub
                    leaves.append(Leaf(start, ub, "int", base.leaves[0].signed if base.leaves else None, m.name or ""))
                else:
                    leaves.append(Leaf(0, ub, "int", base.leaves[0].signed if base.leaves else None, m.name or ""))
                    size = max(size, ub)
                align = max(align, ub)
                continue
            bit_unit = None
            lay = scope.decl_layout(m.spec, m.ptr, m.dims, m.fnptr, depth + 1)
            if lay is None:
                return None
            prefix = (m.name + ".") if m.name else ""
            at = 0 if agg.kind == "union" else _round(offset, lay.align)
            leaves.extend(Leaf(at + lf.off, lf.size, lf.kind, lf.signed, (prefix + lf.label).rstrip(".") or m.name or "")
                          for lf in lay.leaves)
            align = max(align, lay.align)
            if agg.kind == "union":
                size = max(size, lay.size)
            else:
                offset = at + lay.size
        if agg.kind == "struct":
            size = _round(max(offset, bit_unit[0] + bit_unit[1] if bit_unit else 0), align)
        else:
            size = _round(size, align)
        agg.layout = Lay(size, align, leaves[:UNION_LEAF_CAP])
        return agg.layout


def _round(value, align):
    return (value + align - 1) // align * align


def _repeat(lay, count):
    leaves = []
    for k in range(min(count, max(1, UNION_LEAF_CAP // max(1, len(lay.leaves))))):
        leaves.extend(Leaf(k * lay.size + lf.off, lf.size, lf.kind, lf.signed, lf.label) for lf in lay.leaves)
    return Lay(lay.size * count, lay.align, leaves)


def _words_layout(words):
    ws = set(words)
    if "double" in ws:
        return Lay(8, 8, [Leaf(0, 8, "float", None, "")])
    if "float" in ws:
        return Lay(4, 4, [Leaf(0, 4, "float", None, "")])
    if "void" in ws:
        return Lay(1, 1, [])
    signed = False if "unsigned" in ws else True
    if "char" in ws:
        size, signed = 1, (False if "unsigned" in ws else (True if "signed" in ws else None))
    elif "_Bool" in ws:
        size, signed = 1, False
    elif "short" in ws:
        size = 2
    elif words.count("long") >= 2:
        size = 8
    else:
        size = 4
    return Lay(size, size, [Leaf(0, size, "int", signed, "")])


def _describe(leaf):
    kind = {"int": ("s" if leaf.signed else "u" if leaf.signed is False else "") + "int", "ptr": "pointer",
            "float": "float"}[leaf.kind]
    return f"{leaf.size * 8}-bit {kind} {leaf.label or '(member)'}@{leaf.off:#x}"


def _leaf_shape(lay):
    return [(lf.off, lf.size, lf.kind, lf.signed) for lf in lay.leaves]


def union_findings_of(agg, scope):
    """-> [(kind, member a, member b, text)] for one union: the dual views of its members' bytes."""
    lays = []
    for k, m in enumerate(agg.members):
        lay = scope.decl_layout(m.spec, m.ptr, m.dims, m.fnptr, 1)
        if lay is not None:
            lays.append((m.name or f"<anonymous {k}>", lay))
    out, seen = [], set()
    for a in range(len(lays)):
        for b in range(a + 1, len(lays)):
            na, la = lays[a]
            nb, lb = lays[b]
            if _leaf_shape(la) == _leaf_shape(lb):
                continue          # the same layout under two spellings (named members or an array of one type): one view
            for x in la.leaves:
                for y in lb.leaves:
                    if x.off >= y.off + y.size or y.off >= x.off + x.size:
                        continue
                    kinds = []
                    if {x.kind, y.kind} == {"int", "ptr"}:
                        kinds.append("int_ptr")
                    for wide, other in ((x, y), (y, x)):
                        if wide.kind == "int" and wide.size >= 8 and (other.size < wide.size or other.kind != "int"):
                            kinds.append("wide_int")
                    if (x.kind == y.kind == "int" and x.size == y.size and x.off == y.off
                            and None not in (x.signed, y.signed) and x.signed != y.signed):
                        kinds.append("sign_twin")
                    for kind in kinds:
                        key = (kind, na, nb)
                        if key not in seen:
                            seen.add(key)
                            out.append((kind, na, nb, f"{_describe(x)} over {_describe(y)}"))
    return out


_UNION_STATE = {}


# Vendor code that sits outside the vendor trees: libgcc's __divdi3/__moddi3 (their `DWunion` is
# libgcc2.c's own source) and the compat header those units and the SDK trees share.
UNION_VENDOR_FILES = ("src/_divdi3.c", "src/_moddi3.c")
UNION_VENDOR_HEADERS = ("mw_harvest_compat.h",)


def _is_vendor_header(rel):
    return rel.startswith(VENDOR_HEADERS) or rel in UNION_VENDOR_HEADERS


def _header_types():
    """The shared scope: every header under include/ (vendor ones too, for their type names)."""
    if "headers" not in _UNION_STATE:
        scope = CTypes()
        for path in sorted((REPO / "include").rglob("*.h")):
            rel = path.relative_to(REPO / "include").as_posix()
            scope.read(path.read_text(encoding="utf-8", errors="replace"),
                       path.relative_to(REPO).as_posix(), _is_vendor_header(rel))
        _UNION_STATE["headers"] = scope
    return _UNION_STATE["headers"]


def _union_rows(scope):
    """-> [row] for every finding of the unions DEFINED in SCOPE (not its parents)."""
    rows = []
    for agg in scope.unions:
        for kind, a, b, text in union_findings_of(agg, scope):
            rows.append(dict(file=agg.file, line=agg.line, name=agg.name or "<anonymous>", kind=kind,
                             a=a, b=b, text=text, vendor=agg.vendor, tagged=agg.tagged))
    return rows


def union_findings(vendor=False):
    """-> [row] for every finding in the first-party unions of include/ and src/ (VENDOR adds the
    vendor trees). A row is dict(file, line, name, kind, a, b, text, vendor, tagged); `tagged`
    names the discriminant of an exempt union."""
    headers = _header_types()
    rows = _union_rows(headers)
    for path in sorted((REPO / "src").rglob("*.[ch]")):
        rel = path.relative_to(REPO).as_posix()
        is_vendor = rel.startswith(THIRD_PARTY) or rel in UNION_VENDOR_FILES
        if is_vendor and not vendor:
            continue
        scope = CTypes(headers)
        scope.read(path.read_text(encoding="utf-8", errors="replace"), rel, is_vendor)
        rows.extend(_union_rows(scope))
    return [r for r in rows if vendor or not r["vendor"]]


def union_findings_in(text, name="<text>"):
    """The findings of the unions in TEXT alone (tests, and a quick look at one snippet)."""
    scope = CTypes()
    scope.read(text, name, False)
    return _union_rows(scope)


def union_gate(report=None):
    """Fail on any unexempted first-party union finding. No grandfathering. One line per union and
    kind; REPORT (a path) receives every finding as JSON."""
    rows = union_findings()
    bad = [r for r in rows if not r["tagged"]]
    seen = {}
    for r in bad:
        seen.setdefault((r["file"], r["line"], r["name"], r["kind"]), []).append(r)
    for (file, line, name, kind), group in seen.items():
        r = group[0]
        more = f" (+{len(group) - 1} more)" if len(group) > 1 else ""
        print(f"UNION {file}:{line} {name}: {kind}: {r['text']}, members {r['a']} and {r['b']}{more}")
    if seen:
        print("A union that overlays one field's bytes under two types is a dual view: give the field its "
              "one real type. Only a union whose members serve different kinds of object, selected by a "
              "discriminant field, is exempt: mark its opening line with a block comment of the form "
              "`tagged: <field>`.")
    print(f"union gate: {len(bad)} unexempted first-party finding(s) in "
          f"{len({(r['file'], r['line']) for r in bad})} union(s), "
          f"{len(rows) - len(bad)} in tagged unions")
    if report:
        Path(report).parent.mkdir(parents=True, exist_ok=True)
        Path(report).write_bytes(json.dumps(rows, indent=1).encode("utf-8"))
    return 1 if bad else 0


# ---------------------------------------------------------------------------------------------
# Union dual views, second pass (--unions2). union_findings_of() above compares leaves for
# int_ptr, wide_int and sign_twin only. A float over a 32-bit integer (an f32 table consumed as
# integer ids, an f32 that holds an RGBA word), a float over a pointer, and integers of different
# widths over the same bytes (u32 over u8[4], u16 over u8[2]) were never compared, and the
# `tagged:` comment was trusted without looking at the code. The second pass:
#
#   kinds   float_int, float_ptr, int_width (and the three above) of every first-party union;
#   use     a union counts when a claimed-MATCH function reaches two of its members through one base
#           expression (`c.packed` and `c.rgba`; the access scan is textual, so a member name shared
#           with another type can raise a candidate the reader has to dismiss);
#   tag     `/* tagged: f */` counts only when f is a member of the enclosing struct (or of one of its
#           ancestors) and the function that reaches two members also reads f (`tagged: f|g` lists names the
#           code tests instead where it reads a copy of f: a record's `type`, the table that fills f). A union local to a
#           function has no enclosing struct, so a tag cannot hold there.
#
# Findings: dual_access (untagged), tag_field (the named field is not in any enclosing struct) and
# tag_unread (a tagged union reached through two members by a function that never reads the tag).
# `--unions2` alone is a report (build/union2_findings.json, grouped by owner share); inside the gate (`--gate --unions`,
# or `--gate --unions2`) any finding fails it.

UNION2_KINDS = ("float_int", "float_ptr", "int_width")
UNION2_ALL = UNION2_KINDS + UNION_KINDS
_UNION2_PAD = re.compile(r"^(?:pad|unk|reserved|filler)", re.I)
_CHAIN = re.compile(r"[A-Za-z_]\w*(?:\[[^\]\n]*\])*(?:(?:\.|->)[A-Za-z_]\w*(?:\[[^\]\n]*\])*)*")
_INDEX = re.compile(r"\[[^\]\n]*\]")
_MEMBER_SPLIT = re.compile(r"\.|->")


def union_dual_views(agg, scope):
    """-> {kind: [(member a, member b, text)]} for one union: every dual view of its members' bytes, the three
    kinds of the first gate and float_int, float_ptr and int_width."""
    lays = []
    for k, m in enumerate(agg.members):
        lay = scope.decl_layout(m.spec, m.ptr, m.dims, m.fnptr, 1)
        if lay is not None:
            lays.append((m.name or f"<anonymous {k}>", lay))
    out = {}
    for a in range(len(lays)):
        for b in range(a + 1, len(lays)):
            na, la = lays[a]
            nb, lb = lays[b]
            if _leaf_shape(la) == _leaf_shape(lb):
                continue          # the same layout under two spellings (named members or an array of one type): one view
            for x in la.leaves:
                for y in lb.leaves:
                    if x.off >= y.off + y.size or y.off >= x.off + x.size:
                        continue
                    kinds = set()
                    pair = {x.kind, y.kind}
                    same = (x.off, x.size) == (y.off, y.size)
                    if pair == {"int", "ptr"}:
                        kinds.add("int_ptr")
                    elif pair == {"float", "int"}:
                        kinds.add("float_int")
                    elif pair == {"float", "ptr"}:
                        kinds.add("float_ptr")
                    elif x.kind == y.kind == "int" and not same:
                        kinds.add("int_width")
                    for wide, other in ((x, y), (y, x)):
                        if wide.kind == "int" and wide.size >= 8 and (other.size < wide.size or other.kind != "int"):
                            kinds.add("wide_int")
                    if (x.kind == y.kind == "int" and same and None not in (x.signed, y.signed)
                            and x.signed != y.signed):
                        kinds.add("sign_twin")
                    for kind in kinds:
                        rows = out.setdefault(kind, [])
                        if not any(r[0] == na and r[1] == nb for r in rows):
                            rows.append((na, nb, f"{_describe(x)} over {_describe(y)}"))
    return out


def packed_key_union(agg, scope):
    """True for a union of exactly two members, one 16- or 32-bit integer and one view of the same bytes made only of
    integer leaves that tile them exactly (a struct of 8- and 16-bit fields, a u8 array, RwRGBA), whose opening line carries a
    `/* packed: <evidence> */` comment citing two retail addresses (the whole-width access and a field-width access of the
    same memory). A packed colour word and its channels (RwRGBA, the RenderWare idiom the pun gate also accepts), a packed
    key whose bytes are named, a packed selector with its fields: retail itself loads the whole and the parts. A float, a
    pointer, a third member, a view that leaves bytes out, or a missing or evidence-less comment ends the exemption."""
    if not agg.packed or len(agg.members) != 2:
        return False
    lays = [scope.decl_layout(m.spec, m.ptr, m.dims, m.fnptr, 1) for m in agg.members]
    if any(lay is None or lay.size not in (2, 4) or lay.size != lays[0].size for lay in lays):
        return False

    def whole(lay):
        return len(lay.leaves) == 1 and lay.leaves[0].kind == "int" and lay.leaves[0].size == lay.size and lay.leaves[0].off == 0

    def tiles(lay):
        if not lay.leaves or any(leaf.kind != "int" for leaf in lay.leaves):
            return False
        at = 0
        for leaf in sorted(lay.leaves, key=lambda x: x.off):
            if leaf.off != at:
                return False
            at += leaf.size
        return at == lay.size
    return (whole(lays[0]) and tiles(lays[1])) or (whole(lays[1]) and tiles(lays[0]))


def _member_names(member):
    """The names a member makes reachable: its own, or those of an anonymous struct/union member."""
    if member.name:
        return [member.name]
    if member.spec and member.spec[0] == "agg":
        names = []
        for inner in member.spec[1].members:
            names += _member_names(inner)
        return names
    return []


def _container_names(agg, scope, seen=None):
    """Every member name of the structs that contain AGG, transitively: its parent, or the structs that hold it under its
    type name, then the structs that hold those."""
    seen = set() if seen is None else seen
    names = set()
    for outer in _enclosing_structs(agg, scope):
        if id(outer) in seen:
            continue
        seen.add(id(outer))
        for m in outer.members:
            names.update(_member_names(m))
        names |= _container_names(outer, scope, seen)
    return names


def _enclosing_structs(agg, scope):
    """The structs that hold AGG as a member: its parent, or every struct with a member of the union's type name."""
    if getattr(agg, "parent", None) is not None:
        return [agg.parent]
    names = {n for n in (agg.name, agg.tag) if n}
    table = scope
    while table is not None:
        for tname, (spec, _decl) in table.typedefs.items():
            if spec and spec[0] == "agg" and spec[1] is agg:
                names.add(tname)
        table = table.parent
    out = []
    for other in scope.all_aggs():
        if other is agg:
            continue
        for m in other.members:
            if m.spec and ((m.spec[0] == "name" and m.spec[1] in names)
                           or (m.spec[0] == "tag" and m.spec[1].split()[-1:] and m.spec[1].split()[-1] in names)):
                out.append(other)
                break
    return out


def _member_agg(member, scope):
    """The struct or union a member is of (inline, or by typedef or tag name), or None."""
    spec = member.spec
    if not spec or member.ptr:
        return None
    if spec[0] == "agg":
        return spec[1]
    if spec[0] == "name":
        found = scope._find("typedefs", spec[1])
        if found and found[0] and found[0][0] == "agg":
            return found[0][1]
        if found and found[0] and found[0][0] == "tag":
            return scope._find("aggs", found[0][1])
    if spec[0] == "tag":
        return scope._find("aggs", spec[1])
    return None


def _containers(agg, scope):
    """Every struct or union that contains AGG, transitively."""
    seen, out, pending = set(), [], [agg]
    while pending:
        cur = pending.pop()
        for outer in _enclosing_structs(cur, scope):
            if id(outer) not in seen:
                seen.add(id(outer))
                out.append(outer)
                pending.append(outer)
    return out


def _tag_path_ok(parts, agg, scope):
    """`base.resTypeId`: the first part is a member of a container, each next part a member of the one before."""
    for outer in _containers(agg, scope):
        cur = outer
        for k, part in enumerate(parts):
            hit = next((m for m in cur.members if part in _member_names(m)), None)
            if hit is None:
                break
            if k == len(parts) - 1:
                return True
            nxt = _member_agg(hit, scope)
            if nxt is None:
                break
            cur = nxt
    return False


def union_tag_field_ok(agg, scope):
    """True when the `tagged:` field of AGG is a member of a struct that contains it (an enclosing struct, or one that holds
    that struct in turn)."""
    if not agg.tagged:
        return True
    parts = _MEMBER_SPLIT.split(agg.tagged.split("|")[0])
    if len(parts) > 1 and _tag_path_ok(parts, agg, scope):
        return True
    return parts[-1] in _container_names(agg, scope)


def _chains(text):
    """-> [(base, member)] for every member access of TEXT: `a->b.c[i].d` gives (a, b), (a->b, c), (a->b.c[], d)."""
    out = []
    for m in _CHAIN.finditer(text):
        parts = _MEMBER_SPLIT.split(_INDEX.sub("[]", m.group()))
        for k in range(1, len(parts)):
            out.append((".".join(parts[:k]), parts[k].replace("[]", "")))
    return out


def union_holder_names(agg, scope):
    """The member names under which AGG is held (`data` in `union {..} data;`, `v` for a member `Payload v;`), or None
    when the union is anonymous in its struct (its members are reached directly) or has no known holder."""
    holders = set()
    for s_ in _enclosing_structs(agg, scope):
        names = {n for n in (agg.name, agg.tag) if n}
        table = scope
        while table is not None:
            for tname, (spec, _decl) in table.typedefs.items():
                if spec and spec[0] == "agg" and spec[1] is agg:
                    names.add(tname)
            table = table.parent
        for m in s_.members:
            if not m.spec:
                continue
            held = (m.spec[0] == "agg" and m.spec[1] is agg) or (
                m.spec[0] == "name" and m.spec[1] in names) or (
                m.spec[0] == "tag" and m.spec[1].split()[-1:] and m.spec[1].split()[-1] in names)
            if held:
                if m.name is None:
                    return None
                holders.add(m.name)
    return holders or None


def union_other_name_sets(agg, scope, all_aggs=None):
    """The member-name sets of every other struct or union in scope, except those inside AGG and those that contain it: a
    base that reaches names AGG shares with one of these types may be that type, not AGG."""
    skip = {id(agg)}

    def inner(a):
        for m in a.members:
            if m.spec and m.spec[0] == "agg":
                skip.add(id(m.spec[1]))
                inner(m.spec[1])
    inner(agg)
    seen = set()
    pending = [agg]
    while pending:
        cur = pending.pop()
        for outer in _enclosing_structs(cur, scope):
            if id(outer) not in seen:
                seen.add(id(outer))
                skip.add(id(outer))
                pending.append(outer)
    out = []
    for other in (all_aggs if all_aggs is not None else scope.all_aggs()):
        if id(other) in skip:
            continue
        names = set()
        for m in other.members:
            names.update(_member_names(m))
        out.append(names)
    return out


def union_dual_access(agg, body, holders=None, others=()):
    """-> [base] reaching two or more members of AGG inside BODY (a function's text, comments blanked). With HOLDERS
    (union_holder_names) the base must end in one of the holder names: `pose.state.position`, not `node.position`. A base
    whose member names all belong to one of the OTHERS name sets (union_other_name_sets) is dropped as ambiguous
    unless the union has a holder name to anchor it."""
    index = {}
    for k, m in enumerate(agg.members):
        if m.name and _UNION2_PAD.match(m.name):
            continue
        for name in _member_names(m):
            if not _UNION2_PAD.match(name) and len(name) > 1:      # x, y, a, b ... are colour and vector fields of other types
                index[name] = k
    if len({*index.values()}) < 2:
        return []
    seen = {}
    for base, member in _chains(body):
        if member in index and (not holders or base.rsplit(".", 1)[-1] in holders):
            seen.setdefault(base, {})[index[member]] = member
    out = []
    for base, by_member in seen.items():
        if len(by_member) < 2:
            continue
        names = set(by_member.values())
        if not holders and any(names <= other for other in others):
            continue
        out.append(base)
    return out


def union2_owner(rel):
    """The share that owns a path: kosaka-event-main (Kosaka, Event/Fcl, Main except br_*), yajima-handlers (Yajima, mt_evt*, h_*,
    uttmx, itfMesManager, br_*, frTagTable, datCalendar), other (the rest)."""
    p = rel.replace("\\", "/")
    base = p.rsplit("/", 1)[-1]
    stem = base.rsplit(".", 1)[0].lstrip("_")
    if (stem.startswith(("br_", "mt_evt", "h_")) or stem in ("uttmx", "itfMesManager", "frTagTable", "datCalendar")
            or "/Yajima/" in "/" + p):
        return "yajima-handlers"
    for prefix in ("src/Kosaka/", "src/Event/Fcl/", "src/Main/", "include/Kosaka/", "include/Event/Fcl/", "include/Main/"):
        if p.startswith(prefix):
            return "kosaka-event-main"
    return "other"


def _function_windows(text):
    """-> [(name, claimed_match, body)] for every `// FUN_xxxxxxxx` marker window of TEXT."""
    lines = text.replace("\r\n", "\n").split("\n")
    marks = [i for i, l in enumerate(lines) if MARK.match(l)]
    out = []
    for n, i in enumerate(marks):
        j = marks[n + 1] if n + 1 < len(marks) else len(lines)
        window = "\n".join(lines[i:j])
        tag = lines[i]
        claimed = "NONMATCHING" not in tag and "STUB" not in tag
        out.append((_function_name(window) or "FUN_" + MARK.match(tag).group(1).lower(), claimed, function_extent(window)))
    return out


def _union2_rows(scope, users_of, all_aggs=None):
    """-> [row] for the unions DEFINED in SCOPE. users_of(file) -> {file: [(name, claimed, body)]}: the functions that can see
    a union defined in `file`."""
    rows = []
    for agg in scope.unions:
        if agg.vendor:
            continue
        views = union_dual_views(agg, scope)
        kinds = [k for k in UNION2_ALL if k in views]
        if not kinds or packed_key_union(agg, scope):
            continue
        users = []
        holders = union_holder_names(agg, scope)
        others = union_other_name_sets(agg, scope, all_aggs)
        for f, funcs in users_of(agg.file).items():
            for name, claimed, body in funcs:
                if not claimed:
                    continue
                bases = union_dual_access(agg, body, holders, others)
                if bases:
                    reads = bool(agg.tagged) and any(re.search(
                        r"\b%s\b" % re.escape(_MEMBER_SPLIT.split(alt)[-1]), body) for alt in agg.tagged.split("|"))
                    users.append(dict(file=f, function=name, bases=bases[:3], reads_tag=reads))
        tag_ok = union_tag_field_ok(agg, scope) if agg.tagged else None
        problems = []
        if agg.tagged:
            if not tag_ok:
                problems.append("tag_field")
            if any(not u["reads_tag"] for u in users):
                problems.append("tag_unread")
        elif users:
            problems.append("dual_access")
        if not problems:
            continue
        sample = views[kinds[0]][0]
        rows.append(dict(file=agg.file, line=agg.line, name=agg.name or "<anonymous>", kinds=kinds,
                         members=[m.name or "<anonymous>" for m in agg.members], tagged=agg.tagged, problems=problems,
                         example=f"{sample[0]} / {sample[1]}: {sample[2]}", owner=union2_owner(agg.file),
                         functions=users))
    return rows


def union2_findings_in(text, name="<text>"):
    """The second-pass findings of the unions in TEXT, with the functions of TEXT as their only users (tests)."""
    scope = CTypes()
    scope.read(text, name, False)
    windows = {name: _function_windows(text)}
    return _union2_rows(scope, lambda _file: windows)


_INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', re.M)


def _include_closure(texts):
    """-> {file: set of the files it includes, directly or not} over TEXTS ({repo-relative path: text})."""
    import posixpath
    graph = {}
    for rel, text in texts.items():
        deps = set()
        for m in _INCLUDE.finditer(text):
            inc = m.group(1)
            for cand in ("include/" + inc, "src/" + inc, posixpath.join(posixpath.dirname(rel), inc)):
                n = posixpath.normpath(cand)
                if n in texts:
                    deps.add(n)
                    break
        graph[rel] = deps
    closure = {}

    def walk(rel):
        if rel in closure:
            return closure[rel]
        closure[rel] = set()
        out = set()
        for d in graph.get(rel, ()):
            out.add(d)
            out |= walk(d)
        closure[rel] = out
        return out
    for rel in texts:
        walk(rel)
    return closure


def union2_findings():
    """-> [row] for the first-party unions of include/ and src/ (see the block comment above)."""
    headers = _header_types()
    texts, windows = {}, {}
    for path in sorted(list((REPO / "src").rglob("*.[ch]")) + list((REPO / "include").rglob("*.h"))):
        rel = path.relative_to(REPO).as_posix()
        if rel.startswith(THIRD_PARTY) or rel in UNION_VENDOR_FILES:
            continue
        texts[rel] = path.read_text(encoding="utf-8", errors="replace")
    for rel, text in texts.items():
        if rel.endswith(".c"):
            windows[rel] = _function_windows(text)
    closure = _include_closure(texts)
    cache = {}

    def users_of(file):
        if file not in cache:
            cache[file] = {f: windows[f] for f in windows if f == file or file in closure.get(f, ())}
        return cache[file]
    scopes = {}
    for rel, text in texts.items():
        if rel.startswith("src/"):
            scope = CTypes(headers)
            scope.read(text, rel, False)
            scopes[rel] = scope
    # every struct and union of the tree: the types a base expression could be besides the union's own
    all_aggs = list(headers.all_aggs())
    for scope in scopes.values():
        all_aggs += scope._aggs
    rows = _union2_rows(headers, users_of, all_aggs)
    for scope in scopes.values():
        rows.extend(_union2_rows(scope, users_of, all_aggs))
    return [r for r in rows if not r["file"].startswith(THIRD_PARTY)]


def union2_gate(out=None, gate=False):
    """Report (and with GATE fail on) the second-pass union findings; OUT receives them as JSON grouped by owner."""
    rows = union2_findings()
    by_owner = {}
    for r in rows:
        by_owner.setdefault(r["owner"], []).append(r)
    for owner in sorted(by_owner):
        group = by_owner[owner]
        print(f"{owner}: {len(group)} union(s) with a finding")
        for r in group:
            fns = ", ".join(f"{u['function']}" for u in r["functions"][:3])
            print(f"  UNION2 {r['file']}:{r['line']} {r['name']}: {'+'.join(r['problems'])} [{','.join(r['kinds'])}] "
                  f"{r['example']}; MATCH users: {fns or '-'}")
    print(f"union2 {'gate' if gate else 'report'}: {len(rows)} finding(s) in {len(by_owner)} owner share(s)")
    if out:
        Path(out).parent.mkdir(parents=True, exist_ok=True)
        Path(out).write_bytes(json.dumps(dict(count=len(rows), owners={o: g for o, g in sorted(by_owner.items())}),
                                         indent=1).encode("utf-8"))
    return 1 if (gate and rows) else 0
# --- END unions ---


# --- BEGIN commas ---
# ---------------------------------------------------------------------------------------------
# Comma expressions (comma_expr). `(a = x, b = y)`, `if ((t = p->a, t < n))`, `return a, b;` and a
# statement `a = 1, b = 2;` sequence loads or stores inside one expression: the decompiler's way to
# pin an evaluation order. A MATCH body sequences with statements. The check reads the tokens of the
# body (strings, character constants, comments and preprocessor lines are never code) and tracks the
# bracket stack, so it knows what each comma separates:
#
#   allowed   the arguments of a call (`f(a, b)`, `(*fp)(a, b)`, `tab[i](a, b)`, `asm(...)`), the
#             clauses of a `for (...)` header (`for (i = 0, j = n; i < j; i++, j--)`), the elements of
#             an initialiser or enum body (`{1, 2}`, `= {...}`), the declarators of a declaration
#             (`int a = 1, b = 2;`, `T *p, *q;`) and anything outside a function body
#   flagged   a comma directly inside grouping parentheses (`(a, b)`, a cast operand `(T)(a, b)`,
#             `if ((a, b))`), a condition (`if (a, b)`, `while (a, b)`), an index (`x[a, b]`), a
#             `return a, b;` and an expression statement (`a = 1, b = 2;`, `if (c) a = 1, b = 2;`)
#
# A comma inside a macro's expansion counts the same when the macro is first-party; SDK header macros
# (include/rw, cri, sce) are the vendor's API and are not looked into.

_STMT_KW = {"return", "goto", "case", "else", "do", "sizeof", "typeof", "__typeof__", "default", "if", "while",
            "for", "switch", "break", "continue"}
_DECL_START = {"const", "static", "register", "extern", "volatile", "struct", "union", "enum", "unsigned",
               "signed", "typedef", "int", "char", "short", "long", "float", "double", "void", "auto",
               "inline", "_Bool"}
_PAREN_FRAMES = {"call", "group", "cond", "for", "index"}


class _Frame:
    __slots__ = ("kind", "open", "start", "q")

    def __init__(self, kind, open_, start=0):
        self.kind, self.open, self.start, self.q = kind, open_, start, 0


def _is_cast_content(toks, is_type):
    """True when TOKS (the inside of a parenthesis pair) spell a type name: `T`, `T *`, `unsigned
    char`, `struct X *`. A lone identifier counts only when IS_TYPE knows it as a typedef name."""
    if not toks or toks[0].text == "*" or any(t.kind != "id" and t.text != "*" for t in toks):
        return False                    # `(*fp)` and `(*PathCopy)` declare or dereference, they do not cast
    ids = [t.text for t in toks if t.kind == "id"]
    if not ids:
        return False
    if toks[-1].text == "*":
        return True
    if any(w in _BUILTIN_WORDS or w in ("struct", "union", "enum") for w in ids):
        return True
    return len(ids) == 1 and bool(is_type and is_type(ids[0]))


def _paren_kind(toks, i, popped, is_type):
    prev = toks[i - 1] if i else None
    if prev is None:
        return "group"
    p = prev.text
    if prev.kind == "id":
        if p == "for":
            return "for"
        if p in ("if", "while", "switch"):
            return "cond"
        if p in _STMT_KW:
            return "group"
        return "call"
    if p == "]":
        return "call"
    if p == ")" and popped and popped[2] == i - 1:
        kind, o, c = popped
        if kind in ("cond", "for"):
            return "group"
        if kind == "group" and _is_cast_content(toks[o + 1:c], is_type):
            return "group"
        return "call"
    if p == ")":
        return "call"
    return "group"


def _brace_kind(toks, i, frames, popped):
    prev = toks[i - 1].text if i else ""
    top = frames[-1] if frames else None
    if prev == "=" or (top is not None and top.kind == "init"):
        return "init"
    j = i - 1
    if j >= 0 and toks[j].kind == "id" and toks[j].text not in _STMT_KW and j >= 1 \
            and toks[j - 1].text in ("struct", "union", "enum"):
        j -= 1
    if j >= 0 and toks[j].text in ("struct", "union", "enum"):
        return "init" if toks[j].text == "enum" else "record"
    if prev == ")" and popped and popped[2] == i - 1 and popped[0] == "group" and top is not None:
        return "init"           # a compound literal `(T){a, b}`
    if top is not None and top.kind == "top" and prev in ("", ",", "(", "{"):
        # a macro body that is only a brace group: an initialiser unless it holds statements
        depth = 0
        for k in range(i, len(toks)):
            depth += toks[k].text == "{"
            depth -= toks[k].text == "}"
            if toks[k].text == ";" and depth == 1:
                return "block"
            if depth == 0:
                break
        return "init"
    return "block"


def _is_declaration(stmt):
    """Do the tokens STMT (a statement up to a comma) start a declaration?"""
    if not stmt or stmt[0].kind != "id":
        return False
    first = stmt[0].text
    if first in _DECL_START:
        return True
    if first in _STMT_KW or len(stmt) < 2:
        return False
    second = stmt[1]
    if second.kind == "id" and second.text not in _STMT_KW:
        return True                                  # `T x ...`
    if second.text == "*":
        k = 1
        while k < len(stmt) and (stmt[k].text == "*" or stmt[k].text in _QUAL):
            k += 1
        return k < len(stmt) and stmt[k].kind == "id" and (k + 1 >= len(stmt) or stmt[k + 1].text in ("=", "[", ","))
    return False


def comma_operators(text, is_type=None, macro=False):
    """-> [(line, where, source)] for each comma operator in TEXT, a function body or, with MACRO
    ("object" or "function"), a macro expansion. `where` is group, condition, index, return or
    expression. A function-like macro that expands to a bare `a, b` is a comma expression where it is
    used as a statement; an object-like one may be an argument or initialiser list, so it is let be."""
    toks = [t for t in lex(text) if t.kind != "pp"]
    frames = [_Frame("top", -1)] if macro else []
    found, popped = [], None

    def snippet(a, b):
        return " ".join(t.text for t in toks[a:b])[:80]

    for i, t in enumerate(toks):
        s = t.text
        top = frames[-1] if frames else None
        if t.kind in ("str", "chr", "num"):
            continue
        if t.kind == "id":
            if s in ("else", "do") and top is not None and top.kind in ("block", "top"):
                top.start = i + 1
            continue
        if s == "(":
            frames.append(_Frame(_paren_kind(toks, i, popped, is_type), i))
        elif s == "[":
            frames.append(_Frame("index", i))
        elif s in (")", "]"):
            if top is not None and top.kind in _PAREN_FRAMES:
                frames.pop()
                popped = (top.kind, top.open, i)
                if top.kind in ("cond", "for") and frames and frames[-1].kind in ("block", "top"):
                    frames[-1].start = i + 1
        elif s == "{":
            kind = _brace_kind(toks, i, frames, popped)
            frames.append(_Frame(kind, i, i + 1))
        elif s == "}":
            while frames and frames[-1].kind in _PAREN_FRAMES:
                frames.pop()
            closed = frames.pop().kind if frames and frames[-1].kind in ("block", "record", "init") else None
            if closed == "block" and frames and frames[-1].kind in ("block", "top"):
                frames[-1].start = i + 1    # a struct body or initialiser does not end its statement
        elif s == ";":
            if top is not None and top.kind in ("block", "top"):
                top.start = i + 1
        elif s == "?":
            if top is not None:
                top.q += 1
        elif s == ":":
            if top is not None and top.q > 0:
                top.q -= 1
            elif top is not None and top.kind in ("block", "top"):
                top.start = i + 1
        elif s == ",":
            if top is None or top.kind in ("call", "for", "init", "record") or (
                    top.kind == "top" and macro != "function"):
                continue
            if top.kind in ("block", "top"):
                stmt = toks[top.start:i]
                if stmt and stmt[0].text == "return":
                    where = "return"
                elif _is_declaration(stmt):
                    continue
                else:
                    where = "expression"
                found.append((t.line, where, snippet(top.start, i + 3)))
            else:
                where = {"cond": "condition", "index": "index"}.get(top.kind, "group")
                found.append((t.line, where, snippet(top.open, i + 3)))
    return found


def known_type(path):
    """-> predicate: is NAME a typedef name visible to PATH's unit (the headers' plus its own)? The
    unit is read on the first question only: most bodies never need to tell a cast from a call."""
    state = {}

    def is_type(name):
        if "names" not in state:
            names = set(_SCALAR_NAMES)
            headers = _header_types()
            names.update(headers.typedefs)
            unit = CTypes(headers)
            unit.read(unit_text(path), "unit", False)
            names.update(unit.typedefs)
            state["names"] = names
        return name in state["names"]
    return is_type


def comma_count(text, is_type=None, macro=False):
    return len(comma_operators(text, is_type, macro))


def comma_macro_hits(text):
    """{macro name: count} of the macros in TEXT whose expansion holds a comma operator."""
    out = {}
    for m in _RAW_MACRO.finditer(text):
        body = m.group(4).replace("\\\n", " ")
        n = comma_count(body, macro="function" if m.group(2) is not None else "object")
        if n:
            out[m.group(1)] = n
    return out


_COMMA_HEADER_MACROS = []


def comma_macros(path):
    """{name: count} of the first-party macros visible to PATH's unit (non-vendor headers, then the
    unit itself) whose expansion holds a comma operator."""
    if not _COMMA_HEADER_MACROS:
        out = {}
        for h in sorted((REPO / "include").rglob("*.h")):
            if h.relative_to(REPO / "include").as_posix().startswith(VENDOR_HEADERS):
                continue  # SDK macros are the vendor's API
            out.update(comma_macro_hits(h.read_text(encoding="utf-8", errors="replace")))
        _COMMA_HEADER_MACROS.append(out)
    out = dict(_COMMA_HEADER_MACROS[0])
    out.update(comma_macro_hits(unit_text(path)))
    return out


def comma_macro_uses(text, macros):
    """How many times TEXT (a body, comments blanked) uses a macro whose expansion holds a comma operator."""
    if not macros:
        return 0
    use = re.compile(r"\b(?:" + "|".join(map(re.escape, sorted(macros))) + r")\b")
    return sum(macros[name] for name in use.findall(text))
# --- END commas ---


RAWADDR_KINDS = ("literal_deref", "literal_ptr", "byte_offset", "macro_raw",
                 "call_offset", "byte_view")
CALLCast_KINDS = ("self_call_cast",)


def ungrandfathered(flagged, allowed):
    """The flagged claims the gate fails on: those not in the grandfathered set ALLOWED. A comma
    expression and a type pun postdate the list, so a grandfathered body may not hide one."""
    return {a: v for a, v in flagged.items() if a.lower() not in allowed or "comma_expr" in v[1] or "pun" in v[1] or "launder" in v[1] or "argcast" in v[1]
            or "sum_deref" in v[1] or "byte_cursor" in v[1] or "byte_index" in v[1] or "wide_sig" in v[1] or "fnptr_call" in v[1] or "fnptr_cast" in v[1]}


def gate(write=False, rawaddr=False, callcast=False, unions=False, puns=False, launder=False, pragmas=False, unions2=False, argcast=False):
    """Fail when a claimed-MATCH first-party body is flagged and not grandfathered.

    The raw-address checks are part of the gate for first-party code: a MATCH body may not
    reach an object through a literal address, a byte offset over a typed object, a byte cast
    of a call result or a byte-view accessor. Vendor trees are reported by --rawaddr alone.

    config/plausibility_grandfathered.txt lists the functions that were already
    MATCH with these constructs before the plausibility rule was enforced
    (2026-11-25). The list may only shrink: clean a function, then delete its line.
    """
    flagged = claimed_flagged(True, callcast=callcast, puns=puns, launder=launder, argcast=argcast)
    if not rawaddr:
        flagged = {a: v for a, v in flagged.items() if not v[0].startswith(THIRD_PARTY)}
    if write:
        lines = ["# Claimed-MATCH first-party functions that predate the plausibility rule",
                 "# (dds-decomp \"Matching rules\": structs, real types, meaningful names).",
                 "# Generated by tools/plausibility_audit.py --write-grandfathered. This list may only",
                 "# shrink: rewrite a function to plausible source, then delete its line."]
        lines += [f"{a} {f} {','.join(sorted(h))}" for a, (f, h) in sorted(flagged.items())]
        GRANDFATHERED.write_text("\n".join(lines) + "\n")
        print(f"wrote {len(flagged)} entries to {GRANDFATHERED.relative_to(REPO)}")
        return 0
    allowed = set()
    if GRANDFATHERED.is_file():
        for line in GRANDFATHERED.read_text().splitlines():
            if line.strip() and not line.startswith("#"):
                allowed.add(line.split()[0].lower())
    new = ungrandfathered(flagged, allowed)
    cleaned = sorted(allowed - {a.lower() for a in flagged})
    for a, (f, h) in sorted(new.items()):
        label = a if a.startswith("inline:") else f"FUN_{a}"
        print(f"PLAUSIBILITY {f} {label}: {', '.join(f'{k}={v}' for k, v in sorted(h.items()))}")
        for site in PUN_SITES.get((f, a), [])[:6]:
            print(f"    pun: {site}")
        for site in LAUNDER_SITES.get((f, a), [])[:6]:
            print(f"    launder: {site}")
        for site in ARGCAST_SITES.get((f, a), [])[:8]:
            print(f"    argcast: {site}")
        for site in SUM_DEREF_SITES.get((f, a), [])[:6]:
            print(f"    sum_deref: {site}")
        for site in BYTE_CURSOR_SITES.get((f, a), [])[:6]:
            print(f"    byte_cursor: {site}")
        for site in BYTE_INDEX_SITES.get((f, a), [])[:6]:
            print(f"    byte_index: {site}")
        if (f, a) in WIDE_SIG_SITES:
            print(f"    wide_sig: {', '.join(WIDE_SIG_SITES[(f, a)])} in the signature")
        for site in FNPTR_CALL_SITES.get((f, a), [])[:6]:
            print(f"    fnptr_call: {site}")
        for site in FNPTR_CAST_SITES.get((f, a), [])[:6]:
            print(f"    fnptr_cast: {site}")
    if cleaned:
        print(f"{len(cleaned)} grandfathered entries are now clean or NONMATCHING; delete their lines: "
              + " ".join(cleaned[:20]) + (" ..." if len(cleaned) > 20 else ""))
    print(f"plausibility gate: {len(new)} new flagged MATCH claim(s), {len(allowed)} grandfathered")
    status = 1 if new else 0
    if puns:
        print(f"type-pun gate: {sum(1 for v in new.values() if 'pun' in v[1])} function(s) with a pun")
    if launder:
        print(f"pointer/integer laundering gate: {sum(1 for v in new.values() if 'launder' in v[1])} function(s) with a laundering cast")
    if argcast:
        print(f"argument-cast gate: {sum(1 for v in new.values() if 'argcast' in v[1])} function(s) with a pointer cast on a call argument or a returned value")
        for rel, key, snippet in argcast_stale():
            print(f"ARGCAST allowlist line no longer matches a cast, delete it: {rel} | {key} | {snippet}")
            status = 1
    print(f"offset-sum gate: {sum(1 for v in new.values() if 'sum_deref' in v[1])} function(s) dereferencing a pointer cast over a sum with a literal offset")
    print(f"byte-cursor gate: {sum(1 for v in new.values() if 'byte_cursor' in v[1])} function(s) dereferencing a byte-pointer local built from a raw sum")
    for rel, key in byte_cursor_stale():
        print(f"BYTE_CURSOR allowlist line no longer matches a cursor, delete it: {rel} | {key}")
        status = 1
    print(f"byte-index gate: {sum(1 for v in new.values() if 'byte_index' in v[1])} function(s) indexing a typed object through a byte cast with a literal")
    for rel, key in byte_index_stale():
        print(f"BYTE_INDEX allowlist line no longer matches a byte index, delete it: {rel} | {key}")
        status = 1
    status |= word_work_gate()
    print(f"wide-signature gate: {sum(1 for v in new.values() if 'wide_sig' in v[1])} function(s) with a u64/s64/long in the signature")
    for rel, key in wide_sig_stale():
        print(f"WIDE_SIG allowlist line no longer matches a wide signature, delete it: {rel} | {key}")
        status = 1
    print(f"call-through-cast gate: {sum(1 for v in new.values() if 'fnptr_call' in v[1])} function(s) calling through a cast function pointer")
    for rel, key in fnptr_call_stale():
        print(f"FNPTR_CALL allowlist line no longer matches a call through a cast, delete it: {rel} | {key}")
        status = 1
    print(f"callback-cast gate: {sum(1 for v in new.values() if 'fnptr_cast' in v[1])} function(s) casting to a callback type")
    for rel, key in fnptr_cast_stale():
        print(f"FNPTR_CAST allowlist line no longer matches a callback cast, delete it: {rel} | {key}")
        status = 1
    if callcast:
        status |= self_castmacro_gate()
    if unions:
        status |= offset_view_gate()
        status |= union_gate()
    if unions or unions2:
        status |= union2_gate(gate=True)        # the second union pass is part of the union gate
    if pragmas:
        status |= pragma_scope_gate()
    return status


def pragma_scope_gate(out=None):
    """--pragmas: tools/pragma_scope.py over every first-party unit (see its docstring). With OUT the findings are also written there."""
    import sys

    sys.path.insert(0, str(REPO / "tools"))
    import pragma_scope as PS
    findings = []
    for unit in PS.first_party_units():
        findings.extend(PS.scan_unit(unit))
    allow = PS.load_allowlist()
    bad = [f for f in findings if PS.key(f) not in allow]
    for f in bad:
        print(f"PRAGMA {f['file']}:{f['line']}: {f['kind']}: {f['detail']}"
              + (f" (the text gives {f['wanted']})" if f.get("wanted") else ""))
    if out:
        Path(out).write_text(json.dumps(findings, indent=1))
    print(f"pragma scope gate: {len(bad)} finding(s) outside config/pragma_scope_allowlist.txt ({len(findings) - len(bad)} reviewed)")
    return 1 if bad else 0


# A union member named after the byte offsets it reads (`} vb04_h06_w08;`, usually opening with
# `u8 unk_00[N]` padding) is a raw offset dressed as a view, even inside a tagged union: each kind
# gets its own struct with named fields instead (mt_evtNode.h's EvtPayloadKind* records).
OFFSET_VIEW = re.compile(r"\}\s*(v[bhwf][0-9a-fA-F]{2}(?:_[bhwf][0-9a-fA-F]{2})*)\s*;")


def offset_view_hits(text):
    return [(text.count("\n", 0, m.start()) + 1, m.group(1)) for m in OFFSET_VIEW.finditer(text)]


def offset_view_gate():
    found = 0
    for path in sorted(list((REPO / "src").rglob("*.c")) + list((REPO / "include").rglob("*.h"))):
        rel = path.relative_to(REPO).as_posix()
        if rel.startswith(THIRD_PARTY) or rel.startswith(("include/rw/", "include/cri/", "include/sce/")):
            continue
        for line, name in offset_view_hits(path.read_text(encoding="utf-8", errors="replace")):
            print(f"OFFSET VIEW {rel}:{line}: {name}")
            found += 1
    print(f"offset-view gate: {found} union member(s) named after byte offsets")
    return 1 if found else 0


# A function-like macro that re-calls the function it shadows with casts on the arguments,
# `#define RwV3dNormalize(o, i) RwV3dNormalize((RwV3d *)(o), (RwV3d *)(i))`, hides call-site
# casts behind the real name (and changes b210's argument evaluation order). Repo-level: any
# first-party file defining one fails, whatever its functions' status.
SELF_CASTMACRO = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]*\(([^)]*)\)[ \t]+(.*)$", re.M)
PTR_CAST = re.compile(r"\(\s*(?:const\s+)?[A-Za-z_]\w*\s*\*+\s*\)|\(\s*(?:u32|s32|int|unsigned)\s*\)")


def self_castmacro_hits(text):
    out = []
    for m in SELF_CASTMACRO.finditer(text):
        name, body = m.group(1), m.group(3)
        if re.search(r"\b" + re.escape(name) + r"\s*\(", body) and PTR_CAST.search(body):
            out.append((text.count("\n", 0, m.start()) + 1, name))
    return out


def self_castmacro_gate():
    found = 0
    for path in sorted(list((REPO / "src").rglob("*.c")) + list((REPO / "include").rglob("*.h"))):
        rel = path.relative_to(REPO).as_posix()
        if rel.startswith(THIRD_PARTY) or rel.startswith(("include/rw/", "include/cri/", "include/sce/")):
            continue
        for line, name in self_castmacro_hits(path.read_text(encoding="utf-8", errors="replace")):
            print(f"SELF-CAST MACRO {rel}:{line}: {name}")
            found += 1
    print(f"self-cast macro gate: {found} first-party macro(s) re-calling their own name with casts")
    return 1 if found else 0


def _function_name(window):
    """The name of the function a marker window defines (empty when it cannot be read)."""
    text = function_extent(window)
    head = text.split("{", 1)[0]
    m = DEF_HEAD.search(head)
    return m.group(1) if m else ""


def rawaddr_findings(report=None, out=None):
    """Every claimed-MATCH function the raw-address checks flag, per file, written to OUT as JSON
    (build/rawaddr_findings.json). Vendor trees the gate skips are listed apart (third_party), so the
    count of first-party functions is the one the gate would fail on. REPORT is a verify.py --json
    report: when given, each row carries the verifier's status and only MATCH functions are listed."""
    status = {}
    if report:
        for r in json.load(open(report))["results"]:
            status[r["addr"].lower()] = r
    evidence = {}
    flagged = claimed_flagged(rawaddr=True, third_party=True, evidence=evidence)
    files, total, by_kind = {}, Counter(), Counter()
    for key, (rel, hits) in sorted(flagged.items(), key=lambda kv: (kv[1][0], kv[0])):
        hits = {k: v for k, v in hits.items() if k in RAWADDR_KINDS}
        if not hits:
            continue
        row = {"function": key, "hits": hits, "third_party": rel.startswith(THIRD_PARTY),
               "evidence": evidence.get(key, [])[:4]}
        if not key.startswith("inline:"):
            res = status.get(key.lower())
            if report and (res is None or res["status"] != "MATCH"):
                continue
            for addr, line, window in bodies(REPO / rel):
                if addr == key:
                    row["line"] = line
                    row["name"] = (res or {}).get("name") or _function_name(window)
                    break
            row["address"] = key
            if res:
                row["status"] = res["status"]
        files.setdefault(rel, []).append(row)
        scope = "third_party" if row["third_party"] else "first_party"
        total[scope] += 1
        for k in hits:
            by_kind[f"{scope}:{k}"] += 1
    summary = {"functions": sum(total.values()), **total, "by_kind": dict(sorted(by_kind.items())),
               "files_first_party": {f: len(r) for f, r in sorted(files.items())
                                     if not r[0]["third_party"]},
               "files_third_party": {f: len(r) for f, r in sorted(files.items()) if r[0]["third_party"]}}
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_text(json.dumps({"summary": summary, "files": files}, indent=1))
    print(f"raw-address findings: {summary['functions']} function(s) "
          f"({total['first_party']} first-party, {total['third_party']} third-party), by kind {dict(by_kind)}")
    print(f"wrote {out}")
    return summary


def callcast_findings(report=None, out=None):
    """Claimed-MATCH functions that call a name their unit turns into a self call-cast macro
    (`#define F(...) ((T (*)(...))F)(__VA_ARGS__)`), written to OUT as JSON
    (build/callcast_findings.json). REPORT is a verify.py --json report: when given, each row
    carries the verifier's status and only MATCH functions are listed."""
    status = {}
    if report:
        for r in json.load(open(report))["results"]:
            status[r["addr"].lower()] = r
    flagged = claimed_flagged(third_party=True, callcast=True)
    files, by_kind = {}, Counter()
    for key, (rel, hits) in sorted(flagged.items(), key=lambda kv: (kv[1][0], kv[0])):
        hits = {k: v for k, v in hits.items() if k in CALLCast_KINDS}
        if not hits:
            continue
        row = {"function": key, "hits": hits, "third_party": rel.startswith(THIRD_PARTY)}
        if not key.startswith("inline:"):
            res = status.get(key.lower())
            if report and (res is None or res["status"] != "MATCH"):
                continue
            for addr, line, window in bodies(REPO / rel):
                if addr == key:
                    row["line"] = line
                    row["name"] = (res or {}).get("name") or _function_name(window)
                    break
        files.setdefault(rel, []).append(row)
        by_kind.update(hits)
    payload = {"summary": {"functions": sum(len(v) for v in files.values()),
                           "first_party": sum(1 for v in files.values() for r in v
                                              if not r["third_party"]),
                           "by_kind": dict(by_kind)},
               "files": files}
    Path(out).write_text(json.dumps(payload, indent=1))
    print("self call-cast findings: %d function(s) (%d first-party), by kind %s"
          % (payload["summary"]["functions"], payload["summary"]["first_party"], dict(by_kind)))
    print("wrote %s" % out)

def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--gate", action="store_true",
                    help="source-only check (CI): fail on flagged MATCH claims not grandfathered")
    ap.add_argument("--write-grandfathered", action="store_true",
                    help="regenerate config/plausibility_grandfathered.txt (maintainers only)")
    ap.add_argument("--rawaddr", action="store_true",
                    help="the raw-address checks (literal_deref, literal_ptr, byte_offset, macro_raw, "
                         "call_offset, byte_view) are part of --gate for first-party code; alone they "
                         "also report the vendor trees and write --rawaddr-out")
    ap.add_argument("--rawaddr-out", default=str(REPO / "build" / "rawaddr_findings.json"))
    ap.add_argument("--callcast", action="store_true",
                    help="also flag a call of a name the unit defines as a self call-cast macro "
                         "(#define F(...) ((T (*)(...))F)(__VA_ARGS__)); with --gate they fail the "
                         "gate; alone they write --callcast-out")
    ap.add_argument("--callcast-out", default=str(REPO / "build" / "callcast_findings.json"))
    ap.add_argument("--unions", action="store_true",
                    help="the union dual-view check (int_ptr, wide_int, sign_twin) over include/ and src/; "
                         "with --gate it also fails the gate on any first-party finding not exempted by a "
                         "`/* tagged: <field> */` comment on the union's opening line (no grandfathering); "
                         "alone it lists the findings and writes --unions-out")
    ap.add_argument("--unions-out", default=str(REPO / "build" / "union_findings.json"))
    ap.add_argument("--unions2", action="store_true",
                    help="the second union pass (float_int, float_ptr, int_width, and the `tagged:` comment checked against the "
                         "enclosing struct and the functions that reach two members): alone a report grouped by owner "
                         "share written to --unions2-out; with --gate it fails the gate on any finding")
    ap.add_argument("--unions2-out", default=str(REPO / "build" / "union2_findings.json"))
    ap.add_argument("--puns", action="store_true",
                    help="flag `*(T *)&lvalue` and `table[i * 0xNN]` byte-stride puns in claimed-MATCH bodies "
                         "(exempt: RwRGBA packed words, u_long128 qwords, element-typed arrays, and the sites "
                         "in config/pun_allowlist.txt); with --gate they fail the gate (never grandfathered); "
                         "alone they list the findings and write --puns-out")
    ap.add_argument("--puns-out", default=str(REPO / "build" / "pun_findings.json"))
    ap.add_argument("--launder", action="store_true",
                    help="flag pointer/integer laundering casts `(uintptr_t)x`, `(int)(uintptr_t)&a[i]`, `(u32)&x` in "
                         "claimed-MATCH bodies (exempt: an address only masked or reduced; reviewed sites in "
                         "config/launder_allowlist.txt); with --gate they fail the gate (never grandfathered); "
                         "alone they list the findings and write --launder-out")
    ap.add_argument("--launder-out", default=str(REPO / "build" / "launder_findings.json"))
    ap.add_argument("--argcast", action="store_true",
                    help="flag a pointer cast (or a pointer/integer cast) on a call argument or a returned value in claimed-MATCH "
                         "bodies (exempt: value-converting integer casts, NULL, void * to a struct pointer; reviewed sites in "
                         "config/argcast_allowlist.txt); with --gate they fail the gate (never grandfathered); alone they list "
                         "the findings with a count by kind and file and write --argcast-out")
    ap.add_argument("--argcast-out", default=str(REPO / "build" / "argcast_findings.json"))
    ap.add_argument("--sumderef", action="store_true",
                    help="list the offset-sum dereferences `*(T *)(g + i * 8 + 0x150)` in claimed-MATCH bodies and write "
                         "--sumderef-out (the check itself is always part of --gate and never grandfathered)")
    ap.add_argument("--sumderef-out", default=str(REPO / "build" / "sum_deref_findings.json"))
    ap.add_argument("--bytecursor", action="store_true",
                    help="list the byte cursors `u8 *e = base + 8; ... *(u32 *)e` in claimed-MATCH bodies and write --bytecursor-out "
                         "(the check itself is always part of --gate and never grandfathered; config/byte_cursor_allowlist.txt)")
    ap.add_argument("--bytecursor-out", default=str(REPO / "build" / "byte_cursor_findings.json"))
    ap.add_argument("--byteindex", action="store_true",
                    help="list the byte indexes `((u8 *)panel)[0x17]` over typed objects in claimed-MATCH bodies and write --byteindex-out "
                         "(the check itself is always part of --gate and never grandfathered; config/byte_index_allowlist.txt)")
    ap.add_argument("--byteindex-out", default=str(REPO / "build" / "byte_index_findings.json"))
    ap.add_argument("--widesig", action="store_true",
                    help="list the u64/s64/long in the signatures of claimed-MATCH definitions and write --widesig-out "
                         "(the check itself is always part of --gate and never grandfathered; config/wide_sig_allowlist.txt)")
    ap.add_argument("--widesig-out", default=str(REPO / "build" / "wide_sig_findings.json"))
    ap.add_argument("--wordwork", action="store_true",
                    help="list the file-scope word-pointer work declarations (`extern u32* gBpResWork;`) and the stale lines of "
                         "config/word_work_allowlist.txt (the check itself is always part of --gate and never grandfathered)")
    ap.add_argument("--pragmas", action="store_true",
                    help="the pragma scope check (tools/pragma_scope.py): a stale `reset` re-exposing a dead setting, a bare "
                         "`opt_X on` that nobody closes, an unbalanced push/pop; with --gate it fails the gate (reviewed "
                         "exceptions in config/pragma_scope_allowlist.txt); alone it lists the findings and writes --pragmas-out")
    ap.add_argument("--pragmas-out", default=str(REPO / "build" / "pragma_scope.json"))
    ap.add_argument("--rwslots", action="store_true",
                    help="list the locals that hold the address of an rwGlobals.device member "
                         "(`setState = &rwGlobals.device.setRenderState`), which the SDK macros replace; "
                         "and the identifiers that name an address inside rwGlobals a second time (D_009600A0_abs); "
                         "alone it never fails and writes --rwslots-out; with --gate a site in a MATCH function "
                         "fails unless config/rwslots_allowlist.txt lists it")
    ap.add_argument("--rwslots-out", default=str(REPO / "build" / "rwslot_findings.json"))
    ap.add_argument("--report")
    ap.add_argument("--since")
    ap.add_argument("--status", default="MATCH")
    ap.add_argument("--out", default=str(REPO / "build" / "plausibility.json"))
    args = ap.parse_args()
    rwslots_rc = 0
    if args.rwslots:
        rwslot_findings(args.rwslots_out, quiet=args.gate)   # a report; with --gate the exit status is rwslot_gate's
        if args.gate:
            rwslots_rc = rwslot_gate(args.rwslots_out)
        if not (args.gate or args.write_grandfathered or args.report or args.pragmas or args.launder or args.argcast or args.puns
                or args.unions or args.unions2 or args.callcast or args.rawaddr or args.sumderef or args.bytecursor or args.byteindex or args.wordwork or args.widesig):
            return
    if args.pragmas and not args.gate:
        raise SystemExit(pragma_scope_gate(args.pragmas_out))
    if args.launder and not args.gate:
        raise SystemExit(launder_findings(args.launder_out))
    if args.argcast and not args.gate:
        raise SystemExit(argcast_findings(args.argcast_out))
    if args.sumderef and not args.gate:
        raise SystemExit(sum_deref_findings(args.sumderef_out))
    if args.bytecursor and not args.gate:
        raise SystemExit(byte_cursor_findings(args.bytecursor_out))
    if args.wordwork and not args.gate:
        raise SystemExit(word_work_gate())
    if args.byteindex and not args.gate:
        raise SystemExit(byte_index_findings(args.byteindex_out))
    if args.widesig and not args.gate:
        raise SystemExit(wide_sig_findings(args.widesig_out))
    if args.puns and not args.gate:
        raise SystemExit(pun_findings(args.puns_out))
    if args.unions and not args.gate:
        union_gate(args.unions_out)         # a report: the exit status is the gate's, with --gate
        if not args.unions2:
            return
    if args.unions2 and not args.gate:
        union2_gate(args.unions2_out)       # a report; --gate makes it fail on any finding
        return
    if args.callcast and not args.gate:
        callcast_findings(args.report, args.callcast_out)
        return
    if args.rawaddr and not args.gate:
        rawaddr_findings(args.report, args.rawaddr_out)
        return
    if args.gate or args.write_grandfathered:
        if args.write_grandfathered and args.rawaddr:
            ap.error("--write-grandfathered must not take --rawaddr: the list may only shrink")
        raise SystemExit(gate(write=args.write_grandfathered, rawaddr=args.rawaddr,
                              callcast=args.callcast, unions=args.unions, puns=args.puns, launder=args.launder,
                              pragmas=args.pragmas, unions2=args.unions2, argcast=args.argcast) or rwslots_rc)
    if not args.report:
        ap.error("--report is required unless --gate/--write-grandfathered")
    rows = json.load(open(args.report))["results"]
    want = {r["addr"]: r for r in rows if r["status"] == args.status}
    if args.since:
        old = {r["addr"] for r in json.load(open(args.since))["results"] if r["status"] == "MATCH"}
        want = {a: r for a, r in want.items() if a not in old}
    out = []
    files = sorted({r["file"].replace(chr(92), "/") for r in want.values()})
    for f in files:
        for addr, line, text in bodies(REPO / f):
            if addr not in want:
                continue
            hits = {k: len(p.findall(text)) for k, p in PATTERNS.items()}
            hits = {k: v for k, v in hits.items() if v}
            out.append(dict(addr=addr, name=want[addr].get("name"), file=f, line=line, hits=hits,
                            clean=not hits))
    Path(args.out).write_text(json.dumps(out, indent=1))
    total = Counter()
    for o in out:
        for k in o["hits"]:
            total[k] += 1
    print(f"functions: {len(out)}  clean: {sum(o['clean'] for o in out)}  flagged: {sum(not o['clean'] for o in out)}")
    print("functions with each construct:", dict(total))
    print(f"wrote {args.out}")


if __name__ == "__main__":
    main()
