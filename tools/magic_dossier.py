#!/usr/bin/env python3
"""Dossier of the magic-number keys of the readability census: everything a proposer or reviewer needs to name one key's numbers.

`tools/readability.py` counts a literal written where a name belongs per KEY (a struct member `F:BtlUnit.charId`, a callee argument
`A:datGetFlag:0`, a function's local `L:fn:local`, a global `G:name`, a call result `C:callee`) once the key has >= 3 literal sites.
This tool takes that census (the `magic` and `named` records of `readability.py --raw`) and, per key, writes the dossier a proposer works
from (round 5 "T1", docs/naming.md "Naming the magic numbers"):

  * the VALUE HISTOGRAM (value, sites, contexts, files) and the class + tier of <worktree> section 2.1;
  * the PEERS: the enumerators / macros already written at this key's other sites, and the existing enums or macro groups that name most
    of its values (a candidate to extend rather than a new enum);
  * the FIELD / CALLEE: the struct member's declaration with its comment, the prototype's parameter name, where it is defined;
  * the SITES with +-3 lines and the enclosing function, the CALLERS (enclosing functions; with --callers, who calls those);
  * a PROPOSAL SKELETON in the r2-*-enums.tsv row format (`enum, key, constant, value, confidence, evidence, provisional_tag`;
    one row per value, per single bit for a flag word; `todo` rows for the proposer to fill, `existing` rows for names that exist) and,
    with --rule, a DRAFT of the config/enum_rules.txt records (family + rule) that will rewrite the sites once the row is reviewed
    (tools/enum_sites.py --check --rows reviewed.tsv says what is still missing).

    python tools/magic_dossier.py --list [--tier A] [--class flag-mask] [--group battle] [--unit btlAction] [--top 40]
    python tools/magic_dossier.py F:BtlAction.activeFlags A:datGetFlag:0          # a dossier per key
    python tools/magic_dossier.py --family BtlAction                            # every key of a struct / callee / function
    python tools/magic_dossier.py F:BtlUnit.flags3 --skeleton out.tsv --rule    # the TSV rows and the draft rule records
    python tools/magic_dossier.py --list --tier C --accept-lines "layout, colour or timing: no name adds meaning" --reviewer owner
                                                                                # candidate lines for config/magic_accepted.txt
    python tools/magic_dossier.py --classes                                     # the class / tier table

The census comes from --raw FILE (a `tools/readability.py --raw` file), else build/readability_raw.json, else it is made (libclang, ~1 min,
-j) and cached there; --refresh makes it again. Read only: nothing in the tree is edited. Classes and tiers are HEURISTIC (name based; the
inventory read 50 sites of the ten biggest classes by hand: 75-80% right, errors between neighbouring classes): they order and size the work,
and every proposal is still read by a reviewer.
"""
from __future__ import annotations

import argparse
import bisect
import collections
import json
import re
import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
REPO = TOOLS.parent
sys.path.insert(0, str(TOOLS))
import magic_owner as MO  # noqa: E402
import readability as R  # noqa: E402

MIN_SITES = 3          # the census threshold: a key is flagged with >= 3 literal sites
GROUP = {"battle": "battle", "field-event-script": "field", "engine": "engine", "ui-menu": "uicalpers", "calendar-social": "uicalpers",
         "persona-skill-item-data": "uicalpers"}


def entity_of(rel):          # indirection for the tests (the census' own definition of a unit)
    return R.entity_of(rel)


# ---------------------------------------------------------------------------------------------- classes and tiers (R5 section 2.1)
#: tier A: a modder needs it to read gameplay; B: subsystem-internal state / flags of UI, effects, engine (A where the unit is gameplay code); C: leave
A_CLASSES = frozenset(("game-id", "game-flag-id", "field-map-id", "save-chunk-id", "packet-kind", "chance-percent", "resource-id", "sound-id",
                       "message-id", "aux-slot", "flag-mask-existing-macros"))
B_CLASSES = frozenset(("flag-mask", "state-enum", "switch-other", "arg-other", "task-priority"))
GAMEPATH = re.compile(r"^src/(Battle/|Main/Battle/Data/|Main/g_data|datCalc|datCalendar|Event/mt_evt|Script/|Kosaka/|Scene/|Yajima/y_(misc|lmap)|comu)")

#: class -> (tier, what to do): the order of CLASS_TABLE is the order of the matching rules in classify()
CLASS_TABLE = collections.OrderedDict([
    ("flag-mask", ("B", "named flag bits (enum/macros)")),
    ("flag-mask-existing-macros", ("A", "UNIT_BADSTATUS_/AFFINITY_/ELEMENT_MASK_ macros exist: extend enum_sites mask rules")),
    ("save-chunk-id", ("A", "save-format section ids / sizes (SaveChunkId enum + sizeof)")),
    ("field-map-id", ("A", "field major/minor ids (k_majorIds.h, minor tables)")),
    ("game-id", ("A", "GameIds enum (enum_sites rule)")),
    ("packet-kind", ("A", "battle packet kinds/modes (BtlPacketKind enum)")),
    ("aux-slot", ("A", "aux data slot index (name table)")),
    ("game-flag-id", ("A", "FLG_* macros (g_flags.h): add the missing flag names")),
    ("sound-id", ("A", "sound/bgm/se ids (hsndIds.h; cue table)")),
    ("message-id", ("A", "message-table ids (bmd rows)")),
    ("resource-id", ("A", "resource/file ids (name table)")),
    ("task-priority", ("B", "kwlnTask priority numbers (KWLN_PRIO_*, kwlnTask.h): extend the enum")),
    ("fixed-point-angle", ("C", "fixed-point / angle units (0x1000 = 1.0, 0x10000 = 2pi): name the unit once")),
    ("table-size", ("C", "table sizes / limits: named constants beside the table")),
    ("chance-percent", ("A", "probability/range: comment or named constant (modder-visible balance numbers)")),
    ("timing-count", ("C", "frame counts/limits: named constants where tuning matters, else leave")),
    ("state-enum", ("B", "per-struct state/kind enum (enum_sites 'cmp' rule + new enum)")),
    ("switch-other", ("B", "case labels over a field/local: enum candidates, name by hand")),
    ("colour-alpha", ("C", "colour channels: leave (or RGBA constants)")),
    ("sprite-index", ("C", "sprite/texture/animation indices: names need the asset (enum per pack) - low value")),
    ("layout-geometry", ("C", "coordinates/sizes/depths: fine as-is (name only recurring ones)")),
    ("draw-misc", ("C", "drawing arguments: fine as-is")),
    ("arg-other", ("B", "unclassified callee argument")),
    ("ordinal-limit", ("C", "limits/thresholds on fields: named only when a table size")),
    ("other", ("C", "unclassified")),
])


def label_of(key, protos):
    """(owner, name) of a census key: struct + field, callee + its parameter's name, function + local."""
    t = key[0]
    if t == "A":
        _, callee, pos = key.split(":")
        pn = protos.get(callee)
        p = pn[int(pos)] if pn and int(pos) < len(pn) else None
        return callee, p or ("arg%s" % pos)
    if t == "F":
        return MO.split_field_key(key)
    if t == "L":
        parts = key.split(":")
        return parts[1], parts[2] if len(parts) > 2 else ""
    return key[2:], ""


def classify(kr, protos):
    """-> (class, treatment) of a key record (tools/readability keys, see build_keys): the ruleset of R5-INVENTORY.md section 2.1.
    First match wins; `kr` needs key, kind, ctxs, vals."""
    owner, name = label_of(kr["key"], protos)
    ctxs = kr["ctxs"]
    main_ctx = max(ctxs, key=ctxs.get)
    vals = [v for v, _c in kr["vals"]]
    own, nm = owner.lower(), name.lower()
    both = own + " " + nm
    t = kr["kind"]
    if t == "A" and re.search(r"flags?$|^flags|mask|excluded|options|badstatus|dataflags|enableflags|requestflags", nm):
        return "flag-mask", CLASS_TABLE["flag-mask"][1]
    if t == "A" and re.search(r"depth", both):
        return "layout-geometry", CLASS_TABLE["layout-geometry"][1]
    if main_ctx == "mask" and re.search(r"badstatus|passive|affin|elementmask|statusmask", both):
        return "flag-mask-existing-macros", CLASS_TABLE["flag-mask-existing-macros"][1]
    if main_ctx == "mask":
        return "flag-mask", CLASS_TABLE["flag-mask"][1]
    if re.search(r"applysavechunk|savewrite|evtsave|savescene|savesection", both):
        return "save-chunk-id", CLASS_TABLE["save-chunk-id"][1]
    if re.search(r"fldminorid|fldmajorid|mapmajor|mapminor|\bmajor\b|\bminor\b|k_fldevent|fldmajor|fldminor", both):
        return "field-map-id", CLASS_TABLE["field-map-id"][1]
    if re.search(r"buff|badstatus|physicalcondition|itemcategory|weapontype|socialLinkLevel".lower(), both) or re.search(r"\belement\b|elementmask", nm):
        return "game-id", CLASS_TABLE["game-id"][1]
    if re.search(r"btlpacket|btlcreate|btlformation|btlmaincreate|btlunitcreate|btltargetcreate|btleffectcreate", own) and re.search(
            r"^id$|type|kind|mode|param|value|arg", nm):
        return "packet-kind", CLASS_TABLE["packet-kind"][1]
    if re.search(r"auxdata", own):
        return "aux-slot", CLASS_TABLE["aux-slot"][1]
    if re.search(r"datgetflag|datsetflag|datclearflag|datflag|setflag|getflag|flagbit|checkflag", own) or (name == "bit" and "flag" in own):
        return "game-flag-id", CLASS_TABLE["game-flag-id"][1]
    if re.search(r"charid|skillid|itemid|personaid|encountid|enemyid|arcana|unitid|pcid|equipid|weaponid|effectid|helpid|speakerid", both):
        return "game-id", CLASS_TABLE["game-id"][1]
    if re.search(r"bgm|sdksnd|h_snd|hsnd|playse|startse|sestart|playvoice|voiceid|cue|sndplay|sndstart|soundcreate|btlsound|soundid|se\b|streamid",
                 both) and main_ctx == "arg":
        return "sound-id", CLASS_TABLE["sound-id"][1]
    if re.search(r"msgid|messageid|msg|message|nmmes|mesid|textid|label|helpmes|window.*request", both):
        return "message-id", CLASS_TABLE["message-id"][1]
    if re.search(r"pakfile|resourcename|resname|resid|resource|hsfdasync|loadres|fileid|filename|pakid|pakindex|archive|file", both) and main_ctx == "arg":
        return "resource-id", CLASS_TABLE["resource-id"][1]
    if re.search(r"kwlntask", own) and re.search(r"priority|prio", nm):
        return "task-priority", CLASS_TABLE["task-priority"][1]
    fixed = {0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, 0x10000, 0x20000, 0x40000, 360, 180, 90, 4096, 65536}
    if main_ctx in ("arg", "ord", "cmp") and vals and sum(1 for v in vals[:8] if abs(v) in fixed) * 2 >= len(vals[:8]) and re.search(
            r"angle|rot|scale|fixed|frac|ratio|speed|fov|zoom|dir|tilt|yaw|pitch|roll|sin|cos|lerp|ease|blend|height|dist|radius|accel", both):
        return "fixed-point-angle", CLASS_TABLE["fixed-point-angle"][1]
    if re.search(r"count|capacity|limit|max|\bnum\b|size|length|stride|entries|slots|numrows|rows|pagesize|columns", nm) and not re.search(
            r"draw|sprite|font|tex|rand", own):
        return "table-size", CLASS_TABLE["table-size"][1]
    if re.search(r"datcalcrand|rand", own) or (t == "C" and "rand" in own):
        return "chance-percent", CLASS_TABLE["chance-percent"][1]
    if re.search(r"frame|timer|wait|duration|delay|timeout|count|interval|age|tick|time|speed|rate|period|life|remain", nm) and not re.search(
            r"sprite|draw|tex", own):
        return "timing-count", CLASS_TABLE["timing-count"][1]
    if main_ctx in ("case", "cmp") and re.search(
            r"state|mode|phase|step|stage|seq|kind|type|operation|page|tab|status|proc|action|command|cmd|menu|scene|select|screen|category|sel|op$|"
            r"anim|result|event|stat|act|branch|route|step|cursor|focus|dir", nm):
        return "state-enum", CLASS_TABLE["state-enum"][1]
    if main_ctx in ("case", "cmp") and t in ("F", "L", "C", "G"):
        return "switch-other", CLASS_TABLE["switch-other"][1]
    if re.search(r"alpha|colou?r|rgba|tint|\br\b|\bg\b|\bb\b|\ba\b|red|green|blue|fade|brightness|shade|intens", nm):
        return "colour-alpha", CLASS_TABLE["colour-alpha"][1]
    if re.search(r"sprite|texture|tex\b|tile|entryindex|outputindex|spriteindex|frameindex|packindex|animindex|packentry|icon|image|panel|bptex|"
                 r"fcldraw|campd8|drawpack|maestro|atlas|motionindex|anim", both) and main_ctx == "arg":
        return "sprite-index", CLASS_TABLE["sprite-index"][1]
    if re.search(r"\bx\b|\by\b|^x|^y|pos|scale|width|height|\bw\b|\bh\b|size|offset|depth|layer|priority|zorder|row|column|col\b|radius|dist|angle|rot|"
                 r"vertex|coord|margin|pad\b|space|length|len\b|top|left|right|bottom|start|end|from|to\b|step|speed|zoom|fov|near|far", nm):
        return "layout-geometry", CLASS_TABLE["layout-geometry"][1]
    if re.search(r"draw|sprite|rect|font|text|window|cursor|panel|transition|quad|model|mdl|camera|cam|eff|light|fog|rw|rp", own):
        return "draw-misc", CLASS_TABLE["draw-misc"][1]
    if kr["kind"] == "A":
        return "arg-other", CLASS_TABLE["arg-other"][1]
    if main_ctx == "ord":
        return "ordinal-limit", CLASS_TABLE["ordinal-limit"][1]
    return "other", CLASS_TABLE["other"][1]


def tier_of(cls, unit):
    if cls in A_CLASSES:
        return "A"
    if cls in B_CLASSES:
        # a key owned by a header (a struct's declaration, tools/magic_owner.py) is judged by the matching src/ path: include/Battle/x.h ~ src/Battle/x.c
        path = unit or ""
        return "A" if GAMEPATH.match(path) or GAMEPATH.match(path.replace("include/", "src/", 1)) else "B"
    return "C"


def key_family(key):
    """What a `--family` selects by: the struct of a member key, the callee of an argument / call key, the function of a local, the global."""
    t = key[0]
    if t == "F":
        return MO.named_owner(MO.split_field_key(key)[0])
    if t == "A":
        return key.split(":")[1]
    if t == "L":
        return key.split(":")[1]
    return key[2:]


# ---------------------------------------------------------------------------------------------- the census
def load_census(raw_path=None, jobs=4, refresh=False, allow_stale=False, write_cache=True, root=None):
    """(raw, units): the merged `readability.py --raw` records.

    A census file carries a stamp (readability.census_stamp: the hashes of every file of src/ and include/, the census code, both preprocessing
    arms with the clang arguments and the libclang version) and is used only when that stamp is the stamp of THIS tree. A given file that is stale
    (or unstamped: made by an older tool) is refused unless `allow_stale` (then it warns); the default cache `build/readability_raw.json` is
    simply made again, and written only when `write_cache` (read-only trees: pass False, the census then lives in memory)."""
    path = Path(raw_path) if raw_path else R.RAW_CACHE
    current = R.census_stamp(root)
    if path.is_file() and not (refresh and not raw_path):
        try:
            return R.load_raw(path, check=True, allow_stale=allow_stale, current=current)
        except R.StaleCensus as exc:
            if raw_path:
                sys.exit("magic_dossier: %s (regenerate it with `python tools/readability.py --raw %s`, or --allow-stale)" % (exc, raw_path))
            print("magic_dossier: %s: making the census again" % exc, file=sys.stderr)
    if raw_path:
        sys.exit("magic_dossier: %s does not exist (python tools/readability.py --raw %s)" % (raw_path, raw_path))
    raw, errors, units = R.extract(jobs, "")
    for p, e in errors:
        print("magic_dossier: parse failed: %s: %s" % (p, e), file=sys.stderr)
    if write_cache:
        R.save_raw(path, raw, units, current)      # the stamp of the tree BEFORE the walk: an edit during it makes the cache stale, not wrong
    return raw, units


def build_keys(raw, min_sites=MIN_SITES, protos=None, owners=None):
    """[key record] of the census `magic` / `named` records: key, kind, n, vals [(value, sites)], ctxs, sites, named, enum, unit, domain, group,
    files, class, treatment, tier. Sorted by sites, biggest first; keys under `min_sites` literal sites are not flagged by the census.

    `unit` is the OWNER of the key under the one rule readability.py's ratchet uses (tools/magic_owner.py: the file that declares / defines the key,
    persisted in config/readability_identities.txt; `owners` overrides the persisted map), not the unit with the most sites (`main_unit`)."""
    raw = R.portable_raw(dict(raw))                 # a key never carries the path of the host that made the census (tools/magic_owner.py)
    sites, named = collections.defaultdict(list), collections.defaultdict(list)
    enum = collections.defaultdict(bool)
    for rel, line, col, key, ctx, val, en in sorted(raw["magic"]):
        sites[key].append((rel, line, col, ctx, val))
        enum[key] = enum[key] or bool(en)
    for rel, line, col, key, ctx, how in sorted(raw["named"]):
        named[key].append((rel, line, col, ctx, how))
    out = []
    if owners is None:
        ids_file, _problems = MO.read(R.REPO / MO.IDENTITIES)
        owners = MO.persisted_owners(ids_file)
    wanted = {k for k, ss in sites.items() if len(ss) >= min_sites}
    omap = MO.owner_map(raw, entity_of, owners, MO.Resolver(R.read_sources()), keys=wanted)
    for key, ss in sites.items():
        if len(ss) < min_sites:
            continue
        ents = collections.Counter(entity_of(s[0]) for s in ss)
        unit = omap[key]["entity"]
        dom = R.domain_of(unit)
        vals = collections.Counter(s[4] for s in ss)
        kr = {"key": key, "kind": key[0], "n": len(ss), "nvals": len(vals), "vals": vals.most_common(),
              "ctxs": dict(collections.Counter(s[3] for s in ss)), "sites": ss, "named": named.get(key, []), "enum": enum[key], "unit": unit,
              "units": len(ents), "main_unit": ents.most_common(1)[0][0], "identity": omap[key]["identity"], "domain": dom, "group": GROUP.get(dom, "engine"), "files": collections.Counter(s[0] for s in ss)}
        kr["class"], kr["treatment"] = classify(kr, protos or {})
        kr["tier"] = tier_of(kr["class"], unit)
        out.append(kr)
    out.sort(key=lambda r: (-r["n"], r["key"]))
    return out


# ---------------------------------------------------------------------------------------------- source text helpers
_TEXT = {}


def source_lines(rel):
    got = _TEXT.get(rel)
    if got is None:
        try:
            got = (REPO / rel).read_text(encoding="latin-1").splitlines()
        except OSError:
            got = []
        _TEXT[rel] = got
    return got


def context(rel, line, n=3):
    """[(line number, text)] of the n lines either side of `line` (1-based)."""
    lines = source_lines(rel)
    return [(i, lines[i - 1]) for i in range(max(1, line - n), min(len(lines), line + n) + 1)]


class FnIndex:
    """Enclosing function of a (file, line) from the census `fn_def` records (name, first line, last line)."""

    def __init__(self, raw):
        self.by_file = collections.defaultdict(list)
        self.defs = {}
        for rel, line, col, name, a, b, doc in sorted(raw.get("fn_def", ())):
            self.by_file[rel].append((a, b, name))
            self.defs.setdefault(name, (rel, a, b))
        for rel in self.by_file:
            self.by_file[rel].sort()
        self.starts = {rel: [x[0] for x in v] for rel, v in self.by_file.items()}

    def at(self, rel, line):
        v = self.by_file.get(rel)
        if not v:
            return None
        i = bisect.bisect_right(self.starts[rel], line) - 1
        while i >= 0:
            a, b, name = v[i]
            if a <= line <= b:
                return name
            if b < line and i > 0 and v[i - 1][1] >= line:
                i -= 1
                continue
            break
        return None


def prototypes(names):
    """{callee: [parameter name or None per position]} from the declarations in include/ and src/ (the declaration with most named parameters)."""
    names = set(names)
    out = {}
    rx = re.compile(r"^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\(([^()]*)\)\s*[;{]", re.M)
    plain = re.compile(r"^(void|s8|s16|s32|u8|u16|u32|s64|u64|int|char|short|long|float|f32|unsigned|signed|const|BOOL)$")

    def pname(p):
        p = re.sub(r"\[.*?\]", "", p).strip()
        m = re.search(r"([A-Za-z_]\w*)\s*$", p)
        if not m or plain.match(m.group(1)) or (len(p.split()) < 2 and "*" not in p):
            return None
        return m.group(1)

    for base in ("include", "src"):
        for f in sorted((REPO / base).rglob("*")):
            if f.suffix not in (".h", ".c"):
                continue
            try:
                t = f.read_text(encoding="latin-1")
            except OSError:
                continue
            for m in rx.finditer(t):
                n = m.group(1)
                if n in names:
                    pn = [pname(p) for p in m.group(2).split(",")]
                    old = out.get(n)
                    if old is None or sum(x is not None for x in pn) > sum(x is not None for x in old):
                        out[n] = pn
    return out


# ---------------------------------------------------------------------------------------------- enumerators (peers and candidates)
_EXPR_OK = re.compile(r"^[0-9a-fA-FxXuUlL_\s()|&^~<>+\-*]*$")


def eval_const(expr, env):
    """Integer value of a constant expression of literals and known names (`1 << 3`, `A | B`, `(0x10 + FOO)`), else None."""
    e = re.sub(r"/\*.*?\*/|//.*", "", expr).strip()
    e = re.sub(r"\(\s*(?:s|u)(?:8|16|32|64)\s*\)", "", e)       # (u32) casts
    e = re.sub(r"\b([A-Za-z_]\w*)\b", lambda m: str(env[m.group(1)]) if m.group(1) in env and not m.group(1)[0].isdigit() else m.group(0), e)
    e = re.sub(r"\b(0[xX][0-9a-fA-F]+|\d+)[uUlL]+\b", r"\1", e)
    if not e or not _EXPR_OK.match(e) or re.search(r"[A-Za-z_]", re.sub(r"0[xX][0-9a-fA-F]+", "", e)):
        return None
    try:
        v = eval(e, {"__builtins__": {}}, {})        # only digits, operators and parentheses reach here (checked above)
    except Exception:
        return None
    return v if isinstance(v, int) else None


#: words of a key or enum name that say nothing about WHICH enum it is
GENERIC_WORDS = frozenset(("id", "ids", "idx", "index", "num", "no", "val", "value", "a", "s"))


class EnumIndex:
    """Every enumerator and `#define NAME <integer expression>` of include/ and src/ (non-vendor): name -> (value, group, file, line).

    A group is the enum's tag (`BtlActionFlag`) or, for macros, the name up to its last `_` (`BTLACTION_FLAG_`)."""

    ENUM = re.compile(r"\benum\s*(\w+)?\s*\{([^{}]*)\}\s*(\w+)?")
    DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)[ \t]+(.+)$", re.M)

    def __init__(self, root=None):
        self.names = {}
        self.groups = collections.defaultdict(dict)       # group -> {name: value}
        self.group_file = {}
        env = {}
        files = []
        for base in ("include", "src"):
            for f in sorted(((root or REPO) / base).rglob("*")):
                rel = f.relative_to(root or REPO).as_posix()
                if f.suffix in (".h", ".c") and not R.is_vendor_src(rel) and not R.is_vendor_inc(rel):
                    files.append((rel, f))
        texts = []
        for rel, f in files:
            try:
                texts.append((rel, f.read_text(encoding="latin-1")))
            except OSError:
                pass
        for _round in range(2):                            # a second pass resolves constants defined from later ones
            for rel, t in texts:
                t = re.sub(r"/\*.*?\*/|//[^\r\n]*", lambda m: re.sub(r"[^\n]", " ", m.group(0)), t, flags=re.S)
                t = re.sub(r"\\\r?\n", " ", t)
                for m in self.ENUM.finditer(t):
                    tag = m.group(1) or m.group(3) or "(anonymous enum in %s)" % rel
                    nxt = 0
                    line = t.count("\n", 0, m.start()) + 1
                    for item in m.group(2).split(","):
                        item = item.strip()
                        if not item:
                            continue
                        if "=" in item:
                            nm, ex = [x.strip() for x in item.split("=", 1)]
                            v = eval_const(ex, env)
                            if v is None:
                                nxt = None
                                continue
                            nxt = v
                        else:
                            nm, v = item, nxt
                            if v is None:
                                continue
                        if not re.fullmatch(r"[A-Za-z_]\w*", nm):
                            continue
                        env[nm] = v
                        self.names[nm] = (v, tag, rel, line)
                        self.groups[tag][nm] = v
                        self.group_file.setdefault(tag, rel)
                        nxt = v + 1
                for m in self.DEFINE.finditer(t):
                    nm, ex = m.group(1), m.group(2)
                    if "(" in nm or nm in env and nm in self.names and self.names[nm][1].endswith("_"):
                        continue
                    v = eval_const(ex, env)
                    if v is None:
                        continue
                    grp = nm.rsplit("_", 1)[0] + "_" if "_" in nm else nm
                    env[nm] = v
                    self.names[nm] = (v, grp, rel, t.count("\n", 0, m.start()) + 1)
                    self.groups[grp][nm] = v
                    self.group_file.setdefault(grp, rel)
                    if nm.count("_") >= 2:                  # also the family by its first word (`FLG_`): a flag id table spans sub-prefixes
                        top = nm.split("_", 1)[0] + "_"
                        self.groups[top][nm] = v
                        self.group_file.setdefault(top, rel)

    def candidates(self, values, key_words, flag=False, limit=4):
        """[(group, covered values, total constants, file)]: the enums / macro groups that name the key's `values`, best first.

        Ranked by relevance = the fraction of the key's values it names + 0.25 per word it shares with the key (stem-folded: `flags` ~ `Flag`,
        at most 3), anonymous enums last, then by size. A group qualifies when
        it has the right shape (power-of-two bits for a flag word, dense values for an id) and shares a word and names one value, or names >= 3 values most of the key's values and is not much bigger than the key's own
        value set (a 73-constant enum that happens to contain 1, 8 and 0x10 proves nothing); anonymous enums rank last."""
        vals = set(values)
        scored = []
        for grp, members in self.groups.items():
            by_val = {}
            for nm, v in members.items():
                by_val.setdefault(v, nm)
            cov = vals & set(by_val)
            if not cov:
                continue
            pow2 = sum(1 for v in by_val if v > 0 and v & (v - 1) == 0) / float(len(by_val))
            if (flag and pow2 < 0.6) or (not flag and pow2 >= 0.8 and len(by_val) >= 3):
                continue                      # a flag word is named by bit groups, an id / state by dense value groups
            words = {w.rstrip("s") for w in re.findall(r"[a-z]+", re.sub(r"([a-z0-9])([A-Z])", r"\1 \2", grp).lower().replace("_", " "))}
            stems = {w.rstrip("s") for w in key_words} - GENERIC_WORDS
            # a key word is shared when a group word is it or contains it (`btl` / `unit` / `flag` in the macro prefix BTLUNIT_FLAG3_)
            share = len({s for s in stems if len(s) >= 3 and any(s in gw for gw in words)} | (words & stems))
            big = [v for v in cov if abs(v) > 3]
            strong = (len(cov) >= 3 and len(cov) * 10 >= len(vals) * 6 and len(members) <= 3 * len(vals) + 8 and big
                      and max(abs(v) for v in vals) > 0x40)       # small values (a chance, a count) fit every small enum by accident
            if not ((share and (big or len(vals) == 1 or len(cov) >= 2)) or strong):
                continue
            relevance = len(cov) / float(len(vals)) + 0.25 * min(share, 3)      # the share of the key's values named, then the words it shares
            scored.append((grp.startswith("(anonymous"), -relevance, len(members), grp, sorted(cov), self.group_file.get(grp, "")))
        scored.sort()
        return [(g, cov, n, f) for _a, _r, n, g, cov, f in scored[:limit]]


def key_words(key, protos):
    owner, name = label_of(key, protos)
    out = set()
    for w in (owner, name):
        out |= set(re.findall(r"[a-z]+", re.sub(r"([a-z0-9])([A-Z])", r"\1 \2", w).lower().replace("_", " ")))
    return {w for w in out if len(w) > 1}


def peers_at(kr, enum_index):
    """{constant name: (sites, value)} of the named sites of the key: the identifier written at each census `named` record."""
    out = collections.Counter()
    for rel, line, col, ctx, how in kr["named"]:
        lines = source_lines(rel)
        text = lines[line - 1] if 0 < line <= len(lines) else ""
        m = re.match(r"[A-Za-z_]\w*", text[col - 1:]) if col >= 1 else None
        names = [m.group(0)] if m and m.group(0) in enum_index.names else re.findall(r"\b[A-Z][A-Z0-9_]{2,}\b", text)
        for nm in names:
            if nm in enum_index.names:
                out[nm] += 1
                break
    return {nm: (n, enum_index.names[nm][0]) for nm, n in out.items()}


# ---------------------------------------------------------------------------------------------- the field and the callee
def field_decl(kr, raw):
    """(file, line, text, comment) of the struct member a F: key names (first declaration in sorted order), else None."""
    if kr["kind"] != "F":
        return None
    owner, field = MO.split_field_key(kr["key"])
    owner, field = MO.named_owner(owner), field.rstrip("[]")
    for rel, line, col, o, n, size in sorted(raw.get("field", ())):
        if o == owner and n == field:
            lines = source_lines(rel)
            text = lines[line - 1].strip() if 0 < line <= len(lines) else ""
            above, i = [], line - 1
            while i >= 1 and len(above) < 4 and lines[i - 1].strip().startswith(("//", "/*", "*")):
                above.insert(0, lines[i - 1].strip())
                i -= 1
            return rel, line, text, " ".join(above)
    return None


def callers_of(fn_names, fidx, limit=6):
    """{function: [(caller, file)]} : who calls each named function (a textual `name(` scan of src/, comments skipped)."""
    want = set(fn_names)
    out = {n: collections.Counter() for n in want}
    if not want:
        return out
    rx = re.compile(r"(?<![\w.>])(%s)\s*\(" % "|".join(map(re.escape, sorted(want))))
    for f in sorted((REPO / "src").rglob("*.c")):
        rel = f.relative_to(REPO).as_posix()
        if R.is_vendor_src(rel):
            continue
        try:
            lines = f.read_text(encoding="latin-1").splitlines()
        except OSError:
            continue
        for i, ln in enumerate(lines, 1):
            if ln.lstrip().startswith(("//", "*", "/*")):
                continue
            for m in rx.finditer(ln):
                caller = fidx.at(rel, i)
                if caller != m.group(1):
                    out[m.group(1)][caller or "(file scope)"] += 1
    return {n: c.most_common(limit) for n, c in out.items()}


# ---------------------------------------------------------------------------------------------- the dossier
def fmt_val(v, kr):
    if v < 0:
        return "%d" % v
    if kr["class"].startswith("flag-mask") or v >= 0x10:
        return "0x%x" % v
    return str(v)


def pascal(s):
    return "".join(w[:1].upper() + w[1:] for w in re.split(r"[^A-Za-z0-9]+", s) if w)


def bits_of(v):
    """The flag bits a mask literal tests or clears: the set bits of v, or of ~v for a complement mask (`& 0xfffeffff`, a u16 `& 0xfff7`)."""
    w = v & 0xffffffff
    for width in (16, 32):
        if w < (1 << width) and bin(w).count("1") >= width - 4 and w >= (1 << (width - 1)):
            return [b for b in range(width) if not w >> b & 1]
    return [b for b in range(32) if w >> b & 1]


def dossier(kr, raw, fidx, enum_index, protos, nsites=2, max_sites=24, with_callers=False, max_rows=60):
    """The dossier of one key as a dict (render() writes the text, skeleton() the rows)."""
    owner, name = label_of(kr["key"], protos)
    peers = peers_at(kr, enum_index)
    kw = key_words(kr["key"], protos)
    flag = kr["class"].startswith("flag-mask") or kr["ctxs"].get("mask", 0) * 2 >= kr["n"]
    cands = enum_index.candidates([v for v, _c in kr["vals"]], kw, flag)
    peer_by_val = {}
    for nm, (n, v) in peers.items():
        peer_by_val.setdefault(v, []).append(nm)
    hist = []
    for v, n in kr["vals"]:
        ss = [s for s in kr["sites"] if s[4] == v]
        hist.append({"value": v, "sites": n, "ctxs": dict(collections.Counter(s[3] for s in ss)),
                     "files": collections.Counter(s[0] for s in ss).most_common(3), "named_by": sorted(peer_by_val.get(v, []))})
    encl = collections.Counter(fidx.at(s[0], s[1]) or "(file scope)" for s in kr["sites"])
    # sample sites: nsites per value, most frequent values first, capped
    samples, taken = [], 0
    for h in hist:
        if taken >= max_sites:
            break
        ss = [s for s in kr["sites"] if s[4] == h["value"]]
        pick = []
        seen_fn = set()
        for s in ss:                      # spread over functions first
            fn = fidx.at(s[0], s[1])
            if fn not in seen_fn:
                pick.append(s)
                seen_fn.add(fn)
            if len(pick) >= nsites:
                break
        for s in pick:
            samples.append({"value": h["value"], "file": s[0], "line": s[1], "ctx": s[3], "function": fidx.at(s[0], s[1]), "context": context(s[0], s[1])})
            taken += 1
    d = {"key": kr["key"], "owner": owner, "name": name, "class": kr["class"], "treatment": kr["treatment"], "tier": kr["tier"], "group": kr["group"],
         "unit": kr["unit"], "sites": kr["n"], "nvalues": kr["nvals"], "ctxs": kr["ctxs"], "files": kr["files"].most_common(8), "nfiles": len(kr["files"]),
         "units": kr["units"],
         "histogram": hist, "peers": {nm: {"sites": n, "value": v, "group": enum_index.names[nm][1], "file": enum_index.names[nm][2]}
                                      for nm, (n, v) in sorted(peers.items(), key=lambda kv: kv[1][1])},
         "candidates": [{"group": g, "covered": cov, "constants": n, "file": f} for g, cov, n, f in cands],
         "field": field_decl(kr, raw), "enclosing": encl.most_common(12), "samples": samples}
    if kr["kind"] == "A":
        callee = kr["key"].split(":")[1]
        d["callee"] = {"name": callee, "defined": fidx.defs.get(callee), "params": protos.get(callee)}
    if with_callers:
        d["called_from"] = callers_of([f for f, _n in encl.most_common(4) if f != "(file scope)"], fidx)
    d["skeleton"] = skeleton(kr, d, max_rows)
    return d


def skeleton(kr, d, max_rows=60):
    """Rows of the r2-*-enums.tsv format: enum, key, constant, value, confidence, evidence, provisional_tag.
    `existing` rows: the value already has a name (rename the literal sites: a rule + `enum_sites.py --apply`); `todo` rows: the proposer names
    the constant (confidence high / medium / low once evidence is written; `enum_sites.py --check` skips `todo`)."""
    key = kr["key"]
    enum = d["candidates"][0]["group"] if d["candidates"] else "NEW:" + pascal(d["owner"]) + pascal(d["name"])
    by_value = {}
    for nm, p in sorted(d["peers"].items()):
        by_value.setdefault(p["value"], nm)
    group_of = {nm: p["group"] for nm, p in d["peers"].items()}
    rows = []

    def where(h):
        first = next(((s["file"], s["line"]) for s in d["samples"] if s["value"] == h["value"]), None)
        return "%d site(s)%s" % (h["sites"], ", first %s:%d" % first if first else "")

    flag = kr["class"].startswith("flag-mask") or kr["ctxs"].get("mask", 0) * 2 >= kr["n"]
    if flag:
        count = collections.Counter()
        alone = collections.Counter()
        for h in d["histogram"]:
            bs = bits_of(h["value"])
            for b in bs:
                count[b] += h["sites"]
            if len(bs) == 1:
                alone[bs[0]] += h["sites"]
        for b in sorted(count):
            v = 1 << b
            nm = by_value.get(v)
            ev = "bit %d: %d site(s) test or change it (%d alone, %d in a combination or complement)" % (b, count[b], alone[b], count[b] - alone[b])
            if nm:
                rows.append((group_of.get(nm, enum), "%s bit %d" % (key, b), nm, "0x%x" % v, "existing", "already named %s: %s" % (nm, ev), ""))
            else:
                rows.append((enum, "%s bit %d" % (key, b), "TODO_0x%x" % v, "0x%x" % v, "todo", ev, ""))
        return rows
    for h in d["histogram"][:max_rows]:
        v = h["value"]
        nm = (h["named_by"] or [None])[0]
        if nm:
            rows.append((group_of.get(nm, enum), key, nm, fmt_val(v, kr), "existing", "already named %s at other sites; %s" % (nm, where(h)), ""))
        else:
            rows.append((enum, key, "TODO_" + fmt_val(v, kr).replace("-", "M"), fmt_val(v, kr), "todo", where(h), ""))
    if len(d["histogram"]) > max_rows:
        rows.append(("#", key, "", "", "", "%d more value(s) of %d left out (--max-rows)" % (len(d["histogram"]) - max_rows, len(d["histogram"])), ""))
    return rows


def rule_draft(kr, d, family=None):
    """Draft `family` and `rule` records for config/enum_rules.txt (tools/enum_sites.py). The selector, receiver, file and function guards
    come from the key's actual sites; the family, the evidence and the constants stay TODO for the proposer (the check refuses a TODO)."""
    key, owner, name = kr["key"], d["owner"], d["name"]
    fam = family or re.sub(r"[^a-z0-9]", "", (owner + name).lower())[:24] or "newfamily"
    files = sorted({s[0] for s in kr["sites"]})
    fns = sorted({f for f, _n in d["enclosing"] if f != "(file scope)"})
    guard = []
    if kr["kind"] != "A" and len(files) <= 6:
        guard.append("  files: ^(?:%s)$" % "|".join(re.escape(f) for f in files) if len(files) > 1 else "  files: ^%s$" % re.escape(files[0]))
    if kr["kind"] != "A" and (kr["kind"] == "L" or (len(fns) <= 4 and len(files) == 1)):
        if fns:
            guard.append("  func: %s" % "|".join(fns))
    recvs = set()
    if kr["kind"] == "F":
        field = name.rstrip("[]")
        for s in kr["sites"]:
            lines = source_lines(s[0])
            text = lines[s[1] - 1] if 0 < s[1] <= len(lines) else ""
            for m in re.finditer(r"((?:\w+(?:\[[^\]]*\])?(?:->|\.))*)%s\b" % re.escape(field), text):
                chain = m.group(1)
                last = re.search(r"(\w+)(?:\[[^\]]*\])?(->|\.)$", chain)
                recvs.add((last.group(1), last.group(2)) if last else None)
    recv = ""
    if recvs and None not in recvs:
        seps = {sep for _n, sep in recvs}
        recv = "  recv: (?:%s)%s$" % ("|".join(sorted(re.escape(n) for n, _s in recvs)), "->" if seps == {"->"} else "(->|\\.)")
    evidence = "  evidence: TODO what the retail code, its callers or its strings show for %s (the proposal row's evidence)" % key
    fam_rec = ["family %s" % fam, "  enum: include/TODO/%sIds.h %s" % (pascal(owner), d["candidates"][0]["group"] if d["candidates"] else pascal(owner) + pascal(name)),
               "  include: TODO/%sIds.h" % pascal(owner)]
    if d["candidates"] and d["candidates"][0]["file"].startswith("include/"):
        c = d["candidates"][0]
        # an enum tag, or a macro group (its name ends with `_`: `defines:` takes the prefix)
        fam_rec = ["family %s" % fam, "  %s: %s %s" % ("defines" if c["group"].endswith("_") else "enum", c["file"], c["group"]),
                   "  include: %s" % c["file"][len("include/"):]]
    if kr["class"].startswith("flag-mask") or kr["ctxs"].get("mask", 0) * 2 >= kr["n"]:
        fam_rec.append("  compose: yes")
    elif any(h["value"] == 0 for h in d["histogram"]) or kr["class"] in ("state-enum", "switch-other"):
        fam_rec.append("  zero_ok: yes")
    recs = []

    def rec(suffix, kind, selector):
        recs.append(["rule %s-%s" % (fam, suffix), "  kind: %s" % kind, "  family: %s" % fam] + selector + ([recv] if recv and kind != "call" else []) + guard + [evidence])

    if kr["kind"] == "A":
        callee, pos = key.split(":")[1], key.split(":")[2]
        rec("call", "call", ["  calls: %s:%s" % (callee, pos)])
    elif kr["kind"] == "F":
        field = name.rstrip("[]")
        if kr["ctxs"].get("mask", 0):
            rec("bits", "flagbits", ["  member: %s" % field])
        if kr["ctxs"].get("case", 0) or kr["ctxs"].get("cmp", 0):
            rec("cmp", "cmp", ["  names: %s" % field])
            rec("assign", "assign", ["  names: %s" % field])
        if kr["ctxs"].get("ord", 0):
            rec("bound", "bound", ["  names: %s" % field])
    elif kr["kind"] == "L":
        rec("cmp", "cmp", ["  names: %s" % name])
    elif kr["kind"] == "G":
        rec("cmp", "cmp", ["  names: %s" % owner.rstrip("[]")])
    elif kr["kind"] == "C":
        rec("getcmp", "getcmp", ["  getters: %s" % owner])
    return "\n".join(fam_rec) + "\n" + "\n".join("\n".join(r) for r in recs)


def render(d, rule=None):
    out = []
    w = out.append
    w("== %s ==" % d["key"])
    w("class %s, tier %s (%s) | %s | unit %s | %d site(s) in %d file(s) of %d unit(s), %d distinct value(s) | contexts %s" % (
        d["class"], d["tier"], d["group"], d["treatment"], d["unit"], d["sites"], d["nfiles"], d["units"],
        d["nvalues"], ", ".join("%s:%d" % kv for kv in sorted(d["ctxs"].items(), key=lambda kv: -kv[1]))))
    if d.get("accepted"):
        w("ACCEPTED as numeric (config/magic_accepted.txt): %s [%s]" % tuple(d["accepted"]))
    if d["field"]:
        rel, line, text, comment = d["field"]
        w("field: %s:%d `%s`%s" % (rel, line, text, ("  above it: " + comment) if comment else ("" if "//" in text or "/*" in text else "  (no comment)")))
    if d.get("callee"):
        c = d["callee"]
        w("callee: %s%s params (%s)" % (c["name"], " defined %s:%d" % c["defined"][:2] if c["defined"] else " (not defined in first-party code)",
                                       ", ".join(p or "?" for p in (c["params"] or ["?"]))))
    w("values (histogram):")
    for h in d["histogram"][:40]:
        w("  %-12s x%-4d %-22s %s%s" % (("0x%x" % h["value"]) if h["value"] >= 0x10 else h["value"], h["sites"],
                                     ",".join("%s:%d" % kv for kv in h["ctxs"].items()), ", ".join("%s:%d" % f for f in h["files"][:2]),
                                     ("   named elsewhere as " + ", ".join(h["named_by"])) if h["named_by"] else ""))
    if len(d["histogram"]) > 40:
        w("  ... %d more value(s)" % (len(d["histogram"]) - 40))
    if d["peers"]:
        w("peers (names already written at this key): " + ", ".join("%s=%s x%d (%s)" % (nm, hex(p["value"]), p["sites"], p["group"]) for nm, p in list(d["peers"].items())[:14]))
    else:
        w("peers: none (no site of this key uses a name yet)")
    if d["candidates"]:
        w("candidate enums / macro groups by value coverage: " + "; ".join("%s (%d of %d value(s) named, %d constants, %s)" % (
            c["group"], len(c["covered"]), d["nvalues"], c["constants"], c["file"]) for c in d["candidates"]))
    w("functions at the sites: " + ", ".join("%s x%d" % kv for kv in d["enclosing"]))
    for fn, cs in (d.get("called_from") or {}).items():
        w("  %s is called from: %s" % (fn, ", ".join("%s x%d" % kv for kv in cs) or "(nowhere in first-party C)"))
    w("sites (+-3 lines):")
    for s in d["samples"]:
        w("  -- %s:%d in %s (%s, value %s)" % (s["file"], s["line"], s["function"] or "?", s["ctx"], hex(s["value"]) if s["value"] >= 0x10 else s["value"]))
        for n, text in s["context"]:
            w("  %s%5d  %s" % (">" if n == s["line"] else " ", n, text.rstrip()[:150]))
    w("proposal skeleton (r2-*-enums.tsv rows: enum, key, constant, value, confidence, evidence, provisional_tag):")
    for r in d["skeleton"]:
        w("  # %s: %s" % (r[1], r[5]) if r[0] == "#" else "  " + "\t".join(r))
    if rule:
        w("draft config/enum_rules.txt records (TODO fields must be filled by the proposer; enum_sites.py --check refuses TODO evidence):")
        w(rule)
    return "\n".join(out) + "\n"


# ---------------------------------------------------------------------------------------------- cli
def select(keys, args):
    out = []
    for kr in keys:
        if args.tier and kr["tier"] != args.tier:
            continue
        if args.cls and kr["class"] != args.cls:
            continue
        if args.group and kr["group"] != args.group:
            continue
        if args.unit and args.unit not in kr["unit"]:
            continue
        if args.family and not re.fullmatch(".*".join(re.escape(x) for x in args.family.split("*")), key_family(kr["key"])):
            continue
        if args.min_sites and kr["n"] < args.min_sites:
            continue
        out.append(kr)
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("keys", nargs="*", metavar="KEY", help="census keys (F:Struct.field, A:callee:N, L:function:local, G:name, C:callee; * globs)")
    ap.add_argument("--list", action="store_true", help="one line per selected key instead of a dossier")
    ap.add_argument("--classes", action="store_true", help="print the class / tier table and exit")
    ap.add_argument("--tier", choices=("A", "B", "C"))
    ap.add_argument("--class", dest="cls", metavar="CLASS", help="a class of --classes")
    ap.add_argument("--group", choices=("battle", "field", "engine", "uicalpers"))
    ap.add_argument("--unit", metavar="TEXT", help="keys whose main unit path contains TEXT")
    ap.add_argument("--family", metavar="NAME", help="every key of one struct / callee / function (`*` globs)")
    ap.add_argument("--min-sites", type=int, default=0)
    ap.add_argument("--top", type=int, default=0, help="only the N biggest keys")
    ap.add_argument("--sites", type=int, default=2, help="sample sites per value (default 2)")
    ap.add_argument("--max-sites", type=int, default=24, help="sample sites per key (default 24)")
    ap.add_argument("--max-rows", type=int, default=60, help="skeleton rows per key (default 60, a flag word has one row per bit)")
    ap.add_argument("--callers", action="store_true", help="also who calls the functions the sites sit in")
    ap.add_argument("--skeleton", metavar="TSV", help="write the proposal rows of the selected keys (r2-*-enums.tsv format)")
    ap.add_argument("--rule", action="store_true", help="print the draft config/enum_rules.txt records of each dossier")
    ap.add_argument("--json", metavar="FILE", help="write the dossiers as JSON")
    ap.add_argument("--accept-lines", metavar="REASON", help="with --list: print `KEY | REASON | reviewer` lines for config/magic_accepted.txt")
    ap.add_argument("--reviewer", default="owner", help="reviewer of --accept-lines (default owner)")
    ap.add_argument("--raw", metavar="FILE", help="a `tools/readability.py --raw` file (default build/readability_raw.json, made when absent)")
    ap.add_argument("--refresh", action="store_true", help="run the census again and rewrite the build/ cache")
    ap.add_argument("--allow-stale", action="store_true", help="read a --raw census whose stamp is not this tree's (a warning is printed)")
    ap.add_argument("--no-cache-write", action="store_true", help="never write build/readability_raw.json (a read-only tree): a missing or stale cache is made in memory")
    ap.add_argument("-j", "--jobs", type=int, default=4)
    args = ap.parse_args(argv)
    try:
        sys.stdout.reconfigure(errors="replace")
    except AttributeError:
        pass
    if args.classes:
        print("%-26s tier  what to do" % "class")
        for c, (t, what) in CLASS_TABLE.items():
            print("%-26s %-4s  %s" % (c, ("A/B*" if t == "B" else t), what))
        print("(* B classes are tier A in gameplay units: %s)" % GAMEPATH.pattern)
        return 0
    raw, _units = load_census(args.raw, args.jobs, args.refresh, args.allow_stale, not args.no_cache_write)
    keys0 = [k for k in {s[3] for s in raw["magic"]}]
    callees = {k.split(":")[1] for k in keys0 if k.startswith("A:")}
    protos = prototypes(callees)
    keys = build_keys(raw, protos=protos)
    accepted, _problems = R.read_magic_accepted()
    if args.keys:
        want = []
        for pat in args.keys:
            hit = [k for k in keys if k["key"] == pat or ("*" in pat and re.fullmatch(".*".join(re.escape(x) for x in pat.split("*")), k["key"]))]
            if not hit:
                print("magic_dossier: no key `%s` with >= %d literal sites in the census" % (pat, MIN_SITES), file=sys.stderr)
            want += [k for k in hit if k not in want]
        keys = want
    keys = select(keys, args)
    if args.top:
        keys = keys[:args.top]
    if args.list:
        if args.accept_lines:
            for kr in keys:
                if not R.accepted_match(kr["key"], accepted):
                    print("%s | %s | %s" % (kr["key"], args.accept_lines, args.reviewer))
            return 0
        print("%-52s %6s %5s %-9s %-26s %-4s %-9s %s" % ("key", "sites", "vals", "ctx", "class", "tier", "group", "unit / flags"))
        for kr in keys:
            ctx = max(kr["ctxs"], key=kr["ctxs"].get)
            flags = ("peer " if kr["named"] or kr["enum"] else "") + ("ACCEPTED" if R.accepted_match(kr["key"], accepted) else "")
            print("%-52s %6d %5d %-9s %-26s %-4s %-9s %s %s" % (kr["key"][:52], kr["n"], kr["nvals"], ctx, kr["class"], kr["tier"], kr["group"], kr["unit"], flags))
        print("%d key(s), %d site(s)" % (len(keys), sum(k["n"] for k in keys)))
        return 0
    if not (args.keys or args.family):
        ap.error("name a KEY or --family, or use --list / --classes")
    fidx = FnIndex(raw)
    enums = EnumIndex()
    out_rows, dossiers = [], []
    for kr in keys:
        d = dossier(kr, raw, fidx, enums, protos, args.sites, args.max_sites, args.callers, args.max_rows)
        acc = R.accepted_match(kr["key"], accepted)
        d["accepted"] = list(accepted[acc]) if acc else None
        dossiers.append(d)
        out_rows += d["skeleton"]
        print(render(d, rule_draft(kr, d) if args.rule else None))
    if not keys:
        return 1
    if args.skeleton:
        with open(args.skeleton, "w", encoding="utf-8", newline="") as f:
            f.write("# magic_dossier skeleton: %d key(s). Columns: enum, key, constant, value, confidence, evidence, provisional_tag\n" % len(keys))
            f.write("# confidence `todo`: write the constant and the evidence (two independent kinds for HIGH); `existing`: the value is already named\n")
            for r in out_rows:
                f.write(("# %s: %s\n" % (r[1], r[5]) if r[0] == "#" else "\t".join(r) + "\n"))
        print("magic_dossier: wrote %d row(s) to %s" % (len(out_rows), args.skeleton))
    if args.json:
        Path(args.json).write_text(json.dumps(dossiers, indent=1, default=lambda o: o if not isinstance(o, collections.Counter) else dict(o)), encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
