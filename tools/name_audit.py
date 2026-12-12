#!/usr/bin/env python3
"""Name provenance for first-party functions and globals.

Every non-placeholder name in `src/` and in `config/symbols_recovered.txt` gets one
line in `config/name_sources.txt`:

    name addr source evidence

`source` is one of the classes in docs/naming.md, strongest first:

    debug-string   the binary names the entity in text the function itself references: the WHOLE identifier
                   is inside a string the function takes the address of
    file-literal   the function's own `__FILE__` assert literal IS the identifier (`H_Malloc` / h_malloc.c).
                   A literal whose stem is only the unit/prefix of a longer name is not this class: it is a
                   "unit witnessed" note on the name's other class (docs/naming.md)
    upstream-map   the name is in config/symbol_addrs.txt, the upstream Persona 3 decomp's map (Ghidra
                   export plus its authors' own names). Persona 3 retail has no symbols: this is somebody
                   else's naming, NOT a retail witness
    sdk            a RenderWare / CRI / Sony / libc symbol
    p4-twin        the Persona 4 twin carries the name (build/grandfathered_twins.json)
    inferred       our own description; `evidence` must say why (docs/naming.md)
    provisional    a REVIEWED, MEDIUM-confidence function or data name applied for readability while one fact is missing
                   (weaker than `inferred`; never computed, only written by a lane): the line says why the name
                   fits, what is unsure and what evidence would settle it, a `// Provisional name:` comment tag
                   above the function's `// FUN_` marker (or above a declaration of the data object) repeats the doubt
                   and config/name_reviewed.txt carries `provisional medium <lane>`. A MEDIUM struct FIELD name has
                   its own registry, config/field_sources.txt (`Struct 0xOFF name provisional provisional: ..`), and a
                   trailing `// Provisional name:` comment on the field's declaration (every copy of the struct).
                   Provisional enumerators and integer macros have a trailing tag and a config/enum_sources.txt line.
                   `--gate` checks that the places agree (tools/provisional.py; docs/naming.md)

Usage:
    python tools/name_audit.py                  # report; lists unsourced names
    python tools/name_audit.py --write          # seed/refresh config/name_sources.txt
    python tools/name_audit.py --gate           # exit 1 on a name with no line, a duplicate, a new truth finding,
                                                # a provisional function / data name whose registry line, ledger row and tag
                                                # disagree, a provisional field whose registry line and tags disagree
    python tools/name_audit.py --report build/names.json

`--write` is additive: existing lines are kept verbatim (so a reviewer's reason
survives), only missing names are added, and entries whose name no longer exists
are reported, never silently dropped.
"""
from __future__ import annotations

import argparse
import io
import json
import os
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify  # noqa: E402

REPO = Path(__file__).resolve().parents[1]
SOURCES = REPO / "config" / "name_sources.txt"
RETAIL_MAP = REPO / "config" / "symbol_addrs.txt"
RECOVERED = REPO / "config" / "symbols_recovered.txt"
TWINS = REPO / "build" / "grandfathered_twins.json"
# Sibling checkouts, read only; a missing one simply contributes no names.
P3_ROOT = Path(os.environ.get("P3_UPSTREAM_ROOT") or REPO.parent / "Persona3-FES-Decompilation")
P4_ROOT = Path(os.environ.get("P3_P4_ROOT") or REPO.parent / "Persona4-Decompilation")

#: Strongest first; the first class that matches is the one recorded. `upstream-map` was called
#: `retail-symbol` until docs/naming.md's honesty pass: the upstream map is not a retail witness.
CLASSES = ("debug-string", "file-literal", "upstream-map", "sdk", "p4-twin", "inferred", "provisional")
#: The class a reviewer writes by hand for a MEDIUM name (docs/naming.md); `classify` never returns it, `--write` never seeds it,
#: `--refresh-class` never moves a line into or out of it (a promotion is tools/provisional.py promote).
PROVISIONAL = "provisional"
#: Labels that old lines (and lane branches written before the relabel) may still carry.
LEGACY_CLASSES = {"retail-symbol": "upstream-map"}
#: The classes whose evidence is the retail binary naming the WHOLE identifier, not a map and not a prefix.
WITNESS_CLASSES = ("debug-string", "file-literal")

MARKER_RE = re.compile(r"^\s*//\s*FUN_([0-9A-Fa-f]{8})\b")
IDENT_RE = re.compile(r"\b([A-Za-z_]\w*)\s*\(")
STRLIT = re.compile(r'"((?:[^"\\]|\\.)*)"')
FILE_LITERAL = re.compile(r"^[\w./\\-]+\.(?:c|cpp)$")

#: Placeholder shapes: Ghidra/decompiler spellings and their derived aliases.
PLACEHOLDER = [
    re.compile(r"^(?:FUN|func)_[0-9A-Fa-f]{8}(?:_\w+)?$"),
    re.compile(r"^(?:DAT|D|d)_[0-9A-Fa-f]{8}(?:_\w+)?$"),
    re.compile(r"^PTR_(?:\w+_)?[0-9A-Fa-f]{8}(?:_\w+)?$"),
    re.compile(r"^(?:gp0x|[a-z]{1,3}Gp)[0-9A-Fa-f]+(?:_\w+)?$"),     # iGp / uGp / fGp / sGp and the pointer / byte / long forms: pbGp, psGp, puGp, pcGp, piGp, bGp, lGp, cGp
    re.compile(r"^(?:sub|loc|unk|byte|word|dword|qword|flt|off|instr|j)_[0-9A-Fa-f]{4,8}(?:_\w+)?$"),
    re.compile(r"^[a-z]_[\w]*[0-9A-Fa-f]{6,8}(?:_\w+)?$"),   # s_evtMenu_0069ea10
    re.compile(r"^_(?:gp|sp|ra|s\d|f\d+|a\d|v\d|t\d)$"),
    re.compile(r"^(?:uVar|iVar|fVar|sVar|lVar|pVar|cVar|bVar|uStack|iStack|sStack|fStack|"
               r"auStack|asStack|aiStack|afStack|aGp|uGp|iGp)\w*$"),
]

#: SDK families: RenderWare, CRI, Sony and the C runtime linked beside them. Prefix
#: rules match the start of the name (vendor APIs keep their CamelCase spelling);
#: EXACT holds the flat C-runtime names, which must match whole.
SDK_PREFIX = re.compile(
    r"^(?:Rw|Rp|Rt|RwEngine|RwStream|RwImage|RwFrame|RwMatrix|RwV3d|RwRGBA|"
    r"sce|Sif|SifDma|sceSif|sceCdvd|sceDma|sceGif|sceVif|sceVu|"
    r"ADXT|ADX|MWSF|SFD|sfadxt|sjd_|Cri|CRI|"
    r"ACSSND_|adxb_|adxf_|adxpd|AIXP_|cvFs|SJMEM_|SJRBF_|SJRMT_|SJ_|SVM_|"
    r"MPV_|SFHDS_|SFMPS_|SFNM_|SFTIM_|SFTST_|sfply_|ps2rna|DTR_|"
    r"UVAnim|SF[A-Z]+_|ACSS|adxs|SJUNI_|SJX_|MPVLIB_|"
    r"LSC_|lsc_|MWSST_|mwsst_|sf[a-z]+_|dvCi|dtx_|DTX_|adxt_|htCi|"
    r"MPS_|MPSLIB_|mpvhdec_|UTY_|MWSTM_|mwsfd_|mwPly|pl2enc_|svm_|SUD_|"
    r"sif_|RFU|iop_|IOP|"
    r"__|_[a-z])")
SDK_EXACT = re.compile(
    r"^(?:strcat|strchr|strcmp|strcpy|strlen|strncat|strncmp|strncpy|strrchr|strstr|"
    r"memchr|memcmp|memcpy|memmove|memset|printf|fprintf|sprintf|snprintf|vsnprintf|"
    r"sscanf|qsort|bsearch|malloc|calloc|realloc|free|abort|exit|atoi|atof|strtol|strtoul|"
    r"isalnum|isalpha|isdigit|isspace|isupper|islower|tolower|toupper|"
    r"sqrt|sinf|sin|cos|tan|atan|atan2|asin|acos|pow|exp|log|fabs|floor|ceil|fmod|"
    r"acosf|asinf|atanf|atan2f|sinhf|coshf|tanhf|expf|logf|log10f|powf|sqrtf|fmodf|"
    r"SignalSema|iSignalSema|WaitSema|PollSema|CreateSema|DeleteSema|FlushCache|"
    r"RemoveIntcHandler|AddIntcHandler|EnableIntc|DisableIntc|EnableDmac|DisableDmac|"
    r"_InitTLB|GetMemorySize|ResetEntryInt|CpuSuspendIntr|CpuResumeIntr)$")


def is_placeholder(name: str) -> bool:
    if not name:
        return True
    if name in ("_gp", "_sp", "_ra"):
        return True
    return any(rx.match(name) for rx in PLACEHOLDER)


def read_sources():
    """config/name_sources.txt -> ({name: (addr, source, evidence)}, [stale names])."""
    entries, order = {}, []
    if not SOURCES.is_file():
        return entries, order
    for line in SOURCES.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split(None, 3)
        if len(parts) < 4:
            parts += [""] * (4 - len(parts))
        name, addr, source, evidence = parts
        source = LEGACY_CLASSES.get(source, source)
        entries[name] = (addr, source, evidence)
        order.append(name)
    return entries, order


def src_functions():
    """{addr: (name, path, body)} for every marker-backed definition in src/."""
    out = {}
    for path in sorted((REPO / "src").rglob("*.c")):
        if path.name.endswith(".match.c") or path.name.startswith(".permute_"):
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        lines = text.splitlines()
        for m in verify.scan_markers(path, follow_parts=False):
            i = m["line"]
            if m.get("asm_only"):
                out.setdefault(m["addr"], (m["name"], path, "", i))
                continue
            # skip blank lines, directives and comments between the marker and the definition
            # (a residual or evidence note there must not be read as the function's name)
            in_block = False
            while i < len(lines):
                s = lines[i].strip()
                if in_block:
                    in_block = "*/" not in s
                elif not s or s.startswith(("#", "//")):
                    pass
                elif s.startswith("/*"):
                    in_block = "*/" not in s[2:]
                else:
                    break
                i += 1
            if i >= len(lines):
                continue
            ident = IDENT_RE.search(lines[i])
            if not ident:
                continue
            body = "\n".join(lines[i:i + 400])
            out.setdefault(m["addr"], (ident.group(1), path, body, i))
    return out


def upstream_names():
    """The Persona 3 decomp checkout's symbol map ({addr: name}), the source of ours."""
    path = P3_ROOT / "config" / "symbol_addrs.txt"
    out = {}
    if not path.is_file():
        return out
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        m = re.match(r"\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]+);", line)
        if m:
            out.setdefault(int(m.group(2), 16), m.group(1))
    return out


def recovered_symbols():
    """config/symbols_recovered.txt -> {addr: (name, kind)}."""
    out = {}
    if not RECOVERED.is_file():
        return out
    for line in RECOVERED.read_text(encoding="utf-8", errors="replace").splitlines():
        m = re.match(r"\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]+);\s*//\s*type:(\w+)", line)
        if m:
            out.setdefault(int(m.group(2), 16), (m.group(1), m.group(3)))
    return out


def alias_symbols():
    """config/symbol_aliases.txt -> {alias: (addr, kind)}: a second first-party name for an address
    that already has one (a source needs it: docs/linking.md), which needs a provenance line too."""
    import symnames
    out = {}
    for alias, target in symnames.alias_file().items():
        addr = symnames.name_address(target)
        if addr is not None:
            out[alias] = (addr, "func" if addr < 0x600000 else "data")
    return out


def map_names():
    """config/symbol_addrs.txt -> {addr: name}: this repo's copy of the upstream map (not retail symbols)."""
    out = {}
    if not RETAIL_MAP.is_file():
        return out
    for line in RETAIL_MAP.read_text(encoding="utf-8", errors="replace").splitlines():
        m = re.match(r"\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]+);", line)
        if m:
            out.setdefault(int(m.group(2), 16), m.group(1))
    return out


def p4_names():
    """{p4 addr: name} from the Persona 4 checkout's curated symbol map."""
    path = P4_ROOT / "config" / "symbol_addrs.txt"
    out = {}
    if not path.is_file():
        return out
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        m = re.match(r"\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]+);", line)
        if m and not is_placeholder(m.group(1)):
            out[int(m.group(2), 16)] = m.group(1)
    return out


def twin_map():
    """{p3 addr: [p4 addr, ...]} from build/grandfathered_twins.json."""
    out = {}
    if not TWINS.is_file():
        return out
    for addr, pairs in json.loads(TWINS.read_text()).items():
        out[int(addr, 16)] = [int(p[0], 16) for p in pairs]
    return out


def sdk_names():
    """Known SDK/vendor symbol names from the P4 checkout's curated vendor files."""
    names = set()
    for suffix in ("vendor", "libc", "cri", "tge", "sky2"):
        path = P4_ROOT / "config" / f"symbol_names.{suffix}.txt"
        if not path.is_file():
            continue
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            m = re.match(r"\s*([A-Za-z_]\w*)\s*=\s*0x", line)
            if m:
                names.add(m.group(1))
    return names


def retail_strings():
    """{function addr: [(string addr, text)]}: the string literals the RETAIL BINARY's own code takes the
    address of (tools/retail_evidence.py). {} when the retail ELF is not configured (P3_RETAIL_ELF)."""
    try:
        import retail_evidence
        rt = retail_evidence.Retail()
    except (FileNotFoundError, ImportError, OSError):
        return {}
    return {a: e["strings"] for a, e in retail_evidence.scan_all(rt).items() if e["strings"]}


def alnum(text):
    return re.sub(r"[^a-z0-9]", "", text.lower())


COMMON_WORDS = {
    "get", "set", "new", "add", "del", "is", "has", "can", "not", "all", "any", "num",
    "create", "destroy", "open", "close", "init", "size", "count", "index", "ptr",
    "data", "func", "call", "raw", "main", "root", "task", "work", "list", "table",
    "state", "value", "values", "flag", "flags", "type", "max", "min", "the", "and",
}


def share_token(a, b):
    """True when two names share a word: a twin whose names are unrelated is a mapping to check."""
    def tokens(name):
        name = re.sub(r"^(?:sce|Rw|Rp|Rt|K_|k_|Fcl|fcl|sfl|Sfl|btl|Btl|mdl|Mdl|evt|Evt|"
                      r"h_|H_|dat|Dat|scr|Scr|op|Op|br|Br|bp|Bp|bcm|Bcm|bpp|Bpp)", "", name)
        return {t.lower() for t in re.findall(r"[A-Z]?[a-z]+|[A-Z]+(?![a-z])", name)
                if len(t) > 2 and t.lower() not in COMMON_WORDS}
    return bool(tokens(a) & tokens(b))


VENDOR_TREE = re.compile(r"[\/]src[\/](?:rw|sce|cri|lib)[\/]")


def _stem(text):
    return alnum(re.sub(r"\.(?:c|cpp)$", "", text.replace("\\", "/").split("/")[-1]).lstrip("_"))


def witness(name, texts):
    """The retail witness of the WHOLE identifier in a function's own string literals: -> (source, evidence)
    or None. `texts` is [(literal, where)], `where` the evidence suffix naming the retail address ('' for a
    C literal). file-literal: the assert file name IS the name (`H_Malloc` / h_malloc.c). debug-string: a text
    that contains the whole name. An assert file whose stem is only the unit prefix of a longer name witnesses
    the unit, not the name: see unit_witness."""
    key = alnum(name)
    for text, where in texts:
        if FILE_LITERAL.match(text) and len(key) >= 4 and _stem(text) == key:
            return "file-literal", "file:%s%s" % (text, where)
    for text, where in texts:
        if FILE_LITERAL.match(text):
            continue
        if len(text) >= 5 and key and key in alnum(text):
            return "debug-string", 'string:"%s"%s' % (text[:60], where)
    return None


def unit_witness(name, texts):
    """The assert file literal a function carries whose stem is the unit prefix of the name (but not all of it):
    -> 'unit witnessed: assert br_res.c (retail 0x006a4270)' or ''. A prefix note, not a class: it says which
    translation unit the code is in, and nothing about the rest of the name."""
    key = alnum(name)
    for text, where in texts:
        if FILE_LITERAL.match(text):
            stem = _stem(text)
            if len(stem) >= 4 and key.startswith(stem) and stem != key:
                return "unit witnessed: assert %s%s" % (text, where)
    return ""


def classify(name, body, addr, ctx):
    """-> (source, evidence) for one name. First class that matches wins: a witness of the whole identifier
    (the function's own literals in the C body or in the retail binary) comes before the maps, because a map is
    somebody's opinion and a witness is retail text. A map name that also carries a unit-prefix witness or is
    spelled like an SDK symbol keeps its class and says so in the evidence."""
    texts = [(m.group(1), "") for m in STRLIT.finditer(body or "")]
    texts += [(t, " (retail 0x%08x)" % v) for v, t in ctx.get("strings", {}).get(addr, ())]
    found = witness(name, texts)
    if found:
        return found
    path = ctx.get("path") or ""
    vendor_tree = bool(path and VENDOR_TREE.search(path))
    sdk_name = name in ctx["sdk"] or bool(SDK_PREFIX.match(name)) or bool(SDK_EXACT.match(name))
    mapped = ctx["map"].get(addr)
    if mapped and mapped == name:
        note = "".join("; " + n for n in (
            unit_witness(name, texts),
            "SDK-named, binding from the map" if (vendor_tree or sdk_name) else "") if n)
        if ctx["upstream"].get(addr) == name:
            return "upstream-map", "upstream:config/symbol_addrs.txt:0x%08X%s" % (addr, note)
        return "upstream-map", "config/symbol_addrs.txt:0x%08X%s" % (addr, note)
    if vendor_tree:
        return "sdk", "vendor source tree (%s)" % path.replace("\\", "/").split("/src/")[-1]
    if sdk_name:
        return "sdk", "vendor symbol (%s)" % ("P4 vendor tables" if name in ctx["sdk"] else "family prefix")
    for p4addr in ctx["twins"].get(addr, ()):
        p4name = ctx["p4"].get(p4addr)
        if p4name and share_token(name, p4name):
            return "p4-twin", "P4 0x%08X %s" % (p4addr, p4name)
    return "inferred", ""


def collect(verbose=False):
    """-> {name: (addr, source, evidence, kind)} for every non-placeholder name."""
    ctx = {"map": map_names(), "p4": p4_names(), "twins": twin_map(),
           "sdk": sdk_names(), "upstream": upstream_names(), "strings": retail_strings()}
    found = {}
    for addr, (name, path, body, _line) in sorted(src_functions().items()):
        if is_placeholder(name):
            continue
        ctx["path"] = str(path)
        source, evidence = classify(name, body, addr, ctx)
        found.setdefault(name, (addr, source, evidence, "func"))
    ctx["path"] = ""
    for addr, (name, kind) in sorted(recovered_symbols().items()):
        if is_placeholder(name) or name in found:
            continue
        source, evidence = classify(name, "", addr, ctx)
        found[name] = (addr, source, evidence, kind)
    for name, (addr, kind) in sorted(alias_symbols().items()):
        if is_placeholder(name) or name in found:
            continue
        source, evidence = classify(name, "", addr, ctx)
        found[name] = (addr, source, evidence, kind)
    if verbose:
        for name, (addr, source, evidence, kind) in sorted(found.items()):
            print(f"{addr:08x} {source:<13} {name} {evidence}")
    return found


def render(found, existing, order):
    """The file text: keep existing lines (and their order), append/refresh the rest."""
    lines = [
        "# Name provenance: name addr source evidence",
        "# One line per non-placeholder first-party function or global.",
        "# source is one of: " + ", ".join(CLASSES) + ".",
        "# Strongest first; docs/naming.md defines each class and the rule that an",
        "# `inferred` name must say why in `evidence`. tools/name_audit.py maintains",
        "# this file (--write adds missing names, never rewrites a reviewer's reason).",
        "# `provisional` (weakest, written by a lane, never seeded) is a reviewed MEDIUM function or data name:",
        "# `provisional: <why>; unsure: <what is unsure>; missing: <evidence that would settle it>`, with a",
        "# `// Provisional name: <unsure>` tag in the source and a `provisional medium <lane>` row in",
        "# config/name_reviewed.txt (tools/provisional.py; docs/naming.md, \"Provisional names\").",
        "",
    ]
    seen = set()
    for name in order:
        addr, source, evidence = existing[name]
        if name not in found:
            lines.append(f"{name} {addr} {source} {evidence}".rstrip())
            seen.add(name)
            continue
        cur_addr, cur_source, cur_evidence, _kind = found[name]
        if source == "inferred" and cur_source != "inferred" and not evidence:
            # an unsourced placeholder entry: upgrade it, the seeded class is stronger
            lines.append(f"{name} {cur_addr:08x} {cur_source} {cur_evidence}".rstrip())
        else:
            lines.append(f"{name} {addr} {source} {evidence}".rstrip())
        seen.add(name)
    for name in sorted(found, key=lambda n: (found[n][0], n)):
        if name in seen:
            continue
        addr, source, evidence, _kind = found[name]
        lines.append(f"{name} {addr:08x} {source} {evidence}".rstrip())
    return "\n".join(lines) + "\n"


def refresh_classes(found, existing, only=None, demote_prefix=False):
    """Rewrite lines whose name classifies differently now. -> [(name, old, new)].

    * `inferred` lines whose name classifies stronger now move up (any stronger class);
    * `upstream-map` lines (and the old `retail-symbol` label) move to a witness class (debug-string,
      file-literal: the retail text names the WHOLE identifier) when there is one; otherwise the old label becomes
      `upstream-map` and the evidence gains the "unit witnessed" / "SDK-named" note classify now records;
    * `demote_prefix`: a `file-literal` function line whose assert literal is only the unit prefix of the name
      (`file:br_res.c` on `brRes00233970`) moves to the class the name has without it, the prefix witness kept
      in the evidence (an `inferred` line says it has no function-level reason).

    `only` restricts the lines considered to those whose current class is in it (None: all)."""
    text = io.open(SOURCES, encoding="utf-8", newline="").read() if SOURCES.is_file() else ""
    lines = text.split("\n")
    crlf = [ln.endswith("\r") for ln in lines]            # keep a CRLF file's line endings
    lines = [ln.rstrip("\r") for ln in lines]
    upgraded = []
    for i, line in enumerate(lines):
        parts = line.split(None, 3)
        if len(parts) < 3:
            continue
        if only is not None and parts[2] not in only:
            continue
        evidence_now = parts[3] if len(parts) > 3 else ""
        if parts[2] == "p4-twin" and parts[0] in found and found[parts[0]][1] == "inferred":
            # The twin map pairs addresses, not names; a P4 name sharing no word with
            # ours is a mapping to check, not provenance for this name.
            lines[i] = f"{parts[0]} {parts[1]} inferred"
            existing[parts[0]] = (parts[1], "inferred", "")
            upgraded.append((parts[0], "p4-twin", "inferred"))
            continue
        if parts[2] in LEGACY_CLASSES or parts[2] == "upstream-map":
            old_class = parts[2]
            new_class, evidence = (found[parts[0]][1:3] if parts[0] in found else ("", ""))
            if new_class in WITNESS_CLASSES and evidence:
                lines[i] = f"{parts[0]} {parts[1]} {new_class} {evidence}".rstrip()
                existing[parts[0]] = (parts[1], new_class, evidence)
                upgraded.append((parts[0], old_class, new_class))
            elif new_class == "upstream-map" and evidence.startswith(evidence_now) and evidence != evidence_now \
                    or old_class in LEGACY_CLASSES:
                if new_class == "upstream-map" and evidence.startswith(evidence_now):
                    evidence_now = evidence
                target = LEGACY_CLASSES.get(old_class, old_class)
                lines[i] = f"{parts[0]} {parts[1]} {target} {evidence_now}".rstrip()
                existing[parts[0]] = (parts[1], target, evidence_now)
                if old_class in LEGACY_CLASSES:
                    upgraded.append((parts[0], old_class, target))
            continue
        if demote_prefix and parts[2] == "file-literal" and parts[0] in found:
            m = re.match(r"file:(\S+?)(?: \(retail 0x[0-9a-f]+\))?(?:[;,\s]|$)", evidence_now)
            name = parts[0]
            if not m or found[name][3] != "func" or _stem(m.group(1)) == alnum(name):
                continue
            new_class, evidence = found[name][1:3]
            if new_class in WITNESS_CLASSES:
                continue
            where = re.search(r"\(retail 0x[0-9a-f]+\)", evidence_now)
            note = "unit witnessed: assert %s%s" % (m.group(1), " " + where.group(0) if where else "")
            # the author's commentary after the cited file name is kept (it is the reason, when there is one)
            rest = re.sub(r"^\s*(?:\(retail 0x[0-9a-f]+\))?[;,]?\s*", "", evidence_now[m.end(1):]).strip()
            if new_class == "inferred":
                evidence = "inferred: %s (%s)" % (rest or "no function-level reason recorded", note)
            else:
                if note not in evidence:
                    evidence = "%s; %s" % (evidence, note)
                if rest:
                    evidence = "%s; %s" % (evidence, rest)
            lines[i] = f"{name} {parts[1]} {new_class} {evidence}".rstrip()
            existing[name] = (parts[1], new_class, evidence)
            upgraded.append((name, "file-literal", new_class))
            continue
        if parts[2] != "inferred":
            continue
        name = parts[0]
        if name not in found:
            continue
        addr, new_class, evidence, _kind = found[name]
        if new_class == "inferred" or not evidence:
            continue
        lines[i] = f"{name} {parts[1]} {new_class} {evidence}".rstrip()
        existing[name] = (parts[1], new_class, evidence)
        upgraded.append((name, "inferred", new_class))
    if text:
        io.open(SOURCES, "w", encoding="utf-8", newline="").write(
            "\n".join(ln + ("\r" if cr else "") for ln, cr in zip(lines, crlf)))
    return upgraded


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0],
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--write", action="store_true", help="seed/refresh config/name_sources.txt")
    ap.add_argument("--gate", action="store_true", help="exit 1 when a name has no line")
    ap.add_argument("--report", help="write the per-name table as JSON")
    ap.add_argument("--list", help="print names of one class (or `unsourced`)")
    ap.add_argument("--refresh-class", action="store_true",
                    help="upgrade lines whose name now has a stronger class (inferred -> any, "
                         "upstream-map -> a witness class; the old retail-symbol label becomes upstream-map)")
    ap.add_argument("--demote-prefix-only", action="store_true",
                    help="with --refresh-class: move file-literal lines whose assert file is only the unit "
                         "prefix of the name to their real class (the prefix witness stays in the evidence)")
    ap.add_argument("--from", dest="only", metavar="CLASS[,CLASS]",
                    help="with --refresh-class: only lines whose current class is one of these")
    args = ap.parse_args(argv)

    found = collect()
    existing, order = read_sources()
    missing = sorted((n for n in found if n not in existing), key=lambda n: found[n][0])
    stale = sorted(n for n in existing if n not in found)

    # the class RECORDED in name_sources.txt (the committed claim), falling back to the computed one for a
    # name with no line yet; `stronger` lists names whose evidence classifies higher than the line says
    recorded = {n: (existing[n][1] if n in existing else found[n][1]) for n in found}
    counts = Counter(recorded.values())
    rank = {c: i for i, c in enumerate(CLASSES)}
    stronger = [n for n in found if n in existing and existing[n][1] != PROVISIONAL
                and rank.get(found[n][1], 99) < rank.get(existing[n][1], 99)]
    # a provisional line whose name classifies as something stronger than `inferred` now (a P4 twin, a retail string, the map): a promotion candidate
    promotable = [n for n in found if n in existing and existing[n][1] == PROVISIONAL
                  and rank.get(found[n][1], 99) < rank["inferred"]]

    if args.refresh_class:
        only = set(args.only.split(",")) if args.only else None
        upgraded = refresh_classes(found, existing, only, args.demote_prefix_only)
        print(f"relabelled/moved {len(upgraded)} line(s)")
        for name, old_class, new_class in upgraded[:20]:
            print(f"  {name}: {old_class} -> {new_class}")

    if args.write:
        SOURCES.write_text(render(found, existing, order), encoding="utf-8", newline="")
        print(f"wrote {SOURCES.relative_to(REPO)}: {len(found)} names "
              f"({len(missing)} added, {len(existing)} existing)")

    if args.report:
        payload = {name: {"addr": "%08x" % addr, "source": source,
                          "evidence": evidence, "kind": kind,
                          "in_file": name in existing}
                   for name, (addr, source, evidence, kind) in found.items()}
        Path(args.report).write_text(json.dumps(payload, indent=1) + "\n")
        print(f"wrote {args.report}")

    if args.list:
        if args.list == "unsourced":
            for name in missing:
                print("%08x %s" % (found[name][0], name))
        elif args.list == PROVISIONAL:
            # a hand-written class: listed from the registry (the computed class is never provisional)
            for name in sorted(found, key=lambda n: found[n][0]):
                if existing.get(name, ("", "", ""))[1] == PROVISIONAL:
                    print("%08x %s %s" % (found[name][0], name, existing[name][2]))
        else:
            for name in sorted(found, key=lambda n: found[n][0]):
                if found[name][1] == args.list:
                    print("%08x %s %s" % (found[name][0], name, found[name][2]))
        return 0

    print(f"first-party names: {len(found)}   lines: {len(existing)}   (class as recorded in {SOURCES.name})")
    for cls in CLASSES:
        print(f"  {cls:<14} {counts.get(cls, 0):>5}")
    if stronger:
        print(f"  {len(stronger)} line(s) classify stronger than recorded "
              f"(python tools/name_audit.py --refresh-class [--from CLASS])")
    blank = [n for n in found
             if found[n][1] == "inferred"
             and existing.get(n, ("", "", ""))[1] != PROVISIONAL
             and not (existing.get(n, ("", "", ""))[2] or found[n][2])]
    print(f"  inferred with no reason yet: {len(blank)}")
    if promotable:
        print(f"  {len(promotable)} provisional name(s) now classify stronger than `inferred` "
              f"(new evidence: review, then python tools/provisional.py promote): "
              + ", ".join(promotable[:5]) + (" ..." if len(promotable) > 5 else ""))
    print(f"unsourced (no line in {SOURCES.name}): {len(missing)}")
    for name in missing[:20]:
        print(f"  {found[name][0]:08x} {name}")
    if len(missing) > 20:
        print(f"  ... {len(missing) - 20} more")
    if stale:
        print(f"stale entries (name no longer exists): {len(stale)}")
        for name in stale[:10]:
            print(f"  {name}")

    if args.gate:
        new = [n for n in missing if existing]  # once the file exists, any addition is new
        status = 0
        if new:
            print(f"\nname gate: {len(new)} name(s) with no provenance line")
            status = 1
        else:
            print("\nname gate: every first-party name has a provenance line")
        # provisional names: registry line, ledger row and `// Provisional name:` tag must agree (tools/provisional.py)
        # struct fields: config/field_sources.txt and the trailing tags on every copy of the struct
        import provisional
        problems = provisional.check_all(existing, found, provisional.read_ledger())
        nfun, nfield = provisional.counts(existing, provisional.read_field_registry()[0])
        if problems:
            print(f"\nprovisional gate: {len(problems)} problem(s) (docs/naming.md, \"Provisional names\")")
            for name, msg in problems[:30]:
                print(f"  {name}: {msg}")
            status = 1
        else:
            print(f"provisional gate: {nfun} provisional function/data name(s), {nfield} provisional field(s); registries (including constants), ledger and tags agree")
        # one name per address: the registry and the legacy spellings (tools/name_dupes.py)
        import name_dupes
        print()
        status = name_dupes.gate() or status
        # names the retail binary contradicts (tools/name_truth.py; config/name_truth_baseline.txt is the debt list)
        import name_truth
        print()
        return name_truth.gate() or status
    return 0


if __name__ == "__main__":
    sys.exit(main())
