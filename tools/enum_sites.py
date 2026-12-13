#!/usr/bin/env python3
"""Replace the game-id literals of src/**/*.c by the enumerators of include/GameIds and the UNIT_BADSTATUS_/AFFINITY_ macros.

The tool is rule based; every rule is a *site class* with the evidence for it (RULES below, one entry per class). A class
is one of
  call     a literal passed as argument N of a function whose parameter is that kind of id (the prototype says so);
  cmp      `x == 0x..` / `x != 0x..` / `case 0x..:` of a switch over x, where x is a variable or member of that kind;
  bound    a relational compare of such an x with the end of the id space (0x1d0 / 0x270 -> SKILL_ACTIVE_COUNT / SKILL_COUNT);
  mask     a bit mask literal handed to a status/affinity function or tested against a status/affinity word.
The replacement is by value (same int constant), so the object code cannot change; the tool refuses a literal whose value
has no real name (placeholder rows such as SKILL_008 stay numbers) and anything that is not a plain unsigned literal.

    python tools/enum_sites.py                 # inventory: count per rule and per file
    python tools/enum_sites.py --list RULE     # every site of one rule
    python tools/enum_sites.py --apply [RULE ...] [--files a.c b.c]   # rewrite (line endings kept), add the #include
    python tools/enum_sites.py --json out.json # machine-readable inventory
    python tools/enum_sites.py --rules         # the rule table (markdown), Python rules and config/enum_rules.txt
    python tools/enum_sites.py --check [--rows reviewed.tsv ...] [--raw census_raw.json]
                                               # the rule file is well formed; every reviewed row (r2-*-enums.tsv format) has a constant in a
                                               # family, a rule, and no literal left to rewrite (exit 1 otherwise)
    python tools/enum_sites.py --export-rules FILE   # every rule in the config/enum_rules.txt format
    python tools/enum_sites.py --rule-file draft.txt --list RULE   # try drafted records (same format) before they go into config/enum_rules.txt

Rules are Python calls (RULES below) AND records of config/enum_rules.txt, which needs no Python edit: a reviewed proposal row becomes a
`family` (the enum or macro group) and a `rule` (selector, receiver / file / function guard, evidence) there; the format is described above
`RULE_FILE` and in docs/naming.md ("Naming the magic numbers"). `tools/magic_dossier.py KEY --rule` drafts the records for a key.
"""
import argparse
import collections
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

LIT = re.compile(r"^(0[xX][0-9a-fA-F]+|[0-9]+)[uU]?$")
PLACEHOLDER = re.compile(r"^[A-Z]+_(?:[0-9A-F]{2,3}|[0-9]{4})$")


# ------------------------------------------------------------------------------------------------ C text helpers
def read(p):
    with open(p, "rb") as f:
        return f.read().decode("latin-1")


def mask_text(t):
    """Blank the bodies of comments, strings and character literals (offsets and newlines kept)."""
    out = list(t)
    i, n = 0, len(t)
    while i < n:
        c = t[i]
        if c == "/" and i + 1 < n and t[i + 1] == "*":
            j = t.find("*/", i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if t[k] not in "\r\n":
                    out[k] = " "
            i = j
        elif c == "/" and i + 1 < n and t[i + 1] == "/":
            j = i
            while j < n and t[j] not in "\r\n":
                out[j] = " "
                j += 1
            i = j
        elif c in "\"'":
            q, j = c, i + 1
            while j < n and t[j] != q:
                if t[j] == "\\":
                    j += 1
                j += 1
            for k in range(i + 1, min(j, n)):
                if t[k] not in "\r\n":
                    out[k] = " "
            i = j + 1
        else:
            i += 1
    return "".join(out)


def split_args(m, start):
    depth, i, a, spans = 0, start, start, []
    n = len(m)
    while i < n:
        c = m[i]
        if c in "([{":
            depth += 1
        elif c in ")]}":
            if depth == 0:
                if i > a or spans:
                    spans.append((a, i))
                return spans, i
            depth -= 1
        elif c == "," and depth == 0:
            spans.append((a, i))
            a = i + 1
        i += 1
    return spans, n


SRC_ROOT = os.path.join(ROOT, "src")  # --src scans another copy of src/ (inventory of an older tree) with this tree's headers


def relp(path):
    """`src/...` path of a file under SRC_ROOT, else relative to the repository root."""
    if os.path.abspath(path).startswith(os.path.abspath(SRC_ROOT) + os.sep):
        return "src/" + os.path.relpath(path, SRC_ROOT).replace("\\", "/")
    return relp(path)


def c_files():
    for dp, dn, fn in os.walk(SRC_ROOT):
        dn.sort()
        for f in sorted(fn):
            if f.endswith(".c"):
                yield os.path.join(dp, f)


_PROTO = None


def proto_index():
    """{parameter name: {function: {argument index}}} over every prototype and definition at file scope of include/ and src/."""
    global _PROTO
    if _PROTO is not None:
        return _PROTO
    _PROTO = collections.defaultdict(lambda: collections.defaultdict(set))
    sig = re.compile(r"(?<![\w.>])([A-Za-z_]\w*)\s*\(")
    files = list(c_files())
    for dp, dn, fn in os.walk(os.path.join(ROOT, "include")):
        files += [os.path.join(dp, f) for f in fn if f.endswith(".h")]
    for p in files:
        if os.sep + "cri" + os.sep in p or os.sep + "rw" + os.sep in p or os.sep + "sce" + os.sep in p:
            continue
        t = read(p)
        m = mask_text(t)
        depth_at, d = [0] * (len(m) + 1), 0
        for k, ch in enumerate(m):
            if ch == "{":
                d += 1
            elif ch == "}":
                d -= 1
            depth_at[k] = d
        for mm in sig.finditer(m):
            if depth_at[mm.start()] != 0 or mm.group(1) in ("if", "while", "for", "switch", "return", "sizeof", "typedef", "defined"):
                continue
            spans, end = split_args(m, mm.end())
            tail = m[end + 1:end + 8].lstrip()
            if not tail or tail[0] not in ";{" or not spans:
                continue
            for k, (a, b) in enumerate(spans):
                pm = re.match(r"^(.*?)\b(\w+)(\s*\[.*\])?$", t[a:b].strip(), re.S)
                if pm and pm.group(1).strip() and "(" not in pm.group(1) and "*" not in pm.group(1):
                    _PROTO[pm.group(2)][mm.group(1)].add(k)
    return _PROTO


# ------------------------------------------------------------------------------------------------ id families
def parse_enum(header, tag):
    """{NAME: value} of `typedef enum tag { ... } tag;` (explicit values, implicit increments, `a | b`-free)."""
    src = mask_text(read(os.path.join(ROOT, header)))
    m = re.search(r"enum\s+%s\s*\{([^{}]*)\}" % tag, src, re.S) or \
        re.search(r"enum\s*(?:\w+)?\s*\{([^{}]*)\}\s*%s\s*;" % tag, src, re.S)
    out, nxt = collections.OrderedDict(), 0
    for item in m.group(1).split(","):
        item = item.strip()
        if not item:
            continue
        if "=" in item:
            name, val = [x.strip() for x in item.split("=", 1)]
            nxt = int(val, 0)
        else:
            name = item
        out[name] = nxt
        nxt += 1
    return out


def parse_defines(header, prefix):
    src = read(os.path.join(ROOT, header))
    out = collections.OrderedDict()
    for m in re.finditer(r"^#define\s+(%s\w*)\s+\(?(1\s*<<\s*\d+|0[xX][0-9a-fA-F]+|\d+)\)?" % prefix, src, re.M):
        v = m.group(2).replace(" ", "")
        out[m.group(1)] = (1 << int(v.split("<<")[1])) if "<<" in v else int(v, 0)
    for m in re.finditer(r"^#define\s+(%s\w*)\s+\(((?:%s\w*\s*\|?\s*)+)\)" % (prefix, prefix), src, re.M):
        out[m.group(1)] = sum(out[n.strip()] for n in m.group(2).split("|"))
    return out


class Family:
    def __init__(self, name, names, include, bounds=None, skip=(), zero_ok=False, compose=False, numeric_ids=False):
        self.name, self.include, self.zero_ok, self.compose = name, include, zero_ok, compose
        self.all_names = dict(names)    # every constant of the source, also the skipped ones (the --check row lookup)
        self.decl_only = False          # constants no site can carry (a command table, script ids): --check needs no rule for its rows
        self.by_value = {}
        for n, v in names.items():
            if n.endswith("_COUNT") or n in skip or (PLACEHOLDER.match(n) and not numeric_ids) or n.endswith("_UNK_29"):
                continue
            self.by_value.setdefault(v, n)
        self.bounds = bounds or {}

    def name_of(self, v):
        return self.by_value.get(v)


def load_families():
    f = {}
    f["skill"] = Family("skill", parse_enum("include/GameIds/skillIds.h", "SkillId"), "GameIds/skillIds.h",
                        bounds={0x1d0: "SKILL_ACTIVE_COUNT", 0x270: "SKILL_COUNT"})
    f["persona"] = Family("persona", parse_enum("include/GameIds/personaIds.h", "PersonaId"), "GameIds/personaIds.h",
                          bounds={0x100: "PERSONA_COUNT", 0xc0: "PERSONA_PARTY_FIRST", 0xdf: "PERSONA_PARTY_LAST"})
    f["char"] = Family("char", parse_enum("include/GameIds/charIds.h", "CharId"), "GameIds/charIds.h",
                       bounds={0x150: "CHAR_COUNT"})
    f["item"] = Family("item", parse_enum("include/GameIds/itemIds.h", "ItemId"), "GameIds/itemIds.h",
                       bounds={1000: "ARMOR_FIRST", 2000: "BOOTS_FIRST", 3000: "ACCESSORY_FIRST", 4000: "ITEM_FIRST",
                               5000: "KEYITEM_FIRST", 4224: "ITEM_END"})
    f["genus"] = Family("genus", parse_enum("include/Main/Battle/Data/datUnit.h", "UnitGenus"), "Main/Battle/Data/datUnit.h",
                        zero_ok=True, skip=("UNIT_GENUS_MAX",))
    f["aitactic"] = Family("aitactic", parse_enum("include/GameIds/aiTactic.h", "AiTactic"), "GameIds/aiTactic.h", skip=("AI_TACTIC_MAX",))
    f["equiptype"] = Family("equiptype", parse_enum("include/GameIds/equipTypes.h", "EquimentTypes"), "GameIds/equipTypes.h", zero_ok=True)
    f["weapontype"] = Family("weapontype", parse_enum("include/GameIds/equipTypes.h", "WeaponTypes"), "GameIds/equipTypes.h", zero_ok=True)
    f["caltime"] = Family("caltime", parse_enum("include/datCalendar.h", "CalendarTime"), "datCalendar.h", zero_ok=True)
    f["calmonth"] = Family("calmonth", parse_enum("include/datCalendar.h", "CalendarMonths"), "datCalendar.h",
                           skip=("CALENDAR_MONTH_MAX",))
    f["calday"] = Family("calday", parse_enum("include/datCalendar.h", "CalendarDays"), "datCalendar.h", zero_ok=True,
                         skip=("CALENDAR_DAY_MAX",))
    for fname, prefix in (("hitoutcome", "BTL_HIT_OUTCOME_"), ("hitkind", "BTL_HIT_KIND_")):
        f[fname] = Family(fname, parse_defines("include/GameIds/hitIds.h", prefix), "GameIds/hitIds.h")
    for fname, tag in (("skillcost", "BtlSkillCost"), ("skilltype", "BtlSkillType"), ("skillclass", "BtlSkillDamageClass"),
                       ("skilleffect", "BtlSkillEffect")):
        f[fname] = Family(fname, parse_enum("include/Battle/btlSkillData.h", tag), "Battle/btlSkillData.h", zero_ok=True)
    f["equipeffect"] = Family("equipeffect", parse_enum("include/GameIds/equipEffectIds.h", "EquipEffectId"),
                              "GameIds/equipEffectIds.h")
    f["elementmask"] = Family("elementmask", {"ELEMENT_MASK_PHYSICAL": 0x0e, "ELEMENT_MASK_NO_DAMAGE": 0xe0001,
                                              "ELEMENT_MASK_DAMAGE": 0x1fe, "ELEMENT_BIT(ELEMENT_ALMIGHTY)": 0x100},
                                 "GameIds/elementIds.h")
    flags = {k: v for k, v in parse_defines("include/g_flags.h", "FLG_").items() if k not in ("FLG_MAX", "FLG_ARR_SIZE")}
    f["flag"] = Family("flag", flags, "g_flags.h",   # the _BASE / _FIRST / _COUNT helpers alias a bank, they are not looked up by value
                       skip=tuple(k for k in flags if k.endswith(("_BASE", "_FIRST", "_COUNT"))))
    f["aicond"] = Family("aicond", parse_enum("include/GameIds/aiConditionIds.h", "BtlAiConditionId"),
                         "GameIds/aiConditionIds.h", skip=("BTLAI_COND_NONE",))
    f["aipick"] = Family("aipick", parse_enum("include/GameIds/aiPickIds.h", "BtlAiPickId"), "GameIds/aiPickIds.h",
                         zero_ok=True)
    f["btlcommand"] = Family("btlcommand", parse_enum("include/GameIds/btlCommandIds.h", "BtlCommandId"),
                             "GameIds/btlCommandIds.h", zero_ok=True)
    f["aiaction"] = Family("aiaction", parse_enum("include/GameIds/aiActionWords.h", "BtlAiActionWord"), "GameIds/aiActionWords.h")
    f["encount"] = Family("encount", parse_enum("include/GameIds/encountIds.h", "BtlEncountId"), "GameIds/encountIds.h")
    f["sociallink"] = Family("sociallink", {k: v for k, v in parse_enum("include/GameIds/socialLinkIds.h", "PlayerSocialLink").items()
                                            if k != "SOCIAL_LINK_NONE"}, "GameIds/socialLinkIds.h",
                             bounds={30: "SOCIAL_LINK_COUNT"}, zero_ok=True)
    f["fldmajor"] = Family("fldmajor", parse_enum("include/Kosaka/Field/k_majorIds.h", "FldMajorId"),
                           "Kosaka/Field/k_majorIds.h")
    for fname, tag in (("minor_school", "FldMinorIdSchool"), ("minor_dorm", "FldMinorIdDorm"),
                       ("minor_mall", "FldMinorIdPaulowniaMall"), ("minor_strip", "FldMinorIdStripMall"),
                       ("minor_dungeon", "FldMinorIdDungeon"), ("minor_godaigo", "FldMinorIdGodaigo"),
                       ("minor_block", "FldMinorIdBlock"), ("minor_abyss", "FldMinorIdAbyss")):
        f[fname] = Family(fname, parse_enum("include/Kosaka/Field/k_minorIds.h", tag), "Kosaka/Field/k_minorIds.h")
    f["pc"] = Family("pc", {k: v for k, v in parse_enum("include/pcId.h", "PcId").items() if k not in ("PC_NONE",)},
                     "pcId.h", bounds={11: "PC_MAX"})
    f["arcana"] = Family("arcana", parse_enum("include/GameIds/arcanaIds.h", "ArcanaId"), "GameIds/arcanaIds.h")
    f["actionstate"] = Family("actionstate", parse_enum("include/Battle/btlAction.h", "BtlActionState"),
                              "Battle/btlAction.h", zero_ok=True, skip=("BTLACTION_STATE_MAX",))
    f["btlstate"] = Family("btlstate", parse_enum("include/Battle/btlMain.h", "BtlState"), "Battle/btlMain.h", zero_ok=True)
    f["camstate"] = Family("camstate", parse_enum("include/Battle/btlCamera.h", "BtlCameraState"), "Battle/btlCamera.h",
                           zero_ok=True)
    f["element"] = Family("element", {k: v for k, v in parse_enum("include/GameIds/elementIds.h", "ElementId").items()
                                      if v >= 0 and not k.startswith("ELEMENT_AFF")}, "GameIds/elementIds.h",
                               bounds={0x13: "ELEMENT_COUNT"})
    SFL = "Main/Social/sfl_ids.h"
    f["sflcardtype"] = Family("sflcardtype", parse_enum("include/" + SFL, "SflCardType"), SFL, zero_ok=True)
    f["sflcardstate"] = Family("sflcardstate", parse_enum("include/" + SFL, "SflCardState"), SFL, zero_ok=True)
    f["sflpanelmode"] = Family("sflpanelmode", parse_enum("include/" + SFL, "SflPanelMode"), SFL, zero_ok=True)
    f["sflgroundmode"] = Family("sflgroundmode", parse_enum("include/" + SFL, "SflGroundMode"), SFL, zero_ok=True)
    f["comukind"] = Family("comukind", parse_enum("include/comuSasoiData.h", "ComuEventKind"), "comuSasoiData.h", zero_ok=True)
    f["comustate"] = Family("comustate", parse_enum("include/comuSasoiData.h", "ComuEventState"), "comuSasoiData.h", zero_ok=True)
    f["aigesstate"] = Family("aigesstate", parse_enum("include/datCalendar.h", "CalendarAigesState"), "datCalendar.h", zero_ok=True)
    f["calcond"] = Family("calcond", parse_enum("include/datCalendarCondition.h", "CalendarCondition"), "datCalendarCondition.h", zero_ok=True)
    f["moonphase"] = Family("moonphase", parse_enum("include/datCalendar.h", "MoonPhases"), "datCalendar.h",
                            bounds={15: "MOON_PHASE_WANING_GIBBOUS_1"})
    f["hpad"] = Family("hpad", {"HPAD_BTN_L2": 0x1, "HPAD_BTN_R2": 0x2, "HPAD_BTN_L1": 0x4, "HPAD_BTN_R1": 0x8, "HPAD_BTN_TRIANGLE": 0x10,
                                "HPAD_BTN_CIRCLE": 0x20, "HPAD_BTN_CROSS": 0x40, "HPAD_BTN_SQUARE": 0x80, "HPAD_BTN_SELECT": 0x100,
                                "HPAD_BTN_START": 0x800, "HPAD_BTN_UP": 0x1000, "HPAD_BTN_RIGHT": 0x2000, "HPAD_BTN_DOWN": 0x4000,
                                "HPAD_BTN_LEFT": 0x8000}, "h_pad.h")
    FCL = "Event/Fcl/fclCombineIds.h"
    f["fclmsg"] = Family("fclmsg", parse_enum("include/" + FCL, "FclCombineMessage"), FCL, zero_ok=True)
    f["fclspread"] = Family("fclspread", parse_enum("include/" + FCL, "FclCombineSpread"), FCL, zero_ok=True,
                            bounds={2: "FCL_SPREAD_CROSS", 5: "FCL_SPREAD_COUNT"})
    f["fclmenu"] = Family("fclmenu", parse_enum("include/" + FCL, "FclCombineMenuEntry"), FCL, zero_ok=True)
    f["fclfuse"] = Family("fclfuse", parse_enum("include/" + FCL, "FclCombineFuseResult"), FCL, zero_ok=True)
    f["fclnode"] = Family("fclnode", parse_enum("include/" + FCL, "FclCombineNodeKind"), FCL)
    f["fclpanel"] = Family("fclpanel", parse_enum("include/" + FCL, "FclPanelPhase"), FCL, zero_ok=True)
    f["fclnodephase"] = Family("fclnodephase", parse_enum("include/" + FCL, "FclPanelNodePhase"), FCL, zero_ok=True)
    f["fclspreadstate"] = Family("fclspreadstate", parse_enum("include/" + FCL, "FclCombineSpreadState"), FCL)
    f["fclstate"] = Family("fclstate", parse_enum("include/" + FCL, "FclCombineState"), FCL)
    for fname, prefix in (("fcllist", "FCL_LIST_"), ("fclconfirm", "FCL_CONFIRM_"), ("fclmain", "FCL_COMBINE_MAIN_"),
                          ("fclresult", "FCL_RESULT_"), ("fclsession", "FCL_SESSION_")):
        f[fname] = Family(fname, parse_defines("include/" + FCL, prefix), FCL)
    EVT, EVTM = "Event/mt_evtIds.h", "Event/mt_evtMenuIds.h"
    for fname, tag, hdr in (("evtnode", "EvtNodeKind", EVT), ("evtunitmode", "EvtUnitMode", EVT), ("evtcevent", "EvtCustomEventKind", EVT),
                            ("evtpool", "EvtPool", EVT), ("evtpm1", "EvtPm1Section", EVT), ("evtpm2", "EvtPm2Section", EVT),
                            ("evtpm3", "EvtPm3Section", EVT), ("evtpage", "EvtMenuPage", EVTM), ("evtfield", "EvtFieldKind", EVTM),
                            ("evtwindow", "EvtEditWindow", EVTM), ("evtoffsetpart", "EvtOffsetPart", EVTM)):
        f[fname] = Family(fname, parse_enum("include/" + hdr, tag), hdr, zero_ok=True)
    f["evtflag"] = Family("evtflag", parse_defines("include/" + EVT, "EVT_FLAG_"), EVT)
    f["evtpool"].bounds = {13: "EVT_POOL_COUNT"}
    KF = "Kosaka/Field/"
    for fname, tag, hdr in (("fldfloor", "FldDungeonFloorEffect", KF + "k_dungeon.h"), ("fldenemy", "FldEnemyKind", KF + "k_unit.h"),
                            ("fldencount", "FldEncountKind", KF + "k_encount.h"), ("fldphase", "FldScriptPhase", KF + "k_field.h"),
                            ("fldbtleff", "FldBattleEffect", KF + "k_field.h"), ("fldcamtype", "FldCameraType", KF + "k_fldCamera.h"),
                            ("fldevent", "FldEventType", KF + "k_event.h")):
        f[fname] = Family(fname, parse_enum("include/" + hdr, tag), hdr, zero_ok=True)
    f["fldmovepoint"] = Family("fldmovepoint", parse_enum("src/Kosaka/Field/k_fldFrame.c", "FldFrameMovePointKind"), None, zero_ok=True)  # defined in the unit
    f["fldmajorrange"] = Family("fldmajorrange", {}, "Kosaka/Field/k_majorIds.h",
                                bounds={21: "FLD_MAJOR_JOURNEY_BLOCK_FIRST", 28: "FLD_MAJOR_JOURNEY_BLOCK_LAST", 41: "FLD_MAJOR_ANSWER_BLOCK_FIRST",
                                        48: "FLD_MAJOR_ANSWER_BLOCK_LAST", 51: "FLD_MAJOR_BOSS_FIRST", 58: "FLD_MAJOR_BOSS_LAST",
                                        71: "FLD_MAJOR_ANSWER_BOSS_FIRST", 78: "FLD_MAJOR_ANSWER_BOSS_LAST"})
    YI = "Yajima/y_misc_internal.h"
    for fname, tag in (("fldpartyspread", "FldPartySpread"), ("fldpartycombat", "FldPartyCombat"), ("yfollowermode", "YFollowerMode"),
                       ("yreportproc", "YFollowerReportProc"), ("yaidkind", "YFollowerAidKind"), ("ydirection", "YFollowerDirection")):
        f[fname] = Family(fname, parse_enum("include/" + YI, tag), YI, zero_ok=True)
    f["adminiseq"] = Family("adminiseq", parse_enum("include/Main/admini.h", "AdminiSeqId"), "Main/admini.h", zero_ok=True, skip=("ADMINI_SEQ_INVALID",))
    f["mtsceneease"] = Family("mtsceneease", parse_enum("include/Scene/mt_scene.h", "MtSceneEaseMode"), "Scene/mt_scene.h", zero_ok=True,
                              bounds={6: "MT_SCENE_EASE_COUNT"})
    ITF, FRF = "itfMesIds.h", "frFontIds.h"
    f["itfwindow"] = Family("itfwindow", parse_enum("include/" + ITF, "ItfMesWindowType"), ITF, zero_ok=True)
    f["itfpnl"] = Family("itfpnl", parse_enum("include/" + ITF, "ItfPnlKind"), ITF, zero_ok=True, bounds={15: "ITF_PNL_COUNT"})
    f["itfmesflag"] = Family("itfmesflag", parse_defines("include/" + ITF, r"ITF_MES_(?!\w*MASK)"), ITF, compose=True)
    f["itfrowstate"] = Family("itfrowstate", parse_enum("include/" + ITF, "ItfMesRowState"), ITF, zero_ok=True)
    f["itfchoicestate"] = Family("itfchoicestate", parse_enum("include/" + ITF, "ItfMesChoiceState"), ITF, zero_ok=True)
    f["itfvar"] = Family("itfvar", parse_enum("include/" + ITF, "ItfMesVariableFormat"), ITF, zero_ok=True)
    f["itfclub"] = Family("itfclub", parse_enum("include/" + ITF, "ItfMesClubId"), ITF, zero_ok=True, bounds={7: "CLUB_COUNT"})
    f["frstate"] = Family("frstate", parse_defines("include/" + FRF, "FRFONT_STATE_"), FRF, compose=True)
    f["frglyph"] = Family("frglyph", parse_defines("include/" + FRF, "FRFONT_GLYPH_"), FRF, compose=True)
    f["freffect"] = Family("freffect", parse_enum("include/" + FRF, "FrFontEffect"), FRF, zero_ok=True)
    f["fralign"] = Family("fralign", parse_defines("include/" + FRF, "FRFONT_ALIGN_"), FRF, compose=True)
    f["frwait"] = Family("frwait", parse_enum("include/" + FRF, "FrFontWaitTag"), FRF)
    NMI = "nmCmdListIds.h"
    f["nmcmdflag"] = Family("nmcmdflag", parse_defines("include/" + NMI, r"NMCMD_(?:FLAG|REQUEST)_"), NMI)
    f["nmcmdstate"] = Family("nmcmdstate", parse_enum("include/" + NMI, "NmCmdListFadeState"), NMI, zero_ok=True)
    f["nmcmdupdate"] = Family("nmcmdupdate", parse_enum("include/" + NMI, "NmCmdListUpdateResult"), NMI, zero_ok=True)
    f["nmmeswin"] = Family("nmmeswin", parse_enum("include/nmMesWindow.h", "NmMesWindowState"), "nmMesWindow.h", zero_ok=True)
    f["mcmsg"] = Family("mcmsg", parse_enum("include/mc.h", "McMessageId"), "mc.h", zero_ok=True)
    f["mcop"] = Family("mcop", parse_enum("src/mc.c", "McOperation"), None, zero_ok=True)
    f["mcmsgkind"] = Family("mcmsgkind", parse_enum("src/mc.c", "McMessageKind"), None, zero_ok=True)
    f["mcwin"] = Family("mcwin", parse_defines("src/mc.c", "MC_WIN_"), None)
    f["oproot"] = Family("oproot", parse_enum("src/Main/OpEd/op_root.c", "OpRootMode"), None, zero_ok=True)
    f["opwait"] = Family("opwait", parse_defines("src/Main/OpEd/op_wait.c", "OPWAIT_"), None)
    f["opmenu"] = Family("opmenu", parse_defines("src/Main/OpEd/op_menu.c", "OPMENU_"), None)
    f["oplogo"] = Family("oplogo", parse_enum("src/Main/OpEd/op_logo.c", "OpLogoPhase"), None, zero_ok=True)
    f["edscrollcmd"] = Family("edscrollcmd", parse_enum("src/Main/OpEd/ed_scroll.c", "EdScrollCommand"), None, zero_ok=True)
    f["edscrollflag"] = Family("edscrollflag", parse_defines("src/Main/OpEd/ed_scroll.c", "EDSCROLL_FLAG_"), None)
    f["edsrmode"] = Family("edsrmode", parse_enum("src/Main/OpEd/ed_sr.c", "EdSrMode"), None, zero_ok=True)
    BRP = "Main/OpEd/op_fade_mid.h"
    f["brpstate"] = Family("brpstate", parse_enum("include/" + BRP, "BrpSeqState"), BRP, zero_ok=True)
    f["brpflag"] = Family("brpflag", parse_defines("include/" + BRP, "BRPSEQ_FLAG_"), BRP)
    f["brpreward"] = Family("brpreward", parse_enum("include/" + BRP, "BrpSeqReward"), BRP, zero_ok=True)
    f["personalearn"] = Family("personalearn", parse_enum("include/Main/Battle/Data/datPersonaTypes.h", "DatPersonaLearnType"),
                               "Main/Battle/Data/datPersonaTypes.h", zero_ok=True)
    f["campmenupage"] = Family("campmenupage", parse_enum("include/Camp/h_camp.h", "CampMenuPage"), None, zero_ok=True)  # included by h_camp.c itself
    f["campsystemrow"] = Family("campsystemrow", parse_enum("src/Camp/_h_camp_system.c", "CampSystemRow"), None, zero_ok=True)
    # Legacy configRow field rules cover CONFIRM only. The option rows have separate draw-local guards.
    f["campconfigrow"] = Family("campconfigrow", parse_enum("include/Camp/campIds.h", "CampConfigRow"), None,
                                skip=("CAMP_CONFIG_ROW_AUTO_ADVANCE", "CAMP_CONFIG_ROW_BATTLE_WHEEL_DIRECTION"))
    f["campfrcmd"] = Family("campfrcmd", parse_enum("src/Camp/_h_camp_fr_status.c", "CampFrStatusCommand"), None)
    f["dungeoncellopen"] = Family("dungeoncellopen", parse_defines("include/" + KF + "k_field.h", "DUNGEON_CELL_OPEN_"), KF + "k_field.h")
    f["dungeoncellpattern"] = Family("dungeoncellpattern", parse_defines("include/" + KF + "k_field.h", "DUNGEON_CELL_PATTERN_"), KF + "k_field.h")
    MCH = "Kernel/h_memcard.h"
    f["memres"] = Family("memres", parse_enum("include/" + MCH, "H_MemcardResult"), MCH, zero_ok=True)
    f["memio"] = Family("memio", parse_enum("include/" + MCH, "H_MemcardIoResult"), MCH)
    f["memsave"] = Family("memsave", parse_enum("include/" + MCH, "HMemcardSaveStep"), MCH, zero_ok=True)
    f["memfile"] = Family("memfile", parse_enum("include/" + MCH, "HMemcardFileKind"), MCH, zero_ok=True)
    f["memfree"] = Family("memfree", {}, MCH, bounds={78: "H_MEMCARD_REQUIRED_FREE_KB"})
    f["hsndbank"] = Family("hsndbank", parse_enum("include/hsndIds.h", "HsndBank"), "hsndIds.h", zero_ok=True)
    f["hsndchannel"] = Family("hsndchannel", parse_enum("include/hsndIds.h", "HsndChannelIndex"), "hsndIds.h", zero_ok=True)
    f["hsndslot"] = Family("hsndslot", parse_enum("include/hsndIds.h", "HsndBankSlotState"), "hsndIds.h", zero_ok=True)
    f["hsndstream"] = Family("hsndstream", parse_enum("include/hsndIds.h", "HsndStreamTaskState"), "hsndIds.h", zero_ok=True)
    f["hsndfile"] = Family("hsndfile", {"HSND_BANK_FROM_MEMORY_FILE_INDEX": 0x3e7}, "hsndIds.h")
    f["hsfdkind"] = Family("hsfdkind", parse_enum("include/h_sfd_async.h", "HSfdAsyncKind"), "h_sfd_async.h", zero_ok=True)
    f["hsfdstate"] = Family("hsfdstate", parse_enum("include/h_sfd_async.h", "HSfdAsyncState"), "h_sfd_async.h", zero_ok=True)
    f["hsfdid"] = Family("hsfdid", parse_enum("include/h_sfdply.h", "HSfdId"), "h_sfdply.h", zero_ok=True)
    KT = "Kernel/Kwln/kwlnTask.h"
    f["kwlnscope"] = Family("kwlnscope", parse_enum("include/" + KT, "KwlnTaskScope"), KT, zero_ok=True)
    f["kwlnprio"] = Family("kwlnprio", parse_defines("include/" + KT, "KWLN_PRIO_(?!GATE|DRAW_FIRST|DRAW_END|MAESTRO)"), KT)
    f["kwlnprioband"] = Family("kwlnprioband", {}, KT, bounds={0x816: "KWLN_PRIO_DRAW_FIRST", 0x1ce6: "KWLN_PRIO_DRAW_END", 0x833: "KWLN_PRIO_GATE_A_BEGIN",
                                                              0x103e: "KWLN_PRIO_GATE_A_END", 0x1064: "KWLN_PRIO_GATE_B_BEGIN", 0x1cda: "KWLN_PRIO_GATE_B_END"})
    f["kwlnflag"] = Family("kwlnflag", parse_defines("include/Kernel/Kwln/kwln.h", "KWLN_FLAG_"), "Kernel/Kwln/kwln.h", compose=True)
    f["hpadmode"] = Family("hpadmode", parse_enum("include/h_pad.h", "HPadMainMode"), "h_pad.h", zero_ok=True)
    f["gsreg"] = Family("gsreg", parse_enum("src/Kernel/h_malloc.c", "GsRegisterAddress"), None)
    f["dmatag"] = Family("dmatag", parse_enum("src/Kernel/h_malloc.c", "DmaTagId"), None)
    f["rtfs"] = Family("rtfs", parse_defines("include/h_cdvd.h", "RTFS_OPEN_"), "h_cdvd.h")
    MEI, MMH = "Graphics/Model/mdlEffectIds.h", "Graphics/Model/mdlManager.h"
    f["mdlefflayer"] = Family("mdlefflayer", parse_enum("include/" + MEI, "MdlEffectLayer"), MEI, zero_ok=True)
    f["mdleffkind"] = Family("mdleffkind", parse_enum("include/" + MEI, "MdlEffectPrimitiveKind"), MEI, zero_ok=True)
    f["mdleffslot"] = Family("mdleffslot", parse_enum("include/" + MEI, "MdlEffectPrimitiveSlot"), MEI, zero_ok=True)
    f["btleplkind"] = Family("btleplkind", parse_enum("include/" + MEI, "BtlEplKind"), MEI, zero_ok=True)
    f["btleplfade"] = Family("btleplfade", parse_enum("include/" + MEI, "BtlEplFadePhase"), MEI, zero_ok=True)
    f["tlpflag"] = Family("tlpflag", parse_defines("include/" + MEI, "TLP_FLAG_"), MEI)
    f["mdlefftex"] = Family("mdlefftex", parse_defines("include/" + MEI, "MDL_EFFECT_TEX_"), MEI)
    f["mdlflag"] = Family("mdlflag", parse_defines("include/" + MMH, "MDL_FLAG_"), MMH, compose=True)
    f["mdlanimflag"] = Family("mdlanimflag", parse_defines("include/" + MMH, "MDLANIM_FLAG_"), MMH, compose=True)
    f["mdllookflag"] = Family("mdllookflag", parse_defines("include/" + MMH, "MDLLOOKAT_FLAG_"), MMH, compose=True)
    f["mdlshadowflag"] = Family("mdlshadowflag", parse_defines("include/" + MMH, "MDL_SHADOW_FLAG_"), MMH, compose=True)
    DT = "Camp/DrawTransition.h"
    f["gstdraw"] = Family("gstdraw", parse_enum("include/" + DT, "GsTransitionDrawMode"), DT, zero_ok=True)
    f["gstpos"] = Family("gstpos", parse_enum("include/" + DT, "GsTransitionPositionMode"), DT, zero_ok=True)
    f["gstfade"] = Family("gstfade", parse_enum("include/" + DT, "GsTransitionFadeMode"), DT, zero_ok=True)
    f["partypanel"] = Family("partypanel", parse_enum("include/h_permixefc.h", "PartyPanelMode"), "h_permixefc.h", zero_ok=True)
    f["partypnldraw"] = Family("partypnldraw", parse_enum("src/h_permixefc.c", "PartyPnlDrawMode"), None, zero_ok=True)
    f["mixraid"] = Family("mixraid", parse_enum("src/h_permixefc.c", "PerEfcMixraidState"), None, zero_ok=True)
    f["btlesc"] = Family("btlesc", parse_enum("src/h_permixefc.c", "BtlEscEfectMode"), None, zero_ok=True)
    f["maestrocutin"] = Family("maestrocutin", parse_enum("include/h_maestro.h", "MaestroCutInState"), "h_maestro.h", zero_ok=True)
    f["perefect2"] = Family("perefect2", parse_enum("src/h_perefect2.c", "PerEfect2State"), None)
    EFA = "Graphics/Effect/effAfterIds.h"
    f["aftercmd"] = Family("aftercmd", parse_enum("include/" + EFA, "AfterImageCommand"), EFA, zero_ok=True)
    f["afpackkind"] = Family("afpackkind", parse_enum("include/" + EFA, "AfPackKind"), EFA)
    f["afterribbon"] = Family("afterribbon", parse_enum("include/" + EFA, "AfterRibbonLayout"), EFA, zero_ok=True)
    f["tmxformat"] = Family("tmxformat", parse_enum("include/tmx.h", "TmxPixelFormat"), "tmx.h", zero_ok=True)
    f["rpmatfx"] = Family("rpmatfx", parse_enum("include/rw/rpmatfx.h", "RpMatFXMaterialFlags"), "rw/rpmatfx.h")
    f["mdlchunk"] = Family("mdlchunk", parse_enum("include/" + MMH, "MdlRmdChunk"), MMH)
    f["mdlwpnslot"] = Family("mdlwpnslot", parse_enum("include/" + MMH, "MdlWpnSlot"), MMH, zero_ok=True)
    f["mdlhelper"] = Family("mdlhelper", parse_enum("include/" + MMH, "MdlHelperId"), MMH)
    f["mdltype"] = Family("mdltype", {k: v for k, v in parse_enum("include/" + MMH, "ModelType").items() if k != "MODEL_TYPE_MAX"}, MMH)
    DS, CTS = "Main/Battle/Data/datScript.h", "comuTimerSequence.h"
    f["datscriptterm"] = Family("datscriptterm", parse_enum("include/" + DS, "DatScriptTerm"), DS)
    f["comueventno"] = Family("comueventno", parse_enum("include/" + CTS, "ComuEventNo"), CTS)
    f["comuflagbank"] = Family("comuflagbank", {k: v for k, v in flags.items() if k.endswith("_BASE") and k.startswith("FLG_COMU_")}, "g_flags.h")
    for fname, tag, hdr, zero_ok in (
        ("evtmovieformat", "EvtMovieFormat", "Event/mt_evtIds.h", False),
        ("evtcamerares", "EvtCameraRes", "Event/mt_evtIds.h", False),
        ("evtcameramode", "EvtCameraMode", "Event/mt_evtIds.h", True),
        ("yenemode", "YEneMode", "Yajima/y_misc_internal.h", False),
        ("yformation", "FldFollowerFormation", "Yajima/y_misc.h", True),
    ):
        f[fname] = Family(fname, parse_enum("include/" + hdr, tag), hdr, zero_ok=zero_ok)
    for fname, tag, header in (
        ("btlactionflag", "BtlActionFlag", "Battle/btlAction.h"),
        ("btlencountflag", "BtlEncountFlag", "Battle/battle.h"),
        ("btlflag", "BtlFlag", "Battle/battle.h"),
        ("btlformationplace", "BtlFormationPlaceType", "Battle/btlFormationState.h"),
        ("btlorderflag", "BtlOrderFlag", "Battle/btlOrder.h"),
        ("btlsoundevent", "BtlSoundEvent", "Battle/btlEfficacy.h"),
        ("btlunitmodelmode", "BtlUnitModelMode", "Battle/btlUnit.h"),
        ("btlvoiceselector", "BtlVoiceSelector", "Battle/btlVoice.h"),
    ):
        f[fname] = Family(fname, parse_enum("include/" + header, tag), header,
                          zero_ok=fname in ("btlformationplace", "btlsoundevent"))
    for fname, hdr, tag in (
        ("bcmmenu", "Main/Battle/Cmd/bcm_ids.h", "BcmMenuState"),
        ("bcmwheel", "Main/Battle/Cmd/bcm_ids.h", "BcmWheelEntry"),
        ("bcmrow", "Main/Battle/Cmd/bcm_ids.h", "BcmActionRowType"),
        ("bcmsupport", "Main/Battle/Cmd/bcm_ids.h", "BcmSupportRow"),
        ("brcardstate", "Main/Battle/Result/br_cardIds.h", "BrCardState"),
        ("brrootstate", "Main/Battle/Result/br_cardIds.h", "BrRootState"),
    ):
        # The result-state rules include stores. Only the older values were reviewed
        # there; the tier-B additions have their own switch-only rules.
        names = parse_enum("include/" + hdr, tag)
        legacy = {"brcardstate": (0, 1, 2, 3, 4, 0x11, 0x16, 0x17), "brrootstate": (0, 1, 3, 6, 7, 0xd)}
        if fname in legacy:
            names = {n: v for n, v in names.items() if v in legacy[fname]}
        f[fname] = Family(fname, names, hdr, zero_ok=True)
    for fname, hdr, prefix in (
        ("bcmflag", "Main/Battle/Cmd/bcm_ids.h", "BCM_FLAG_"),
        ("bprootflag", "Main/Battle/Panel/bp_rootIds.h", "BP_ROOT_FLAG_"),
        ("bcmpanellist", "Main/Battle/Panel/bp_rootIds.h", "BCM_PANEL_LIST_"),
        ("bppmainflag", "Main/Battle/Panel/bp_rootIds.h", "BPP_MAIN_FLAG_"),
        ("brcardflag", "Main/Battle/Result/br_cardIds.h", "BR_CARD_FLAG_(?!DOUBLE_DRAW)"),
    ):
        f[fname] = Family(fname, parse_defines("include/" + hdr, prefix), hdr)
    FCL2 = "Event/Fcl/fclRound2Ids.h"
    for fname, tag, zero in (
        ("fc2item", "FclCmbEffItemKind", False), ("fc2cmd", "FclCmbEffCmdId", False),
        ("fc2rowmenu", "FclRowMenuMode", True), ("fc2shopmode", "FclShopMode", True),
        ("fc2shopnode", "FclShopNodeKind", False), ("fc2category", "FclShopItemCategory", True),
        ("fc2ui", "NmUiSound", True), ("fc2casset", "FclCombineLoadAsset", False),
        ("fc2sasset", "FclShopLoadAsset", False),
    ):
        f[fname] = Family(fname, parse_enum("include/" + FCL2, tag), FCL2, zero_ok=zero)
    for fname, prefix in (
        ("fc2itemflag", r"FCLCMBEFF_(?:ITEM_VISIBLE|PASS_)"), ("fc2poolflag", "FCLCMBEFF_POOL_"),
        ("fc2workflag", "FCLCMBEFF_WORK_"), ("fc2attrs", "FCL_SHOP_ATTR_"),
        ("fc2rowflag", "FCL_SHOP_ROW_"), ("fc2bankflag", "FCL_BANK_"),
    ):
        f[fname] = Family(fname, parse_defines("include/" + FCL2, prefix), FCL2)
    f["fc2display"] = Family("fc2display", parse_enum("include/nmCmdListIds.h", "NmCmdListDisplayState"), "nmCmdListIds.h")
    f["fc2status"] = Family("fc2status", parse_defines("include/nmCmdListIds.h", "NMCMD_STATUS_"), "nmCmdListIds.h")
    f["r2skystate"] = Family("r2skystate", {n: v for n, v in parse_enum("include/rw/rwcore.h", "RpSkyRenderState").items() if v in (2, 3)}, "rw/rwcore.h")
    f["r2kwlndestroy"] = Family("r2kwlndestroy", {n: v for n, v in parse_enum("include/Kernel/Kwln/kwlnTask.h", "KwlnTaskState").items() if n == "KWLNTASK_STATE_DESTROY"}, "Kernel/Kwln/kwlnTask.h")
    f["r2maestroprio"] = Family("r2maestroprio", parse_defines("include/Kernel/Kwln/kwlnTask.h", "KWLN_PRIO_MAESTRO_"), "Kernel/Kwln/kwlnTask.h")
    f["r2scenestate"] = Family("r2scenestate", parse_enum("src/h_cutin.c", "MaestroSceneState"), None, zero_ok=True)
    f["r2streamstate"] = Family("r2streamstate", parse_enum("src/h_cutin.c", "MaestroStreamState"), None, zero_ok=True)
    f["r2packstate"] = Family("r2packstate", parse_enum("include/h_maestro.h", "CampD8SpritePackState"), "h_maestro.h", zero_ok=True)
    f["r2choicecond"] = Family("r2choicecond", parse_enum("include/frFontIds.h", "ItfMesChoiceCondition"), "frFontIds.h", zero_ok=True,
                              bounds={3: "ITF_MES_COND_PERSONA_STRENGTH_BELOW", 12: "ITF_MES_COND_FLAG_SET_0", 17: "ITF_MES_COND_FLAG_CLEAR_0"})
    f["r2campcategory"] = Family("r2campcategory", parse_enum("include/Camp/h_camp.h", "CampEquipmentCategory"), "Camp/h_camp.h", zero_ok=True,
                                bounds={21: "CAMP_EQUIP_CATEGORY_COUNT"})
    f["r2geomkind"] = Family("r2geomkind", parse_defines("include/eff_geometry_block_internal.h", "EFF_GEOMETRY_KIND_"), "eff_geometry_block_internal.h", compose=True)
    declared, FAMILY_PROBLEMS[:] = make_declared_families(_FILE_FAMILY_SPECS, taken=f)   # config/enum_rules.txt families (after the Python ones)
    f.update(declared)
    return f


FAMILIES = None
FAMILY_PROBLEMS = []   # problems building the families of config/enum_rules.txt (filled by load_families)


# ------------------------------------------------------------------------------------------------ rules
# Evidence strings are what the lane notes quote. `names` are the identifiers (variable or last member) the class covers.
RULES = []


def rule(name, kind, family, evidence, **kw):
    RULES.append(dict(name=name, kind=kind, family=family, evidence=evidence, **kw))


SKILL_CALLS = [
    ("datCalcHasSkill", 1), ("datCalcGetSkillCost", 1), ("datCalcGetSkillCostType", 1), ("datCalcGetSkillName", 0),
    ("datPersonaFindSkillIdx", 1), ("datPersonaSetSkill", 1), ("datPersonaResetSkill", 1),
    ("FUN_00305970", 0), ("datApplyPcSkill", 2), ("datGetPcSkillCostType", 1), ("datGetPcSkillCost", 1), ("datGetPcSkillUsability", 1),
    ("datGetPcSkillNoEffectFlags", 2), ("FUN_00300e90", 1), ("FUN_003088b0", 0), ("datCalcUnpackAffinity", 1), ("func_003082f0", 1),
    ("FUN_0030b640", 1), ("FUN_0030b9a0", 1), ("FUN_003086f0", 1), ("btlFormationFormatName", 0),
    ("btlSoundCreateSkillSEPacket", 0), ("pbUseHealSkill", 1), ("bpcSetSkillId", 0), ("FUN_0017b480", 0),
    ("datIsSkillUsableInCamp", 0), ("FUN_0030c220", 0), ("FUN_00308a50", 0), ("datCalcIsSkillUsableInCamp", 0),
    ("btlEffectCreateSkillNameMessagePacket", 1), ("bcmSkillText", 0),
]
rule("skill-call", "call", "skill",
     "parameter `u16 skillId` of the prototype (include/Main/datSkill.h, datCalc.h and the defining unit); the value is "
     "an index of gSkillNameTable (K_Assert(skillId < 0x270))", calls=SKILL_CALLS, param="skillId")
rule("skill-cmp", "cmp", "skill",
     "variable/member named skillId / skill: u16 skill id read from the action, the unit's skill list or a parameter",
     names=["skillId", "skill", "selectedSkill", "currentSkill", "personaSkill", "rawSkill", "newSkillId", "oldSkillId"])
rule("skill-assign", "assign", "skill", "stores to a variable/member named skillId (the u16 skill id of an action)",
     names=["skillId"])
rule("skill-specific-assign", "assign", "skill",
     "BtlTarget::specificId is documented (btlTarget.h) as the skill id of the attack / skill / item commands; the summon command "
     "stores the summon skill there", names=["specificId"], recv=r"target(->|\.)$")
rule("skill-list-cmp", "cmp", "skill",
     "`skills[skillIndex]` is the skill list of a persona (datPersonaGetSkills): the battle menu looks for a navigator skill in it",
     names=["skills[skillIndex]"], files=r"(bpc_main|bcm_main)\.c$")
rule("skill-bound-ai", "bound", "skill",
     "btlAIScript.c / btlAICommand.c: the entries of a unit's skill list (`*entry`, `command`) are checked against the skill "
     "space by the inlined btlCond_MYABLESKIL / K_Assert(skill < 0x270) code",
     names=["entry", "command"], files=r"btlAI(Script|Command)\.c$")
rule("skill-switch-ai", "cmp", "skill", "case labels of `switch (command)` over those skill list entries",
     names=["command"], files=r"btlAI(Script|Command)\.c$")
rule("skill-fusion-range", "bound", "skill",
     "FUN_00308a50(skillId) (is this a fusion spell?) tests 0x110 <= skillId < 0x131, the rows of gDatFusionSpellRecipes "
     "(datCalc.h: skill IDs 0x110..0x130)",
     names=["skillId"], files=r"datCalc\.c$", bounds={0x110: "SKILL_FUSION_RECIPE_FIRST", 0x131: "SKILL_FUSION_RANGE_END"})
rule("skill-bound", "bound", "skill",
     "K_Assert(skillId < 0x1d0) guards the 0x2c-byte gBtlSkillTable, < 0x270 the name and attribute tables",
     names=["skillId", "skill"])

STATUS_CALLS = [("datCalcChkBadStatus", 1), ("datCalcSetBadStatus", 1), ("datCalcClearBadStatus", 1),
                ("btlTargetCountUnitsWithoutBadStatus", 1)]
rule("badstatus-call", "mask", "badstatus",
     "second argument of datCalc{Chk,Set,Clear}BadStatus / btlTargetCountUnitsWithoutBadStatus is a UNIT_BADSTATUS_* word (DatUnit::bad)",
     calls=STATUS_CALLS)
rule("badstatus-and", "mask", "badstatus",
     "`DatUnit::bad`, a `badStatus` / `statusMask` parameter (u32 UNIT_BADSTATUS_* words) or the result of "
     "datCalcGetBadStatusNoDown masked with a literal", ands=["bad", "badStatus", "statusMask", "statusFlags", "otherStatusFlags"],
     andcalls=["datGetBadStatusNoDown"])

rule("actionstate-call", "call", "actionstate",
     "second argument of btlActionSetState / btlActionSetStateWithDelay: `u16 btlState`, a BtlActionState (btlAction.h)",
     calls=[("btlActionSetState", 1), ("btlActionSetStateWithDelay", 1)])
rule("actionstate-cmp", "cmp", "actionstate",
     "BtlAction::currState / pendingState / oldState / queuedState are documented as BtlActionState (btlAction.h)",
     names=["currState", "pendingState", "oldState", "queuedState"], not_recv=r"stateWork")
rule("actionstate-assign", "assign", "actionstate", "same fields, stores",
     names=["currState", "pendingState", "oldState", "queuedState"], not_recv=r"stateWork")
rule("btlstate-call", "call", "btlstate", "btlMainSetState(u32 state): a BtlState (btlMain.h)",
     calls=[("btlMainSetState", 0)])
rule("btlstate-cmp", "cmp", "btlstate", "BtlStateWork::currState / stateToSet are documented as BtlState",
     names=["currState", "stateToSet"], recv=r"stateWork")
rule("btlstate-assign", "assign", "btlstate", "same fields, stores", names=["currState", "stateToSet"], recv=r"stateWork")
rule("camstate-call", "call", "camstate",
     "btlCameraCreateSetStatePacket(action, u16 state) / btlCameraSetState(u16 state): a BtlCameraState (btlCamera.h)",
     calls=[("btlCameraCreateSetStatePacket", 1), ("btlCameraSetState", 0)])
rule("camstate-cmp", "cmp", "camstate",
     "BtlCamera::state and stateHistory[] hold BtlCameraState (btlCamera.h), btlCameraGetState() returns it",
     names=["stateHistory[0]", "stateHistory[1]"])
rule("camstate-cmp2", "cmp", "camstate", "BtlCamera::state", names=["state"], recv=r"camera(->|\.)$")

rule("badstatus-result", "cmp", "badstatus",
     "BtlActionResult::statusFlags (btlTarget.h) holds UNIT_BADSTATUS bits: the code tests DOWN 0x100000 / DEAD 0x80000 in it and "
     "ORs DOWN into it for a knocked-down target", names=["statusFlags"])
rule("badstatus-result-or", "orassign", "badstatus", "`statusFlags |= DOWN` of a knocked-down target",
     names=["statusFlags"])
HIT_FILES = r"^src/(Battle/(btlTarget|btlAction|btlEfficacy|btlEffect)|Main/Battle/Data/datCalc)\.c$"
rule("arcana-cmp", "cmp", "arcana", "DatPersonaTableEntry::arcana / a local `arcana` that holds it (arcana index, gDatArcanaNames)",
     names=["arcana"], files=r"Event/Fcl/(fclShopMisc|fclCombine)\.c$")
rule("enemy-arcana-switch", "cmp", "arcana",
     "BtlEnemyData::arcana: the analyze panel draws the arcana icon from it and datCalcCalcDamage switches on it with the 13 "
     "Strong / Effective / Deadly vs <arcana> equipment effect families in arcana order 2..14 (the help text names Magician .. Death)",
     names=["arcana"], recv=r"gBtlEnemyDataTable", files=r"datCalc\.c$")
rule("hitoutcome-cmp", "cmp", "hitoutcome",
     "BtlAction::hitOutcome (documented in btlAction.h: 1 hit, 4 miss, 0x100 block, 0x200 repel, 0x400 absorb) and the `outcome` "
     "parameter of FUN_0030a740 / FUN_00303130 / FUN_00306020 that carries it; FUN_00309490 returns exactly these values",
     names=["hitOutcome", "outcome"], files=HIT_FILES)
rule("hitoutcome-and", "mask", "hitoutcome", "the same values tested as a mask (`& 0x500`, `& 4`)",
     ands=["hitOutcome", "outcome"], files=HIT_FILES)
rule("hitoutcome-assign", "assign", "hitoutcome", "stores of the same values", names=["hitOutcome", "outcome"], files=HIT_FILES)
rule("hitkind-cmp", "cmp", "hitkind",
     "BtlAction::hitKind (documented in btlAction.h: 1 plain, 2 critical, 4 on a weakness, 8 weapon double strike, 0x10 repel "
     "branch) and the `hitKind` parameters of the damage functions", names=["hitKind"], files=HIT_FILES)
rule("hitkind-and", "mask", "hitkind", "the same values tested as a mask (`& 6`)", ands=["hitKind"], files=HIT_FILES)
rule("hitkind-assign", "assign", "hitkind", "stores of the same values", names=["hitKind"], files=HIT_FILES)
rule("badstatus-switch", "bswitch", "badstatus",
     "case labels of `switch (bad & UNIT_BADSTATUS_STATUS_MASK)`: the low status bits, one at a time")
rule("badstatus-element", "call", "badstatus",
     "second argument of FUN_00308120 is the status mask of a skill (its switch maps the UNIT_BADSTATUS bits to element columns)",
     calls=[("FUN_00308120", 1)])
rule("element-switch", "cmp", "element",
     "FUN_00306e80's `s32 element` (the K_Assert bounds it by 0x13): case labels, the bound",
     names=["element"], func="FUN_00306e80", files=r"datCalc\.c$")
rule("element-bound", "bound", "element", "K_Assert(element < 0x13 ...) in FUN_00306e80",
     names=["element"], func="FUN_00306e80", files=r"datCalc\.c$")
rule("element-result", "assign", "element",
     "FUN_00308120 returns the element column of a status bit (`short` result, the same ids FUN_00306e80 takes)",
     names=["result"], func="FUN_00308120", files=r"datCalc\.c$")

rule("item-ladder", "ladder", "item",
     "a variable compared against two or more of 1000/2000/3000/4000/5000 in one function: the item id range ladder "
     "(datGetItemName picks the name table by exactly these ranges)", marks=[1000, 2000, 3000, 4000, 5000])
rule("item-bound", "bound", "item", "variables named itemId / equipmentId: consumables start at 4000 and end at 0x1080",
     names=["itemId", "equipmentId"])
rule("item-cmp", "cmp", "item", "variables named itemId / equipmentId compared with an item id of 1000 or more",
     names=["itemId", "equipmentId"], min_value=1000)
rule("persona-id-cmp", "cmp", "persona", "DatPersonaWork::id of a `persona` (u16 id, the index of gPersonaTable)",
     names=["id"], recv=r"(persona|original)(->|\.)$", min_value=1)
rule("persona-call", "call", "persona",
     "personaId (u16) parameter of the persona-compendium functions datPersonaRemoveHeroPersonaById / datPersonaAddHeroPersona / FUN_00174e70 / FUN_00175130 / "
     "FUN_00172ab0: a PersonaId (their callers pass DatPersonaWork::id)",
     calls=[("datPersonaRemoveHeroPersonaById", 0), ("datPersonaAddHeroPersona", 0), ("FUN_00174e70", 0), ("FUN_00175130", 0), ("FUN_00172ab0", 0)])
rule("persona-party-sub", "sub", "persona", "gDatPersonaPartyLearnTable[persona->id - 0xc0]: one row per party persona id",
     names=["id"], recv=r"persona(->|\.)$", files=r"datPersona\.c$")
rule("persona-party-bound", "bound", "persona", "K_ASSERT(persona->id >= 0xc0 && persona->id <= 0xdf) in datPersona.c",
     names=["id"], recv=r"persona(->|\.)$", files=r"datPersona\.c$")
rule("persona-bound", "bound", "persona", "K_Assert(personaId < 0x100) in datPersona.c: the persona table has 0x100 rows",
     names=["personaId"], files=r"datPersona\.c$")
rule("persona-id-bound", "bound", "persona", "K_Assert(persona->id < 0x100)", names=["id"], recv=r"persona(->|\.)$")
rule("genus-cmp", "cmp", "genus",
     "BtlUnit::genus / DatUnitGenusBase::genus are documented `See enum 'UnitGenus'` (0 party member, 1 enemy, 2 persona)",
     names=["genus"])
rule("genus-call", "call", "genus",
     "btlUnitCreate(u8 genus), btlUnitFindByGenusAndCharId(u16 genus, ...), datUnitInit(unit, u8 genus, id): a UnitGenus "
     "(btlUnitGetGroupBounds's `genusMask` is a mask of genus bits, so it is not in the list)",
     calls=[("btlUnitCreate", 0), ("btlUnitFindByGenusAndCharId", 0), ("datUnitInit", 1)])
rule("genus-index", "index", "genus", "Battle::unitLists is declared `BtlUnitList unitLists[UNIT_GENUS_MAX]`: indexed by genus",
     names=["unitLists"])
rule("aitactic-cmp", "cmp", "aitactic", "DatUnit::aiTactic is documented `See enum 'AiTactic'`", names=["aiTactic"])
rule("aitactic-assign", "assign", "aitactic", "same field, stores", names=["aiTactic"])
rule("equiptype-call", "call", "equiptype",
     "datGetEquipmentIdx(s16 pcId, s16 equipmentType) / datSetEquipmentIdx: the type of g_data.h's EquimentTypes",
     calls=[("datGetEquipmentIdx", 1), ("datSetEquipmentIdx", 1)], param="equipmentType")
rule("weapontype-cmp", "cmp", "weapontype",
     "a `weaponType` holding datCalcGetHeldWeaponType's result (the WeaponTypes enumerators it returns)",
     names=["weaponType"], files=r"(mdlFile|btlAction|btlUnit|k_event)\.c$")
rule("caltime-getcmp", "getcmp", "caltime", "datGetTime() is the time slot (datSetTime takes u8 CalendarTime)",
     getters=["datGetTime"])
rule("caltime-call", "call", "caltime", "datSetTime / datSetTimeSkipTarget take the CalendarTime slot",
     calls=[("datSetTime", 0), ("datSetTimeSkipTarget", 0)])
rule("calmonth-getcmp", "getcmp", "calmonth", "clndGetCurrentMonth() returns the month 1..12",
     getters=["clndGetCurrentMonth", "clndGetMonthFromDaysSinceApr5"])
rule("calday-getcmp", "getcmp", "calday", "clndGetCurrentWeekDay() / clndGetWeekDay() return CalendarDays",
     getters=["clndGetCurrentWeekDay", "clndGetWeekDay"])

rule("fldmajor-cmp", "cmp", "fldmajor",
     "MtScene::fldMajorId / a `majorId` (u16/s16, the field's major id: k_majorIds.h) compared with a named major id",
     names=["majorId", "fldMajorId"])
rule("fldmajor-call", "call", "fldmajor", "parameter named `majorId` of the field loaders / request functions",
     param="majorId")

rule("aicond-index", "index", "aicond",
     "gBtlAiConditionTable[kind]: the table is indexed by the condition kind, and the retail table names every record "
     "(include/Battle/btlAIScript.h, 0x006971b0)", names=["gBtlAiConditionTable"])

rule("aipick-index", "index", "aipick",
     "gBtlAiPickTable[kind]: the table is indexed by the pick kind (the packed action word's top byte), and the retail table "
     "names every row (include/Battle/btlAIPickTable.h, 0x006975e0)", names=["gBtlAiPickTable"])
rule("aipick-selector", "selector", "aipick",
     "`selector = (scrGetIntPara(0) & 0xffffff) | KIND << 24` of the AI script pick wrappers: the function then runs "
     "gBtlAiPickTable[selector >> 24], so the literal's top byte is a BtlAiPickId (the retail row's own word is the wrapper's name suffix)",
     table="gBtlAiPickTable")
rule("aicond-selector", "selector", "aicond",
     "the same packed word of the AI script condition wrappers: the function then runs gBtlAiConditionTable[selector >> 24], "
     "so the literal's top byte is a BtlAiConditionId", table="gBtlAiConditionTable")

rule("aiaction-call", "call", "aiaction",
     "third argument of func_002c6a00(action, target, u16 command): the AI action word (0x8000.. special actions, 0x1000 | summon, "
     "0x2000 | message; a plain value is a skill id)", calls=[("func_002c6a00", 2)])
rule("aiaction-skill-call", "call", "skill",
     "the same word when it is below 0x1000: func_002c6a00's default branch stores it as BtlTarget::specificId of a skill command "
     "(func_002d0760 passes 0x16b for the Hermit and 0x126 for Erebus)", calls=[("func_002c6a00", 2)])
rule("aiaction-switch", "cmp", "aiaction",
     "func_002c6a00's `switch (dispatch)`: dispatch is the whole word for the 0x8000 category and the category (top nibble) otherwise",
     names=["dispatch"], func="func_002c6a00", files=r"btlAICommand\.c$")
rule("command-assign", "assign", "btlcommand",
     "BtlTarget::commandId (include/Battle/btlTarget.h): the command of the action's target; its value indexes gBtlCommandNames "
     "(btlEffectCreateCommandNameMessagePacket(unit, action->target.commandId) shows the name)",
     names=["commandId"], recv=r"target(->|\.)$")
rule("command-cmp", "cmp", "btlcommand",
     "the same member compared or switched on (`switch (action->target.commandId)`): 1 attack, 2 skill, 3 item, 9 summon as the "
     "retail names and the specificId / itemId uses show", names=["commandId"], recv=r"target(->|\.)$")
rule("command-local", "cmp", "btlcommand",
     "a local `commandId` / `command` loaded from action->target.commandId and then switched on (btlAction.c's MoveTarget / "
     "MoveHome states, the 0x702 packet's cost update)", names=["commandId", "command"], not_recv=r".",
     files=r"^src/Battle/(btlAction|btlEfficacy)\.c$", func=r"btlActionUpdateStateMoveTarget|btlActionInitStateMoveHome|FUN_002d8110")

rule("encount-cmp", "cmp", "encount",
     "DatUnitEc::encountId (include/Main/Battle/Data/datUnit.h) / a local that holds it (`encountId`, `encounterId`): the index "
     "of gEncountTbl; the boss hook dispatchers and k_event.c switch on it",
     names=["encountId", "encounterId"])
rule("encount-getcmp", "getcmp", "encount",
     "btlGetEncountId() / btlBossGetEncounterId() return DatUnitEc::encountId of the battle's enemy group",
     getters=["btlGetEncountId", "btlBossGetEncounterId"])
rule("encount-local", "cmp", "encount",
     "btlVoice.c's boss start hook copies gBtl->startInfo.enmUnits->encountId into `value2` and switches on it",
     names=["value2"], files=r"^src/Battle/btlVoice\.c$", func=r"btlBossInitEncounter")

rule("sociallink-call", "call", "sociallink",
     "argument of a social link function whose parameter is named `socialLink` (datGetSocialLinkLevel, func_0016dfb0, FUN_001723a0 ...) "
     "or datSetActiveSocialLink(s16 activeSocialLink): a PlayerSocialLink id, the index of the 30-slot per-link arrays "
     "(GameIds/socialLinkIds.h)", param="socialLink", calls=[("datSetActiveSocialLink", 0)])
rule("sociallink-cmp", "cmp", "sociallink",
     "a variable named socialLink compared for equality with an id: _h_camp_comu.c's bust-up list special-cases 0 (SEES) and 0x1d "
     "(the Nyx Annihilation Team), the two links whose members are not one person", names=["socialLink"],
     files=r"^src/Camp/_h_camp_comu\.c$")
rule("sociallink-bound", "bound", "sociallink",
     "a social link variable bounded by the 30 slots (K_Assert / range checks of g_data.c and mt_sceneFunc.c: `socialLink >= 30`, "
     "`linkId < 0x1e`)", names=["socialLink", "linkId", "linkedSocialLink", "socialLinkValue"])

rule("flag-call", "call", "flag",
     "argument 0 of the global flag API (datGetFlag / datSetFlag / datSetFlagOn / datClearFlag / datIsFlagSet / datCalcFlagClear) "
     "equal to a flag include/g_flags.h names (the names and their (index, bit) evidence are that header's)",
     calls=[("datGetFlag", 0), ("datSetFlag", 0), ("datSetFlagOn", 0), ("datClearFlag", 0), ("datIsFlagSet", 0),
            ("datCalcFlagClear", 0)])

# ---- the Velvet Room fusion screen (include/Event/Fcl/fclCombineIds.h; enums-3, from the w2-fclcomb proposals and their review)
FCL_FILES = r"^src/Event/Fcl/(fclCombine|fclCombineList|fclCombineMisc|fclBankManager)\.c$"
rule("fclmsg-call", "call", "fclmsg",
     "FUN_003c7430(recordIndex) / FUN_003c74e0(recordIndex) open message record N of the screen's message file (nmCmdList.c: itfMesMngRequestMessage(handle, "
     "recordIndex)); in the fusion units that file is msg_combine.bmd (FACILITY/FCL_COMBINE.PAK, loaded by fclCombineLoadNodeUpdate), whose records the "
     "decoded text and the call sites agree on (w2rev-fclcomb checked 19 id groups against them)",
     calls=[("FUN_003c7430", 0), ("FUN_003c74e0", 0)], files=FCL_FILES)
rule("fclmsg-notice", "assign", "fclmsg",
     "the `notice` local of fclCombineUpdateSequence holds the greeting record shown when a special recipe is complete and goes to FUN_003c7430(notice)",
     names=["notice"], func="fclCombineUpdateSequence", files=FCL_FILES, min_value=1)
rule("fclspread-call", "call", "fclspread",
     "spread (ingredient count - 2) argument of the fusion functions: fclCombineFuseSpecial(persona, spread, ...), fclCombineFuse / fclCombineBuildResult(.., kind, ..) "
     "index counts[] = {2, 3, 4, 5, 6}, sFclRecipeSets[spread] and the list constructors",
     calls=[("fclCombineFuseSpecial", 1), ("fclCombineFuse", 1), ("fclCombineBuildResult", 1), ("fclCombineHasUnlockedRecipe", 1),
            ("fclCombineHasCompleteRecipe", 1), ("fclCombineGetSpreadPreviewNameOrNull", 0), ("fclCombineGetRecipeCount", 0),
            ("fclCombineListCreateIngredientList", 1), ("fclCombineListCreateRecipeList", 1)], files=FCL_FILES)
rule("fclspread-cmp", "cmp", "fclspread",
     "a `spread` (FclList::spread, FclCombineSpreadWork::spread, FclCombineMain::spread, a parameter named spread) or the `kind` of fclCombineFuse / "
     "fclCombineBuildResult compared with a fusion kind or switched on (the picker constructors' case labels)",
     names=["spread", "kind"], files=FCL_FILES, func=r"fclCombine\w+|FUN_003d\w+")
rule("fclspread-bound", "bound", "fclspread",
     "`spread >= 2` = the recipe-picker kinds (Cross and up); `spread >= 5` / `< 5` = the end of sFclRecipeSets[5] (K_Assert in fclCombineFuseSpecial, counts[5])",
     names=["spread", "kind"], files=FCL_FILES, func=r"fclCombine\w+|FUN_003d\w+")
rule("fclspread-assign", "assign", "fclspread",
     "the loop `for (spread = 2; spread < 5; ...)` of fclCombineUpdateSequence asks fclCombineHasCompleteRecipe for the multi-Persona kinds (Cross .. Hexagon, "
     "unlocked by FLG_FUSION_MULTI_UNLOCKED)", names=["spread"], files=FCL_FILES, func="fclCombineUpdateSequence")
rule("fclmenu-switch", "cmp", "fclmenu",
     "fclCombineUpdateSequence's `switch (option)` over fclCombineRootNodeTakeResult: the ROOT node's result is the menu entry (retail labels NORMAL, TRIPLE, CROSS, "
     "PENTAGON, HEXAGON, TALK, EXIT in fclCombineRootListNodeInit; entry id - 1); EXIT ends the screen, TALK opens the HELP node",
     names=["option"], files=FCL_FILES, func="fclCombineUpdateSequence")
rule("fclfuse-ret", "ret", "fclfuse",
     "return values of fclCombineFuseNormal / fclCombineFuseTriangle / fclCombineFuse (their header comments: 2 special / 1 ordinary / 0 impossible; "
     "fclCombineBuildResult tests == 2 for the special-recipe flag)", files=FCL_FILES, func="fclCombineFuseNormal|fclCombineFuseTriangle|fclCombineFuse")
rule("fclfuse-cmp", "cmp", "fclfuse", "the result of fclCombineFuse held in `result` / `kindResult`",
     names=["result", "kindResult"], files=FCL_FILES, func="fclCombineFuse|fclCombineBuildResult")
rule("fclfuse-assign", "assign", "fclfuse", "fclCombineFuse's default branch stores 2 after a special recipe matched",
     names=["result"], files=FCL_FILES, func="fclCombineFuse")
rule("fclnode-call", "call", "fclnode",
     "id argument of FUN_003c5240(gFclCombineContext, id, desc, ...) creates the node whose pointer is stored in FclCombineMain::nodes[id - 1] (the five node "
     "descriptors read from the ELF: LOAD 0x6a4620, ROOT 0x6a46b0, SPREAD 0x6a4870, HELP 0x6a48a0)",
     calls=[("FUN_003c5240", 1)], files=FCL_FILES, argpat={0: r"gFclCombineContext"})
rule("fclpanel-call", "call", "fclpanel",
     "phase argument (0 start record, 1 end record) of fclCombineListStartPanel / fclCombinePlayScreenPanel / fclCombineListPlayPanelGroup: the second "
     "index of the preset tables 006a43e0 / 006a6b20 and the 22- / 8- / 4-panel tables (checked in fclPanelStreamStartPanel's start / end motions)",
     calls=[("fclCombineListStartPanel", 2), ("fclCombinePlayScreenPanel", 2), ("fclCombineListPlayPanelGroup", 2)], files=FCL_FILES)
rule("fclpanel-cmp", "cmp", "fclpanel",
     "`phase == 0` / `== 1` of fclCombinePlayScreenPanel / fclCombineListPlayPanelGroup: the same column",
     names=["phase"], files=FCL_FILES, func="fclCombinePlayScreenPanel|fclCombineListPlayPanelGroup")
rule("fclnodephase-cmp", "cmp", "fclnodephase",
     "FclPanelNode::phase: the switch of fclPanelStreamStepNode (fresh, delay, move start, move running, done)",
     names=["phase"], recv=r"(node|payload)(->|\.)$", files=r"^src/Event/Fcl/fclCombineList\.c$")
rule("fclnodephase-assign", "assign", "fclnodephase", "the stores to FclPanelNode::phase of the panel starters and of fclPanelStreamStepNode",
     names=["phase"], recv=r"(node|payload)(->|\.)$", files=r"^src/Event/Fcl/fclCombineList\.c$")
rule("fclspreadstate-cmp", "cmp", "fclspreadstate",
     "FclCombineSpreadWork::state: the switch of fclCombineSpreadNodeUpdate (the session's state graph, read against the code; w2rev-fclcomb)",
     names=["state"], recv=r"work(->|\.)$", files=r"^src/Event/Fcl/fclCombine\.c$", func="fclCombineSpreadNodeUpdate", usuffix=True)
rule("fclspreadstate-assign", "assign", "fclspreadstate", "the stores to the same state word (a `4U` literal is the state 4)",
     names=["state"], recv=r"work(->|\.)$", files=r"^src/Event/Fcl/fclCombine\.c$", func="fclCombineSpreadNodeUpdate", usuffix=True)
rule("fclstate-cmp", "cmp", "fclstate",
     "FclCombineMain::state: the switch of fclCombineUpdateSequence (the whole fusion screen)",
     names=["state"], recv=r"work(->|\.)$", files=r"^src/Event/Fcl/fclBankManager\.c$", func="fclCombineUpdateSequence", usuffix=True)
rule("fclstate-assign", "assign", "fclstate", "the stores to the same state word",
     names=["state"], recv=r"work(->|\.)$", files=r"^src/Event/Fcl/fclBankManager\.c$", func="fclCombineUpdateSequence", usuffix=True)
FCL_LIST_FUNCS = (r"fclCombineListUpdateIngredientList|fclCombineListUpdateRecipeList|fclCombineListShowDetail|fclCombineListPollDetailClose|"
                  r"fclCombineListRefreshDetail|fclCombineListDrawPanel|fclCombineListDrawRowPanel|fclCombineListDrawCallback|"
                  r"fclCombineListRecipeDrawCallback|fclCombineListItemCallback|fclCombineList003dcfb0")
rule("fcllist-bits", "flagbits", "fcllist",
     "FclList::flags in the picker's functions (the bit meanings are read from the code of fclCombineList.c; the w2 fields review lists them)",
     recv=r"(work|list)->$", files=r"^src/Event/Fcl/fclCombineList\.c$", func=FCL_LIST_FUNCS)
rule("fcllist-bits-deck", "flagbits", "fcllist", "the session's picker flags read through `work->deck->flags` in fclCombineSpreadNodeUpdate",
     recv=r"deck->$", files=r"^src/Event/Fcl/fclCombine\.c$", func="fclCombineSpreadNodeUpdate")
rule("fclconfirm-bits", "flagbits", "fclconfirm",
     "FclSelection::flags (the Yes / No confirmation after a pick): active, Yes given, level notice shown, owned notice shown",
     recv=r"selection->$", files=r"^src/Event/Fcl/fclCombineList\.c$", func="fclCombineConfirmInit|fclCombineConfirmUpdate|fclCombineConfirmRefresh")
rule("fclresult-bits", "flagbits", "fclresult",
     "FclCombineResult::flags: fclCombineBuildResult sets 4 for a special recipe and 2 when the result's level is above the hero's; the picker and the "
     "confirm check read them (bits 8 / 0x10 are tested but never set in the units and stay numbers)",
     recv=r"fusion\.$", files=r"^src/Event/Fcl/fclCombineList\.c$", func="fclCombineConfirmUpdate|fclCombineListUpdateIngredientList")
rule("fclresult-bits-build", "flagbits", "fclresult", "the stores of fclCombineBuildResult",
     recv=r"result->$", files=r"^src/Event/Fcl/fclCombineMisc\.c$", func="fclCombineBuildResult")
rule("fclmain-bits", "flagbits", "fclmain",
     "FclCombineMain::flags: the fclCombineUpdateDrawTask / fclCombineDrawScreenPanel pair and fclCombineUpdateSequence's per-frame FUN_003c7b90 test",
     recv=r"work->$", files=r"^src/Event/Fcl/fclBankManager\.c$", func="fclCombineUpdateDrawTask|fclCombineDrawScreenPanel|fclCombineUpdateSequence")
rule("fclmain-bits-levelup", "flagbits", "fclmain", "the session sets bit 1 while the EXP award pages run and clears it after",
     recv=r"bank->$", files=r"^src/Event/Fcl/fclCombine\.c$", func="fclCombineSpreadNodeUpdate")
rule("fclsession-bits", "flagbits", "fclsession",
     "FclCombineSpreadWork::flags: 2 = the picker's result was replaced by an accident (copied from picker flag 0x40, selects message 14), 4 = Wild Card "
     "(message 15)", recv=r"work->$", files=r"^src/Event/Fcl/fclCombine\.c$", func="fclCombineSpreadNodeUpdate|fclCombineBuildEffectSummary")


# ---- the calendar (include/datCalendar.h; enums-3, from the w3-cal proposals and their review)
CAL_FILE = r"^src/datCalendar\.c$"
rule("hpad-debug", "mask", "hpad",
     "the calendar's debug date browser and the Answer's sequence browser read the pad's edge words: masks are the SCE pad bits of h_pad.h "
     "(0x8000 left, 0x2000 right, 0x1000 up, 0x4000 down, 0x4 L1, 0x8 R1, 0x1 L2, 0x2 R2, 0x40 cross); day -/+ 1 on left / right, week on up / down, time "
     "slot on L1 / R1, month on L2 / R2, cross confirms",
     ands=["padState", "debugPad", "justPressed", "justPressedRepeat"], files=CAL_FILE)
rule("caltime-draw", "cmp", "caltime",
     "`time` of the date HUD draw functions and `selection` of func_00186a40 / func_00186bd0 are the CalendarTime slot (their callers pass the HUD's time, "
     "work->selectedValue, a CalendarTime); the switch cases 0..8 pick one sprite per slot, slots 0 and 7 share the Late Night sprite",
     names=["time", "selection"], files=CAL_FILE,
     func="clndDrawTimeOfDay|func_00186a40|func_00186bd0|clndDrawDayParts|clndDrawGojituDayParts")
rule("caltime-draw-sub", "sub", "caltime", "`(u32)(time - 2) < 4`: the four slots Morning .. After School of a holiday, drawn with one sprite",
     names=["time"], files=CAL_FILE, func="clndDrawTimeOfDay", bounds={2: "CALENDAR_TIME_MORNING"})
rule("caltime-work", "cmp", "caltime",
     "CalendarDayPartsWork::time is compared in the same condition as `currentTime == CALENDAR_TIME_MORNING || ...` (the HUD's last drawn time slot)",
     names=["time"], recv=r"work->$", files=CAL_FILE, func="func_001848f0")
rule("calmonth-draw", "cmp", "calmonth",
     "clndDrawGojituDayParts: the Answer's dates 3/31, 4/1 and 4/2 (the month parameter is a CalendarMonths value; days stay numbers)",
     names=["month"], files=CAL_FILE, func="clndDrawGojituDayParts")
rule("moonphase-cmp", "cmp", "moonphase",
     "`phase` is daysMoonPhases[index] and the header's MoonPhases enum has exactly these values (full moon 14 on 4/9/2009 in the table); clndDrawMoonPhase "
     "draws the new moon, the quarters and the full moon specially",
     names=["phase", "daysMoonPhases[dayIndex + i]"], files=CAL_FILE, func="clndDrawMoonPhase|clndDrawDayParts")
rule("moonphase-bound", "bound", "moonphase", "`phase >= 0 && phase < 15`: the waxing half up to and including the full moon (value 15 is WANING_GIBBOUS_1)",
     names=["phase"], files=CAL_FILE, func="clndDrawMoonPhase")
rule("calcond-switch", "cmp", "calcond",
     "clndIsDateConditionMet's `switch (condition)`: the documented condition codes (0 = the given date, 1..7 = weekday Sunday..Saturday, 100 = Sunday or "
     "holiday, 101 = not Sunday); the data rows (ComuFixedSchoolScene.day, ComuSasoiBlackout) carry them", names=["condition"], files=CAL_FILE,
     func="clndIsDateConditionMet")
rule("calcond-call", "call", "calcond", "first argument of clndIsDateConditionMet: 100 = Sunday or holiday (comuTimerCreateProcessTask's holiday tests)",
     calls=[("clndIsDateConditionMet", 0)], files=r"^src/comuTimerSequence\.c$")
rule("aiges-cmp", "cmp", "aigesstate", "CalendarAigesWork::state: the switch of clndUpdateAigesCalendarTask (the Answer's calendar task)",
     names=["state"], recv=r"work(->|\.)$", files=CAL_FILE, func="clndUpdateAigesCalendarTask")
rule("aiges-assign", "assign", "aigesstate", "the stores to the same state word", names=["state"], recv=r"work(->|\.)$", files=CAL_FILE,
     func="clndUpdateAigesCalendarTask")
rule("caltime-process", "cmp", "caltime",
     "comuTimerCreateProcessTask's `switch (timeSlot)`: the caller passes `datGetTime() & 0xff`, and every case matches the slot of a clnd*Seq sequence that starts it",
     names=["timeSlot"], files=r"^src/comuTimerSequence\.c$", func="comuTimerCreateProcessTask")


# ---- Shuffle Time and the social link events (include/Main/Social/sfl_ids.h, comuSasoiData.h; enums-3, from the w3-social proposals and their review)
SFL_FILES = r"^src/Main/(Social|Battle/Result)/\w+\.c$"
rule("sflcardtype-cmp", "cmp", "sflcardtype",
     "SflResultEntryHeader::type / SflCardNode.header.type: the retail debug strings sfl_root.c prints for each value (\"card type persona\" for 0, \"card type sarcana\" for 1, "
     "\"card type white\" for 2) and the three node constructors that store them", names=["type"], recv=r"header(\.|->)$", files=SFL_FILES)
rule("sflcardtype-assign", "assign", "sflcardtype", "the constructors' stores (sflCardAddPersonaNode / AddSuitNode / AddBlankNode)",
     names=["type"], recv=r"header(\.|->)$", files=SFL_FILES)
SFL_CARD_FUNCS = (r"sflCardUpdate|bpTexPrepareNodes|sflCardStartReturnAnim|sflCard00258a50|sflCard00259250|sflCard00259310|sflCardStartShuffleSpin")
rule("sflcardstate-cmp", "cmp", "sflcardstate",
     "SflCardWork::state: the two switches of sflCardUpdate; each value is stored by one starter (sflCardStartReturnAnim 1, sflCard00258a50 2, sflCard00259250 3, "
     "sflCard00259310 4, sflCardStartShuffleSpin 5, bpTexPrepareNodes 0)", names=["state"], recv=r"work->$", files=r"^src/Main/Social/sfl_card\.c$",
     func=SFL_CARD_FUNCS)
rule("sflcardstate-assign", "assign", "sflcardstate", "the starters' stores", names=["state"], recv=r"work->$",
     files=r"^src/Main/Social/sfl_card\.c$", func=SFL_CARD_FUNCS)
SFL_PANEL_FUNCS = r"sflPanelUpdate|sflPanelDraw|func_0023d7f0|func_0023ee50|func_0023f010|func_0023f1d0"
rule("sflpanelmode-cmp", "cmp", "sflpanelmode", "SflPanelWork::mode: the switches of sflPanelUpdate / sflPanelDraw over the values the starters store",
     names=["mode"], recv=r"work->$", files=r"^src/Main/Social/sfl_panel\.c$", func=SFL_PANEL_FUNCS)
rule("sflpanelmode-assign", "assign", "sflpanelmode", "the starters' stores (func_0023ee50 0, func_0023f010 1, func_0023f1d0 2, func_0023d7f0 3)",
     names=["mode"], recv=r"work->$", files=r"^src/Main/Social/sfl_panel\.c$", func=SFL_PANEL_FUNCS)
rule("sflgroundmode-cmp", "cmp", "sflgroundmode", "SflGroundWork::mode: the switches of sflGroundUpdate / sflGroundDraw over the values the starters store",
     names=["mode"], recv=r"work->$", files=r"^src/Main/Social/sfl_ground\.c$")
rule("sflgroundmode-assign", "assign", "sflgroundmode",
     "the starters' stores (func_0023c280 1, func_0023d130 2, func_0023ca10 3, func_0023cda0 4, sflGround0023d240 5, sflGroundInit 0)",
     names=["mode"], recv=r"work->$", files=r"^src/Main/Social/sfl_ground\.c$")
rule("comukind-cmp", "cmp", "comukind",
     "ComuSasoiCandidate::kind (`record->kind`) in comuEventExecStep: the switches over the eight kinds of event body",
     names=["kind"], recv=r"record->$", files=r"^src/comuEventExec\.c$")
rule("comukind-switch", "cmp", "comukind", "FUN_003be2a0's `switch (kind)`: builds the record of each kind (prompts from copy0 / copy1 / the record table / promptsKind3..6 / the invitation)",
     names=["kind"], files=r"^src/comuFunction\.c$", func="FUN_003be2a0")
rule("comukind-ret", "ret", "comukind",
     "FUN_003bded0 returns the kind of the link's next event: 5 at rank 10, 4 broken, 3 reversed / pending, 2 a rank-up with a ready record, 1 a rank-up, 0 otherwise",
     files=r"^src/comuFunction\.c$", func="FUN_003bded0")
rule("comukind-assign", "assign", "comukind", "FUN_003be8e0's ladder (the same decision) stores the kind it passes to FUN_003be2a0",
     names=["kind"], files=r"^src/comuFunction\.c$", func="FUN_003be8e0")
rule("comukind-call", "call", "comukind", "FUN_003be2a0(advance, choice, comuId, kind, record): the invitation builders pass 7",
     calls=[("FUN_003be2a0", 3)], files=r"^src/comuSasoi\.c$")
rule("comustate-cmp", "cmp", "comustate", "ComuSasoiCandidate::state in comuEventExecStep (the switch and the `state == 2` test)",
     names=["state"], recv=r"record->$", files=r"^src/comuEventExec\.c$", func="comuEventExecStep")
rule("comustate-assign", "assign", "comustate", "the stores to the same word", names=["state"], recv=r"record->$", files=r"^src/comuEventExec\.c$",
     func="comuEventExecStep")


rule("fldminor-pair", "pairminor", "fldminor",
     "`majorId == FLD_MAJOR_X && minorId == N` in one condition: N is a minor id of that major's field list (k_minorIds.h; the "
     "names are the community field table's place names, Amicitia wiki Persona 3/Fields; the dungeon names were there before)")

rule("pc-index", "index", "pc",
     "gBtlCharEventFlagIds[] is indexed by the party member's id (btlSupportIsCharEventFlagSet(unitId) reads [unitId] for ids >= 2; the "
     "voice code uses [3] inside `case 3:` of the same unit switch)", names=["gBtlCharEventFlagIds"], min_value=2)

rule("pc-call", "call", "pc",
     "parameter named `pcId` (s16/u16, a PcId: pcId.h, K_ASSERT(pcId < PC_MAX)) of a dat*/camp/bpp prototype or definition",
     param="pcId", not_funcs=("datSetPartyId",))
rule("pc-cmp", "cmp", "pc", "variables named pcId / displayPcId compared with a party member id (1..10)",
     names=["pcId", "displayPcId"], min_value=1)
rule("pc-bound", "bound", "pc", "pcId compared against the end of the party id space (PC_MAX = 11)", names=["pcId"])

rule("char-cmp", "cmp", "char",
     "BtlUnit::charId of a battle unit with a value no party member has (pcIds are below PC_MAX = 11): the enemy/boss id "
     "that indexes gDatCharNames and gBtlEnemyDataTable", names=["charId"], min_value=11, files=r"^src/(Battle|Main/Battle)/")
rule("char-pc-guard", "cmp", "pc",
     "BtlUnit::charId of a unit tested `genus == UNIT_GENUS_PC && ...charId == N` in the same condition: a party member's "
     "charId is its pcId (btlUnitFindByGenusAndCharId, charId - 2 indexes the party timing rows)",
     names=["charId"], min_value=1, files=r"^src/(Battle|Main/Battle)/",
     guard=r"genus\s*==\s*(?:UNIT_GENUS_PC|0)\s*&&[\s(!]*[\w>.\-\[\]]*$",
     switch_guard=r"genus\s*!=\s*(?:UNIT_GENUS_PC|0)\s*\)\s*\{?\s*return[^;]*;[^{}]*\}?[^{}]*$|"
                  r"genus\s*==\s*(?:UNIT_GENUS_PC|0)\s*\)\s*\{[^{}]*$")
rule("char-bound", "bound", "char", "K_Assert(unit->id2 < 0x150): the enemy data table has 0x150 rows", names=["id2"])

AFFINITY_GETTERS = ["FUN_00306e80", "FUN_0030b4b0", "datPersonaGetAffinityByPcId", "datPersonaGetAffinity"]
SKILLROW = r"(gBtlSkillTable\[|skill->|record->)"
rule("skillcost-cmp", "cmp", "skillcost", "BtlSkillData::costType of a row of gBtlSkillTable (1 = costs HP, 2 = costs SP in the retail table)",
     names=["costType"], recv=SKILLROW)
rule("skilltype-cmp", "cmp", "skilltype", "BtlSkillData::type of a row of gBtlSkillTable (retail table: 1 for the Bufu/Zio lines and the ailment spells, 2 for Patra/Salvation)",
     names=["type"], recv=r"gBtlSkillTable\[")
rule("skilleffect-cmp", "cmp", "skilleffect",
     "BtlSkillData::effectKind / spEffectKind of a row of gBtlSkillTable, and the `effect` local FUN_00303130 loads from them: the kinds its switch implements",
     names=["effectKind", "spEffectKind"], recv=SKILLROW)
rule("skilleffect-local", "cmp", "skilleffect", "FUN_00303130's `effect` (assigned from effectKind / spEffectKind, then switched on)",
     names=["effect"], func="FUN_00303130", files=r"datCalc\.c$")
rule("skillclass-cmp", "cmp", "skillclass",
     "BtlSkillData::unk_02 in FUN_00303130: 1 reads the physical attack/defence terms and clears Power Charge, 2 the magic ones and Mind Charge",
     names=["unk_02"], recv=r"gBtlSkillTable\[", files=r"(datCalc|btlTarget)\.c$")
rule("equipeffect-call", "call", "equipeffect",
     "`effect` argument of datCalcCountEquipmentWithEffect / datCalcUnitCountEquipmentWithEffect / datCalcUnitHasEquipmentEffect: "
     "the HP/SP pieces carry the amount datCalcGetMaxHp/Sp multiply by, the skill stand-ins sit in `datCalcHasSkill(..) || effect` "
     "conditions (equipEffectIds.h)",
     calls=[("datCalcCountEquipmentWithEffect", 1), ("datCalcUnitCountEquipmentWithEffect", 1),
            ("datCalcUnitHasEquipmentEffect", 1), ("datCalcCountEquipmentWithEffectById", 1)])
rule("elementmask-and", "affinity", "elementmask",
     "FUN_003080c0(element) is `1 << (element + 1)` (datCalc.c): its result, or a local assigned from it, tested with & against "
     "0xe (Slash|Strike|Pierce), 0xe0001 (none|heal|support|other: the hit test's `mask & 0xe0001`), 0x1fe (Slash..Almighty) or 0x100 (Almighty)",
     getters=["FUN_003080c0"])
rule("affinity-and", "affinity", "affinity",
     "the word returned by FUN_00306e80 / FUN_0030b4b0 / datPersonaGetAffinityByPcId / datPersonaGetAffinity (damage rate in the low 16 bits, class "
     "flags in the top byte, include/GameIds/elementIds.h) tested with & against a literal: directly or through the local "
     "it was assigned to in the same function", getters=AFFINITY_GETTERS)


# ------------------------------------------------------------------------------------------------ event player / editor (enums-4)
EVT_SRC = r"^src/Event/mt_(evtMain|evtMenu|evtMisc|evtLoadSave|evtCustomEvent|evtPMFileReader|misc)\.c$"
EVT_KIND_LOCALS = (r"evtInitNode|evtMenuResourcePickCommit|evtMenuValueCommit|evtMenuFrameValueCommit|FUN_0036d470|evtMenuChildListDrawTitle|"
                   r"evtMenuDrawChildRow|FUN_0038b960|FUN_00373590|FUN_00373700|evtMenuNodeOffsetPage")
rule("evtnode-cmp", "cmp", "evtnode",
     "EvtNode::kind / EvtChildNode::kind (a child copies its node's kind): the retail label table gEvtNodeKindLabels (0x0069f1b0) is indexed "
     "by node->kind and the players switch on it; w4rev-evtedit checked all 51 labels against the constants of the per-kind updaters",
     names=["kind"], recv=r"(node|child)->$", files=EVT_SRC)
rule("evtnode-local", "cmp", "evtnode",
     "locals and parameters that hold node->kind (`kind = menu->node->kind` of the editor commits and draw rows, evtInitNode's parameter): "
     "scoped by function (other `kind` locals of the editor are resource types or message sources)",
     names=["kind"], files=EVT_SRC, func=EVT_KIND_LOCALS)
rule("evtnode-record-type", "cmp", "evtnode",
     "mt_evtLoadSave.c: the `type` of a scene record (EvtSceneRecord::type) is the node kind: the saver writes `record.type = node->kind` and each loader tests "
     "`type == K` before it builds the children of the node it created with evtNodeCreate(K) (the kind of the first loop, the CTL CAM one, is a local named `kind`)",
     names=["type", "kind"], files=r"^src/Event/mt_evtLoadSave\.c$")
rule("evtnode-nodekind", "cmp", "evtnode", "evtMainEvaluateFrame's `nodeKind = node->kind` and the two dispatch switches on it",
     names=["nodeKind"], files=r"^src/Event/mt_evtMain\.c$")
rule("evtnode-call", "call", "evtnode",
     "kind argument of evtNodeCreate / evtNodeCreateBound / evtWorkCountNodesOfKind / evtWriteChildBlocks (the scene loader and saver: each creator "
     "builds the nodes of one kind)",
     calls=[("evtNodeCreate", 0), ("evtNodeCreateBound", 0), ("evtWorkCountNodesOfKind", 0), ("evtWriteChildBlocks", 2)], files=EVT_SRC)
rule("evtunit-op", "cmp", "evtunitmode",
     "the operation byte a UNIT child's mode updater tests: each evtUnitUpdate* function selects the children of its own mode (sUnitModeNames[mode] is the "
     "retail label, the body compares exactly that index: w4rev-evtcore)",
     names=["operation"], recv=r"payload\.(op|fade|select)\.$", files=r"^src/Event/mt_evtMain\.c$",
     func=r"evtUnitUpdate(RotChange|ScaleChange|Disp|ShadowOnOff|IconDisp|AlphaChange)|evtUnitFindMotionChild")
rule("evtunit-kind", "cmp", "evtunitmode", "the same test through the payload view that names the byte `kind` (POS CHANGE D / POS CHANGE / KUBI / MODEL ATTACH)",
     names=["kind"], recv=r"payload\.(h003646d0|h00364b10|h00364e40|h003650c0)\.$", files=r"^src/Event/mt_evtMain\.c$",
     func=r"evtUnitUpdate(PosChange|PosChangeD|Kubi|ModelAttach)")
rule("evtunit-editor", "cmp", "evtunitmode",
     "the editor's switches on a UNIT / PACK-UNIT child's mode (the UNIT CONTROL TYPE page lists sUnitModeNames)",
     names=["mode"], recv=r"payload\.(kindUnit|kindPackUnit)\.$", files=r"^src/Event/mt_evt(Main|Menu)\.c$")
rule("evtcevent-editor", "cmp", "evtcevent",
     "the editor's switches on a C-EVENT child's mode (the CUSTOM EVENT page lists gEvtCEventModeNames)",
     names=["mode"], recv=r"payload\.kindCEvent\.$", files=r"^src/Event/mt_evt(Main|Menu)\.c$")
rule("evtcevent-kind", "cmp", "evtcevent",
     "EvtCustomPayload::kind: evtCustomEventStart's cases 0..13 create the tasks named like gEvtCEventModeNames (w4rev-evtcore, case by case); "
     "the frame shifter of mt_evtMisc.c switches on the two kinds that carry frame targets",
     names=["kind"], recv=r"payload\.custom\.$", files=r"^src/Event/mt_evt(CustomEvent|Misc)\.c$")
rule("evtunit-assign", "assign", "evtunitmode", "the default mode a new UNIT / PACK-UNIT child gets (mode 0 = DISP)",
     names=["mode"], recv=r"payload\.(kindUnit|kindPackUnit)\.$", files=r"^src/Event/mt_evtMain\.c$")
rule("evtcevent-assign", "assign", "evtcevent", "the default mode a new C-EVENT child gets (mode 0 = HIRU SASOI)",
     names=["mode"], recv=r"payload\.kindCEvent\.$", files=r"^src/Event/mt_evtMain\.c$")
rule("evtflag-bits", "flagbits", "evtflag",
     "EvtEventWork::flags in the event player (mt_evtMain.c): the bit meanings are read from the code that sets and clears them (w4-evtcore, reviewed)",
     recv=r"(work|menu)->$", files=r"^src/Event/mt_evtMain\.c$")
rule("evtflag-loaders", "flagbits", "evtflag", "the bits the load starters set (evtRequestLoad 0x80, FUN_00393f30 0x10000, FUN_00395430 the bust-up request 0x1000)",
     recv=r"work->$", files=r"^src/Event/(mt_evtLoadSave|mt_misc)\.c$", func="evtRequestLoad|FUN_00393f30|FUN_00395430")
rule("evtflag-custom", "flagbits", "evtflag", "EvtEventWork::flags through the custom event's `event` / `work->event` (the PLAY_MODE tests of the tasks, evtCustomEventStart's CUSTOM_EVENT bit)",
     recv=r"event->$", files=r"^src/Event/mt_evtCustomEvent\.c$")
rule("evtflag-local", "flagbits", "evtflag", "locals that copy EvtEventWork::flags (`flags = work->flags`) in the pad / wait functions",
     recv=r"^$", files=r"^src/Event/mt_evtMain\.c$", func="evtMainPlayKeyedNode|evtMainUpdateWaitFlags|evtEventViewerUpdatePlay")
rule("evtflag-now", "flagbits", "evtflag", "evtEventViewerUpdatePlay's `flagsNow = work->flags` (the Start-button toggle between pause and busy)",
     member="flagsNow", recv=r"^$", files=r"^src/Event/mt_evtMain\.c$", func="evtEventViewerUpdatePlay")
rule("evtpool-call", "call", "evtpool",
     "the pool argument of evtAllocPooled (second) / evtFreePooled (second) / evtPoolBytesAdd (first): the id of the accounting slot of what the block holds",
     calls=[("evtAllocPooled", 1), ("evtFreePooled", 1), ("evtPoolBytesAdd", 0)], files=EVT_SRC)
rule("evtpool-case", "switchexpr", "evtpool", "the pool switch of evtFreePooled / evtPoolBytesAdd: the pools whose byte count is stored (0, 4, 5, 6)",
     switchexprs=[r"pool"], files=r"^src/Event/mt_evtMisc\.c$", func="evtFreePooled|evtPoolBytesAdd")
rule("evtpool-cmp", "cmp", "evtpool", "evtFreePooled / evtPoolByteCountsZeroExceptWorkAndPm: the pool that is not accounted (9) / the pools left out of the idle test",
     names=["pool"], files=r"^src/Event/mt_evtMisc\.c$", func="evtFreePooled|evtPoolByteCountsZeroExceptWorkAndPm")
rule("evtpool-bound", "bound", "evtpool", "the slot count of gEvtAllocationPoolBytes (13)",
     names=["pool"], files=r"^src/Event/mt_evtMisc\.c$", func="evtFreePooled|evtPoolBytesAdd|evtPoolByteCountsZeroExceptWorkAndPm")
rule("evtfield-cmp", "cmp", "evtfield",
     "EvtEventWork::fieldKind (and the local that copies gEvtFieldKinds[node kind][column]): the index of the retail column label table 0x0069e100",
     names=["fieldKind"], files=r"^src/Event/mt_evt(Main|Menu)\.c$")
rule("evtfield-switch", "switchexpr", "evtfield",
     "switches over a column kind: gEvtFieldKinds[kind][column] (evtMenuValueCommit / evtMenuFrameValueCommit), the label row's `*part` (evtMenuDrawChildRow) "
     "and `*partCode` (FUN_0038b960)",
     switchexprs=[r"gEvtFieldKinds\[[^\]]*\]\[[^\]]*\]", r"\*part\b", r"\*partCode\b"], files=EVT_SRC)
rule("evtoffset-switch", "switchexpr", "evtoffsetpart",
     "switches over a part of the node offset strip: gEvtNodeOffsetParts[kind].parts[subIndex] (the row's parts are EvtOffsetPart)",
     switchexprs=[r"gEvtNodeOffsetParts\[[^\]]*\]\.parts\[[^\]]*\]", r"part"], files=r"^src/Event/mt_evt(Main|Menu)\.c$",
     func="evtMenuNodeOffsetPage|evtMenuValueCommit|evtMenuNodeOffsetDraw")
rule("evtpage-call", "call", "evtpage",
     "first argument of evtMenuPushPage / evtMenuRunPage: the slot id of the page tables (0x006a0270 / 0x0069de40)",
     calls=[("evtMenuPushPage", 0), ("evtMenuRunPage", 0)], files=r"^src/Event/mt_evt(Main|Menu)\.c$")
rule("evtpage-state", "cmp", "evtpage",
     "EvtEventWork::state is the current page id (evtMenuPushPage stores menuId there; every page's update function starts with `if (menu->state != <its id>)`)",
     names=["state"], recv=r"(menu|work)->$", files=r"^src/Event/mt_evt(Main|Menu)\.c$")
rule("evtpage-assign", "assign", "evtpage", "the stores to the same word (the pages that re-enter themselves, the editor reset)",
     names=["state"], recv=r"(menu|work)->$", files=r"^src/Event/mt_evt(Main|Menu)\.c$")
rule("evtpage-stack", "assign", "evtpage", "EvtMenuStackEntry::menuId stores: the saved page ids of the stack",
     names=["menuId"], recv=r"stack\[[^\]]*\]\.$", files=r"^src/Event/mt_evtMenu\.c$")
rule("evtpage-menuid", "cmp", "evtpage", "EvtEventWork::menuId / EvtMenuStackEntry::menuId tests (evtMenuRunPage: the page being run; evtMenuUpdateState: the stack entry)",
     names=["menuId"], recv=r"(work|menu|entry)->$", files=r"^src/Event/mt_evt(Main|Menu)\.c$")
rule("evtwindow-local", "cmp", "evtwindow", "FUN_00373700: `page = menu->value16c`, then switched on: the window kind (the live preview of the list-box windows)",
     names=["page"], files=r"^src/Event/mt_evtMenu\.c$", func="FUN_00373700")
rule("evtwindow-switch", "switchexpr", "evtwindow",
     "the switches over the window kind the EDIT_WINDOW page runs (EvtEventWork::value16c): the preview and commit functions of the list-box windows",
     switchexprs=[r"(?:menu|work)->value16c"], files=r"^src/Event/mt_evt(Main|Menu)\.c$", func="FUN_003674b0|FUN_00373700")


# ------------------------------------------------------------------------------------------------ field (enums-4: kfld)
KF_UNIT = r"^src/Kosaka/Field/k_unit\.c$"
rule("fldfloor-getcmp", "getcmp", "fldfloor",
     "the result of K_FldDungeon_GetFloorEffect() (the current floor's FldDungeonFloorEffect): compared directly, switched on, or through a local "
     "assigned only from it (k_unit.c's marker picker); the cases are the behaviours each unit gives to each effect (w4-kfld, reviewed: high)",
     getters=["K_FldDungeon_GetFloorEffect"], files=r"^src/Kosaka/Field/k_(encount|fldCamera|unit)\.c$")
rule("fldfloor-ret", "ret", "fldfloor", "K_FldDungeon_RollFloorEffect's results: the effect rolled for the floor being entered (0 / 1 more / 2 no / 3 gold Shadows / 4 party split)",
     files=r"^src/Kosaka/Field/k_dungeon\.c$", func="K_FldDungeon_RollFloorEffect")
rule("fldfloor-local", "cmp", "fldfloor", "K_FldDungeon_GetExpMultiplier's `floorEffect` local (FldDungeon::floorEffect, or 0 without a dungeon task): 1 and 3 double the experience",
     names=["floorEffect"], files=r"^src/Kosaka/Field/k_dungeon\.c$", func="K_FldDungeon_GetExpMultiplier")
rule("fldenemy-cmp", "cmp", "fldenemy",
     "FldUnit::enemyKind of an enemy unit (gFldUnitsEc[..]): the kind K_FldUnit_CreateEnemy / CreateReaper wrote; the field AI branches on it",
     names=["enemyKind"], files=r"^src/(Kosaka/Field/k_unit|Yajima/y_stparts|Yajima/y_misc)\.c$")
rule("fldenemy-assign", "assign", "fldenemy", "the stores of enemyKind: K_FldUnit_CreateEnemy (from the encounter kind) and K_FldUnit_CreateReaper (4)",
     names=["enemyKind"], files=KF_UNIT)
rule("fldenemy-local", "cmp", "fldenemy", "locals that copy enemyKind (`kind = gFldUnitsEc[..].enemyKind` / `unit->enemyKind`) in the think procs and K_FldUnit_CreateEcModels' symbol switch",
     names=["kind"], files=r"^src/(Kosaka/Field/k_unit|Yajima/y_stparts)\.c$",
     func="Y_StParts_UpdateEnePursuitMode|FUN_0044f300|Y_StParts_DetectParty|K_FldUnit_CreateEcModels")
rule("fldenemy-radius-row", "index", "fldenemy", "gUnitRadiusTable[enemyKind]: the enemy think procs that read the normal enemy's row (radius, sight fov and distance) by index",
     names=["gUnitRadiusTable"], files=r"^src/Yajima/y_stparts\.c$")
rule("fldencount-assign", "assign", "fldencount", "K_Encount_PickEnemyEncounter's `kind`: the rate bucket the pick came from (rates[0] -> 1, rates[1] -> 2, rates[2] / floor effect 3 -> 4)",
     names=["kind"], files=r"^src/Kosaka/Field/k_fldCamera\.c$", func="K_Encount_PickEnemyEncounter")
rule("fldencount-switch", "cmp", "fldencount", "K_FldUnit_CreateEnemy's `switch (mode)` over the high half of the encounter word (the same kinds; any other aborts)",
     names=["mode"], files=KF_UNIT, func="K_FldUnit_CreateEnemy")
rule("fldphase-assign", "assign", "fldphase", "the writes of K_Field_UpdateRootTask to the script phase (states 3 / 5 / 8 / 11 / 15)",
     names=["sFieldScriptPhase"], files=r"^src/Kosaka/Field/k_field\.c$")
rule("fldcamtype-cmp", "cmp", "fldcamtype", "K_FldCamera_SetType's test of the type it just stored (types 3 and 4 sample the camera curve)",
     names=["type"], recv=r"fldCamera->$", files=r"^src/Kosaka/Field/k_fldCamera\.c$", func="K_FldCamera_SetType")
rule("fldcamtype-switch", "switchexpr", "fldcamtype", "the camera type switches of K_FldCamera_RestoreCmr / FldCamera_ApplyCmr / K_FldCamera_ApplySceneCameraResource (0 and 5 re-aim with rotation 0, 2 tracks the frame)",
     switchexprs=[r"\(\(FldCamera\*\)\w+->workData\)->type"], files=r"^src/Kosaka/Field/k_fldCamera\.c$")
rule("fldcamtype-update", "cmp", "fldcamtype", "FldCamera_UpdateFieldCameraControlerTask (k_fldFilter.c): types 1 and 4 do nothing, 0 / 2 / 5 follow the player (type 2 also looks at the frame)",
     names=["type"], recv=r"work->$", files=r"^src/Kosaka/Field/k_fldFilter\.c$", func="FldCamera_UpdateFieldCameraControlerTask")
rule("fldevent-cmp", "cmp", "fldevent", "FldEvent::eventType: the switch of K_FldEvent_UpdateFldEventTask (the field's event machine)",
     names=["eventType"], recv=r"work->$", files=r"^src/Kosaka/Field/k_event\.c$", func="K_FldEvent_UpdateFldEventTask")
rule("fldevent-assign", "assign", "fldevent", "the stores to the same state word (each case names its successor)",
     names=["eventType"], recv=r"work->$", files=r"^src/Kosaka/Field/k_event\.c$", func="K_FldEvent_UpdateFldEventTask")
rule("fldbtleff-index", "index", "fldbtleff", "Field::battleEffectTasks[N]: the effect task of the N-th 'DNG_BTL' effect (btl_eff.pac): each use is read from the code that starts it",
     names=["battleEffectTasks"])
rule("fldbtleff-call", "call", "fldbtleff", "K_FldFrame_QueueEplSound(task, value, ..): `value` is the index K_FldFrame_UpdateEplDelayTask hands to battleEffectTasks[]",
     calls=[("K_FldFrame_QueueEplSound", 1)])
rule("fldmovepoint-cmp", "cmp", "fldmovepoint", "FldFrameMovePoint::kind of the mover's queue (points[i].kind) in K_FldFrame_UpdateCollisMoverTask and the queue functions",
     names=["kind"], recv=r"points\[[^\]]*\]\.$", files=r"^src/Kosaka/Field/k_fldFrame\.c$")
rule("fldmovepoint-assign", "assign", "fldmovepoint", "the stores of the queue functions (K_FldFrame_AddMovePoint 0, AddWaitPoint 1, AddTurnPoint 2)",
     names=["kind"], recv=r"points\[[^\]]*\]\.$", files=r"^src/Kosaka/Field/k_fldFrame\.c$")
rule("dungeoncell-open", "flagbits", "dungeoncellopen",
     "FieldDungeonCell::connections: the open sides of a generated floor cell (1 up / 2 left / 4 down / 8 right: the direction codes 1..4 of the follower and enemy path code map to the bits)",
     member="connections", files=r"^src/Yajima/y_(stparts|misc)\.c$")
rule("dungeoncell-pattern", "cmp", "dungeoncellpattern", "FieldDungeonCell::patternId of a placed cell: the stairs block (8) and the exit pattern the path code refuses (4)",
     names=["patternId"], files=r"^src/(Yajima/y_(stparts|misc)|Kosaka/Field/k_dungeon)\.c$")   # R5-E2: k_dungeon.c counts / tests the same cells

rule("fldmajor-range", "bound", "fldmajorrange",
     "both ends of a major id range test (`majorId >= 21 && majorId <= 28`): the generated floors of the Journey's blocks / the Answer's blocks / the boss rooms. "
     "Only the spellings whose two ends both have a name (a `>= 0x14` or `< 0x1d` end has none); w4-kfld, medium",
     names=["majorId", "fldMajorId", "fldMajor", "major"], files=r"^src/Kosaka/(Field/k_fldrc|k_spipe|Field/k_sceneDraw)\.c$")

# ------------------------------------------------------------------------------------------------ field followers (enums-4: yaj, kos)
Y_MISC = r"^src/Yajima/y_misc\.c$"
rule("fldparty-spread", "cmp", "fldpartyspread", "K_Cmd_SET_PARTY_SPREAD_OUT's `value == 0`: the FIELD.BF order scripts pair cmd 287 value 0 with the HUKA_GATHER / MITSURU_GATHER messages and 1 with the *_DISPERSION ones",
     names=["value"], files=r"^src/Kosaka/k_command\.c$", func="K_Cmd_SET_PARTY_SPREAD_OUT")
rule("fldparty-combat-cmp", "cmp", "fldpartycombat", "YUnitWork::unk_1216 of a follower: 0 engages anything in sight (the order's GO_BATTLE), non-zero is the avoid-combat setting",
     names=["unk_1216"], files=Y_MISC)
rule("fldparty-combat-assign", "assign", "fldpartycombat", "the default combat order DAT_007cdb10 = 1 at floor init (the NO_BATTLE value)",
     names=["DAT_007cdb10"], files=Y_MISC)
rule("yfollower-mode-cmp", "cmp", "yfollowermode",
     "the follower's mode byte (`unk_01` of the follower's YUnitWork) in y_misc.c: Y_Misc_UpdateNpcThinkProcTask switches on it (the enemy modes of y_stparts.c are another meaning of the byte)",
     names=["unk_01"], files=Y_MISC)
rule("yfollower-mode-assign", "assign", "yfollowermode", "the stores to the same byte (create, inactive, solo battle, FUN_0043c7a0's `value` parameter is a call rule)",
     names=["unk_01"], files=Y_MISC)
rule("yfollower-mode-call", "call", "yfollowermode", "second argument of FUN_0043c7a0(slot, mode): sets a follower's mode and resets its sub-states",
     calls=[("FUN_0043c7a0", 1)], files=r"^src/Yajima/y_(misc|stparts)\.c$")
rule("yfollower-mode-get", "getcmp", "yfollowermode", "Y_Misc_GetUnitThinkMode(row) of a party row: the follower mode (unk_01 for genus 0)",
     getters=["Y_Misc_GetUnitThinkMode"], files=Y_MISC)
rule("yreport-assign", "assign", "yreportproc", "Y_StParts_RequestReport* store the member script's procedure index (party_end_gather, report_find_stair, ..)",
     names=["scriptProcIndex"], files=r"^src/Yajima/y_stparts\.c$")
rule("yreport-cmp", "cmp", "yreportproc", "Y_Misc_UpdateFollowerReport: the report procedures that need the field players alive (end gather, find stair, find escape) and the end-gather special cases",
     names=["scriptProcIndex"], files=Y_MISC)
rule("yaid-call", "call", "yaidkind", "second argument of FUN_00457340(slot, kind, target): the aid a follower starts (cure itself, cure a member, revive)",
     calls=[("FUN_00457340", 1)], files=r"^src/Yajima/y_stparts\.c$")
rule("yaid-get", "getcmp", "yaidkind", "FUN_00457390(slot) returns YUnitWork::aidKind: the aid helpers count the members already giving a cure (3) or a revive (4) to the same target",
     getters=["FUN_00457390"], files=r"^src/Yajima/y_stparts\.c$")
rule("ydirection-cmp", "cmp", "ydirection", "YUnitWork::direction of a follower / enemy walking the cells of a generated floor: the left-hand / right-hand / straight rule switches on the current direction",
     names=["direction"], recv=r"work->$", files=r"^src/Yajima/y_(misc|stparts)\.c$")
rule("ydirection-assign", "assign", "ydirection", "the stores to the same field (the picked direction)",
     names=["direction"], recv=r"work->$", files=r"^src/Yajima/y_(misc|stparts)\.c$")
rule("ydirection-ret", "ret", "ydirection", "the results of the four Pick*Direction functions of the follower walk (left-hand, right-hand, straight-then-right, straight-then-left): the first open direction, 0 for none (0 has no name)",
     files=Y_MISC, func="Y_Misc_PickFollowerDirectionLeftHand|Y_Misc_PickFollowerDirectionRightHand|Y_Misc_PickFollowerDirectionStraightThenRight|FUN_00432bb0")
rule("ydirection-result", "assign", "ydirection", "Y_Misc_FindFollowerUnvisitedDirection's `result`: the first neighbour with visit[] == 0 behind an open connection bit (0 when none)",
     names=["result"], files=Y_MISC, func="Y_Misc_FindFollowerUnvisitedDirection")
rule("yskill-id", "cmp", "skill",
     "the skill id a follower looks for in the member's skill list (datPersonaGetSkillsByPcId): Dia .. Mediarahan (FUN_0043a9d0), Posumudi / Amrita (Y_Misc_ChooseFollowerCureSkill), "
     "Recarm / Samarecarm (Y_Misc_ChooseFollowerReviveSkill); `best` keeps the chosen skill id",
     names=["id", "best"], files=Y_MISC, func="FUN_0043a9d0|Y_Misc_ChooseFollowerCureSkill|Y_Misc_ChooseFollowerReviveSkill")
rule("mtscene-ease-switch", "cmp", "mtsceneease", "the ease switches of the resource mover / rotator (res->moveFlag copied to `ease`, res->rotMode): 0 linear, 1..5 through MT_Scene_EvalEasing",
     names=["ease", "rotMode"], files=r"^src/Scene/mt_sceneFunc\.c$")
rule("mtscene-ease-bound", "bound", "mtsceneease", "MT_Scene_EvalEasing asserts easeMode < 6: the table has six rows", names=["easeMode"], files=r"^src/Scene/mt_sceneFunc\.c$")
rule("mtscene-ease-call", "call", "mtsceneease", "the ease argument of MT_Scene_BeginResRotate / BeginResRotateById / BeginResTimedMoveById",
     calls=[("MT_Scene_BeginResRotate", 3), ("MT_Scene_BeginResRotateById", 3), ("MT_Scene_BeginResTimedMoveById", 3)])
rule("adminiseq-call", "call", "adminiseq", "first argument of adminiChangeSeq: the AdminiSeqId (Y_Misc_ScrCmd_CALL_LMAP's 4 is the map sequence whose call / exit / check slots are Y_Misc_SeqCallMap / SeqExitMap / SeqCheckMap)",
     calls=[("adminiChangeSeq", 0)], files=Y_MISC)
rule("adminiseq-comu-call", "call", "adminiseq", "adminiChangeSeq argument 0 selects the field map request (ComuFieldSeqReq) or field event request (ComuTimerSeqReq)",
     calls=[("adminiChangeSeq", 0)], files=r"^src/(comuTimerSequence|comuFunction|datCalendar)\.c$")

# Calendar, social links and battle formulas (enums-7: r2-calgd).
rule("datscriptterm-call", "call", "datscriptterm", "datScriptEvalTerm dispatches its first argument as the formula term; argument 1 is specific to the term",
     calls=[("datScriptEvalTerm", 0)], files=r"^src/Main/Battle/Data/dat(Calc|Script)\.c$")
rule("datscriptterm-cmp", "cmp", "datscriptterm", "datScriptEvalTerm's switch and its shared source/target element-rate branch use the same term selector",
     names=["term"], files=r"^src/Main/Battle/Data/datScript\.c$", func="datScriptEvalTerm")
rule("comueventno-assign", "assign", "comueventno", "the named calendar steps write the event number of ComuTimerSeqReq or return it through comuTimerFindSchoolSceneEvent; the disc events and date/class tables establish the roles",
     names=["eventId"], files=r"^src/comuTimerSequence\.c$", recv=r"^(?:req\.)?$",
     func=("comuTimerStep(StartInvitation|AsaHolidayHidukeMessage|AsaHolidayMeeting|AppointmentCancelEvent|AsaStoryEvent|AsaSchoolHidukeMessage|HiruSasoi)"
           "|comuTimerFindSchoolSceneEvent|FUN_003(bf950|bffa0|c03f0|c09a0)"))
rule("comuflagbank-link-call", "call", "comuflagbank", "the link index plus the named flag bank is argument 0 at the social link and talk-icon flag APIs",
     calls=[(f, 0) for f in ("datGetFlag", "datIsFlagSet", "datSetFlag", "datSetFlagOn", "datClearFlag")],
     files=r"^src/(Main/g_data|comuFunction|Kosaka/Field/k_fldFBN)\.c$",
     arglit=r"\s*(?:socialLink|linkId|resource->talkB->iconFlag)\s*\+\s*(?P<literal>0[xX][0-9a-fA-F]+|[0-9]+)\s*")

# ------------------------------------------------------------------------------------------------ camp menu (enums-5: w5-camp)
CAMP_REQ_FUNCS = "h_campRequestRootMenuTransition|h_campRequestMenuTransition|FUN_00122710"
rule("campmenupage-call", "call", "campmenupage",
     "`command` argument of h_campRequestRootMenuTransition / h_campRequestMenuTransition / FUN_00122710 (the page tasks' requests): the id of the page to open; the "
     "(target, current) pairs of exactly these ids select the animation files of the root transition table (w5rev-camp checked the 17 ids against the dispatch table)",
     calls=[("h_campRequestRootMenuTransition", 1), ("h_campRequestMenuTransition", 1), ("FUN_00122710", 1)], files=r"^src/Camp/")
rule("campmenupage-command", "cmp", "campmenupage",
     "the `switch (command)` of the three request functions: one case per target page, the same ids the callers pass",
     names=["command"], files=r"^src/Camp/h_camp\.c$", func=CAMP_REQ_FUNCS)
rule("campmenupage-current", "cmp", "campmenupage",
     "h_campRequestRootMenuTransition's `secondary = work->page`: the current page, switched on to pick the transition (each request stores `work->page = command` last)",
     names=["secondary"], files=r"^src/Camp/h_camp\.c$", func="h_campRequestRootMenuTransition")
rule("campmenupage-panel", "cmp", "campmenupage",
     "the kani / panel control requests keep the current page in the word at +0xc (CampMenuWork::timer seen through h_campRequestMenuTransition, "
     "CampPanelTransitionWork::unused_0c in FUN_00122710) and switch on it; the request stores the command there last",
     names=["timer", "unused_0c"], recv=r"work->$", files=r"^src/Camp/h_camp\.c$", func="h_campRequestMenuTransition|FUN_00122710")
rule("campmenupage-reset", "assign", "campmenupage", "h_campCreateMenuTask starts the page at 0 (closed)",
     names=["page"], recv=r"work->$", files=r"^src/Camp/h_camp\.c$")
rule("campsystemrow-cmp", "cmp", "campsystemrow",
     "CampSystemMenuWork::selectedRow: the root switch maps rows 0 / 1 / 2 / 3 / 4 to Calendar / Quest / Fusion Spells / Old Documents / Config and 5 asks for the "
     "back-to-title confirmation (w5rev-camp, from the state each row enters); the Answer's Up / Down handlers keep the cursor on rows 4 and 5",
     names=["selectedRow"], recv=r"work->$", files=r"^src/Camp/_h_camp_system\.c$")
rule("campsystemrow-assign", "assign", "campsystemrow", "the stores to the same field (the wrap-around of the cursor, the Answer's start row 4)",
     names=["selectedRow"], recv=r"work->$", files=r"^src/Camp/_h_camp_system\.c$")
rule("campconfigrow-cmp", "cmp", "campconfigrow",
     "CampSystemMenuWork::configRow == 7 is the CONFIRM branch of the Config page; rows 0..6 index optionValues[] (the seven FLG_OPT_* flags)",
     names=["configRow"], recv=r"work->$", files=r"^src/Camp/_h_camp_system\.c$")
rule("campconfigrow-assign", "assign", "campconfigrow", "the stores to the same field (the cursor wraps from the first row to CONFIRM)",
     names=["configRow"], recv=r"work->$", files=r"^src/Camp/_h_camp_system\.c$")
rule("campfrcmd-status", "cmp", "campfrcmd",
     "h_campFrStatusUpdatePartyStatusRootTask: `status` is the result of FUN_00166c00 / FUN_00167f30, the command word of the member status / persona draw task "
     "(-1 close, 1 swap the member status and persona pages, 2 next member, 3 previous member); the root's case 2 and case 3 act on exactly these",
     names=["status"], files=r"^src/Camp/_h_camp_fr_status\.c$", func="h_campFrStatusUpdatePartyStatusRootTask")
rule("campfrcmd-assign", "assign", "campfrcmd",
     "the stores of the two draw tasks' pad handling (h_campFrStatusUpdatePartyStatusDrawTask state 3, h_campFrStatusUpdatePersonaDrawTask state 2): Circle closes, Right / Left "
     "swaps the page, R1 next member, L1 previous member (w5rev-camp, mechanically)",
     names=["command"], recv=r"work->$", files=r"^src/Camp/_h_camp_fr_status\.c$",
     func="h_campFrStatusUpdatePartyStatusDrawTask|h_campFrStatusUpdatePersonaDrawTask")

# ------------------------------------------------------------------------------------------------ opening / ending, memory card, command lists (enums-5: w5-op)
NM_FILES = r"^src/(nmCmdList|nmSequence)\.c$"
rule("nmcmdflag-mgr", "flagbits", "nmcmdflag",
     "NmManager::flags through the `mgr` local of nmCmdList.c / nmSequence.c (nmCmdListCreate): every bit's setter, clearer and reader is a function of nmCmdList.c (the header's per-bit comments; w5-op, reviewed)",
     recv=r"mgr->$", files=NM_FILES)
rule("nmcmdflag-ctx", "flagbits", "nmcmdflag", "the same word through `nmContextManager(ctx)->flags` (the getters, the lock / unlock pair, the open and close requests)",
     recv=r"nmContextManager\(\w+\)->$", files=NM_FILES, callchain=True)
rule("nmcmdflag-local", "flagbits", "nmcmdflag", "locals that copy NmManager::flags (`flags = mgr->flags` / `nmContextManager(ctx)->flags`) in the input, status and request functions",
     recv=r"^$", files=r"^src/nmCmdList\.c$", func="nmCmdListUpdateInput|nmCmdListGetStatus|nmCmdListRequestOpen|nmCmdListRequestClose")
rule("nmcmdflag-call", "call", "nmcmdflag", "second argument of nmCmdListAddFlags: bits OR-ed into NmManager::flags (the Velvet Room root list and the shop menu add the horizontal layout)",
     calls=[("nmCmdListAddFlags", 1)])
rule("nmcmdstate-cmp", "cmp", "nmcmdstate", "NmManager::state: the switch of nmCmdListUpdateFade (hidden, the two fades and their starts, shown)",
     names=["state"], recv=r"mgr->$", files=NM_FILES)
rule("nmcmdstate-assign", "assign", "nmcmdstate", "the stores to the same word (nmCmdListApplyRequests starts a fade, nmCmdListUpdateFade steps the machine, nmCmdListCreate starts hidden)",
     names=["state"], recv=r"mgr->$", files=NM_FILES)
rule("nmcmdupdate-getcmp", "getcmp", "nmcmdupdate",
     "the result of nmCmdListUpdate tested by its callers (the Fcl shop, the Velvet Room pickers): 2 = closed, 3 = closed after the finish request; no list of the tree is modal "
     "(every nmCmdListCreate passes flags 0), so the result is never a confirmed node id",
     getters=["nmCmdListUpdate"], files=r"^src/(Event/Fcl/\w+|mc)\.c$")
rule("nmmeswin-cmp", "cmp", "nmmeswin", "NmMesWindow::openState in nmCmdList.c: nmMesWindowUpdateCurrent's switch and the tests of the message window API",
     names=["openState"], files=r"^src/nmCmdList\.c$", recv=r"(win|record|gFclMiscHandles\[\d+\])(->|\.)$")
rule("nmmeswin-assign", "assign", "nmmeswin", "the stores to the same field (request / open / close)",
     names=["openState"], files=r"^src/nmCmdList\.c$", recv=r"(win|record|gFclMiscHandles\[\d+\])(->|\.)$")
rule("mcmsg-call", "call", "mcmsg",
     "second argument of mcShowMessage(task, messageId): a row of the window's message table gMcMenuRows (29 rows at 0x006b3e00, texts read from the executable by w5rev-op)",
     calls=[("mcShowMessage", 1)])
rule("mcop-call", "call", "mcop", "second argument of mcStartOperation(work, operation)", calls=[("mcStartOperation", 1)], files=r"^src/mc\.c$")
rule("mcop-cmp", "cmp", "mcop", "McWindowWork::operation: the switches of mcStartOperation and mcStepOperation (0 check the card, 1 prepare the slot, 2 save, 3 load)",
     names=["operation"], recv=r"work->$", files=r"^src/mc\.c$")
rule("mcmsgkind-getcmp", "getcmp", "mcmsgkind", "mcMenuRowKind(row): the low half of the row's info word (0 no input, 1 Cross answers, 2 Yes / No)",
     getters=["mcMenuRowKind"], files=r"^src/mc\.c$")
rule("mcmsgkind-switch", "switchexpr", "mcmsgkind", "mcStepMessageNode's switch over the row's kind", switchexprs=[r"mcMenuRowKind\([^()]*\)"], files=r"^src/mc\.c$")
rule("mcwin-bits", "flagbits", "mcwin",
     "McWindowWork::flags: shown (mcUpdateProcTask), save mode (mcCreateProcTask: mode == 1), the first panel-stream pass (mcUpdateProcDrawTask), saved (the finished save phase), "
     "and the two five-frame fades of the window (mcUpdateWindowSequence / mcUpdateProcTask)",
     recv=r"work->$", files=r"^src/mc\.c$", func="mcUpdateWindowSequence|mcUpdateProcTask|mcUpdateProcDrawTask|FUN_0041ff50|mcCreateProcTask")
rule("oproot-cmp", "cmp", "oproot", "OpRootWork::mode: opRootUpdateMode is `switch (work->mode)` over exactly the 19 modes 0..18; the other tests are the state checks of the menu helpers",
     names=["mode"], recv=r"(work|root)->$", files=r"^src/Main/OpEd/op_root\.c$")
rule("oproot-assign", "assign", "oproot", "the stores to the same word (each mode names its successor; the helpers opRootStartLoadGame / opRootStartConfigMenu / opRootEnterMainMenu / opRootEnterGameSelectMenu / opRootRestartOpening set theirs)",
     names=["mode"], recv=r"(work|root)->$", files=r"^src/Main/OpEd/op_root\.c$")
rule("opwait-bits", "flagbits", "opwait", "OpWaitWork::flags of the title wait scene (active, meshes, timer running, intro sweep)",
     recv=r"(work|sOpWait)->$", files=r"^src/Main/OpEd/op_wait\.c$")
rule("opwait-local", "flagbits", "opwait", "opWaitStop's `flags = sOpWait->flags & ~1` local", recv=r"^$", files=r"^src/Main/OpEd/op_wait\.c$", func="opWaitStop")
rule("opmenu-bits", "flagbits", "opmenu", "OpMenuWork::flags of the title menu (active, entrance slide-in, intro lockout, main list shown)",
     recv=r"(work|sOpMenu)->$", files=r"^src/Main/OpEd/op_menu\.c$")
rule("oplogo-cmp", "cmp", "oplogo", "OpLogoWork::phase: the logo fades in, is held and fades out (opLogoUpdate's two switches)",
     names=["phase"], files=r"^src/Main/OpEd/op_logo\.c$")
rule("oplogo-assign", "assign", "oplogo", "the stores to the same field", names=["phase"], files=r"^src/Main/OpEd/op_logo\.c$")
rule("edscrollcmd-switch", "cmp", "edscrollcmd", "the command byte of the credits stream: edScrollUpdate's switch on edScrollPeekCommand() and the stream offset helper's switch",
     names=["type", "command"], files=r"^src/Main/OpEd/ed_scroll\.c$", func=r"edScrollUpdate|edScrollAdvanceCommand|FUN_\w+")
rule("edscrollflag-bits", "flagbits", "edscrollflag", "EdScrollListWork::flags (running, stream finished, final line registered)",
     recv=r"work->$", files=r"^src/Main/OpEd/ed_scroll\.c$")
rule("edsrmode-cmp", "cmp", "edsrmode", "EdResTailWork::mode: edSrUpdate's switch (through the `state` copy) and the stores of the mode machine",
     names=["state"], files=r"^src/Main/OpEd/ed_sr\.c$", func="edSrUpdate")
rule("edsrmode-assign", "assign", "edsrmode", "the stores to the same field", names=["mode"], recv=r"work->$", files=r"^src/Main/OpEd/ed_sr\.c$")
BRP_FILE = r"^src/Main/OpEd/brp_seq\.c$"
rule("brpstate-cmp", "cmp", "brpstate", "BrpSeqWork::state: brpSeqUpdate's switch and brpSeqNextStage's `state` copy (stat gains, skill learn, skill change, birth, done)",
     names=["state"], recv=r"work->$", files=BRP_FILE)
rule("brpstate-assign", "assign", "brpstate", "the starters' stores (each brpSeqStart* function enters its own stage)", names=["state"], recv=r"work->$", files=BRP_FILE)
rule("brpstate-next", "cmp", "brpstate", "brpSeqNextStage's local `state`: the stage being tested, then the stage to fall through to",
     names=["state"], files=BRP_FILE, func="brpSeqNextStage")
rule("brpstate-next-assign", "assign", "brpstate", "the same local's stores", names=["state"], files=BRP_FILE, func="brpSeqNextStage")
rule("brpflag-bits", "flagbits", "brpflag", "BrpSeqWork::flags through `work` / `gBrpSeqWork`",
     recv=r"(work|gBrpSeqWork)->$", files=BRP_FILE)
rule("brpreward-cmp", "cmp", "brpreward", "BrpSeqWork::rewardKind: the switch of the reward application and the stores of the birth prompt",
     names=["rewardKind"], recv=r"work->$", files=BRP_FILE)
rule("brpreward-assign", "assign", "brpreward", "the stores to the same field", names=["rewardKind"], recv=r"work->$", files=BRP_FILE)
rule("personalearn-cmp", "cmp", "personalearn",
     "DatPersonaLearnEntry::type of a persona's learn table row, directly or through the `kind` local the walkers copy it into: 0 ends the table, 1 is a skill to learn, 4 the birth reward "
     "marker (brpSeqHasBirthReward looks for it); 2 and 3 assert (K_ASSERT(0, 0x4bc / 0x4cc))",
     names=["type", "kind"], files=BRP_FILE,
     func="func_002741f0|func_002743e0|brpSeqCountSkillsToLearn|brpSeqGetLearnEntry|brpSeqCountUpcomingSkills|brpSeqHasBirthReward|brpSeqCollectOwnedAndLearnableSkills")
rule("personalearn-result", "cmp", "personalearn", "the result screen's learn walker (br_root.c): `switch (skill->type)` over the same table rows",
     names=["type"], recv=r"skill->$", files=r"^src/Main/Battle/Result/br_root\.c$")

# ------------------------------------------------------------------------------------------------ message window, panels and font engine (enums-5: w5-itf)
ITF_SRC = r"^src/itfMesManager\.c$"
rule("itfwindow-call", "call", "itfwindow",
     "second argument of itfMesMngChangeWindowType / itfMesMngApplyWindowPreset and the `type` of itfMesBoxSetType: the window type (the script commands and the event / battle windows open type 4; "
     "the Fcl assist window type 5; the popup commands 6 and 7)",
     calls=[("itfMesMngChangeWindowType", 1), ("itfMesMngApplyWindowPreset", 1), ("itfMesBoxSetType", 1)])
rule("itfwindow-cmp", "cmp", "itfwindow",
     "ItfMes::type (`object->type`) and the `type` parameters of the preset / box functions: itfMesMngApplyWindowPreset's switch (types 4..7), itfMesCreateWindowFrame (type -> frame kind), "
     "itfMesBoxSetType (type -> box), the choice and draw switches (w5-itf, reviewed: 4..5 high, 6 medium, 0..3 and 7 low)",
     names=["type"], files=ITF_SRC)
rule("itfwindow-assign", "assign", "itfwindow", "the store of ItfMes::type at the window's creation", names=["type"], files=ITF_SRC)
rule("itfpnl-call", "call", "itfpnl", "first argument of itfPnlRegist2: the frame kind (6 window, 7 label, 9 choice shade, 10 dialog, 11 dialog choice, 12 assist, 13 popup, 14 none)",
     calls=[("itfPnlRegist2", 0)])
rule("itfpnl-cmp", "cmp", "itfpnl", "itfPnlRegist2's switches on the kind (the open / close steps of kinds 10..13, kind 14 has none)",
     names=["kind"], files=r"^src/itfPanel\.c$", func="itfPnlRegist2")
rule("itfpnl-bound", "bound", "itfpnl", "itfPnlRegist2 asserts kind < 0xf (the three retail kind tables have 15 rows)",
     names=["kind"], files=r"^src/itfPanel\.c$", func="itfPnlRegist2")
rule("itfmesflag-bits", "flagbits", "itfmesflag",
     "ItfMes::flags option bits (`object->flags`): each bit's setter and reader is read from the code in itfMesManager.c (the header's per-bit comments; w5-itf, reviewed)",
     recv=r"object->$", files=ITF_SRC)
rule("itfmesflag-local", "flagbits", "itfmesflag", "the `flags` local that copies ItfMes::flags in itfMesDraw / the page builder",
     recv=r"^$", files=ITF_SRC, func="itfMesDraw|itfMesUpdateFrames")
rule("itfmesflag-call", "call", "itfmesflag",
     "bits handed to itfMesMngSetFlagBits / itfMesMngClearFlagBits (the mask for outside callers is 0xffff0000) and to nmMesWindowSetCurrentMesFlags / nmMesWindowClearCurrentMesFlags "
     "(which forward them): the presets of window types 4..7 and the event, shop and Fcl message code",
     calls=[("itfMesMngSetFlagBits", 1), ("itfMesMngClearFlagBits", 1), ("nmMesWindowSetCurrentMesFlags", 0), ("nmMesWindowClearCurrentMesFlags", 0)])
rule("itfrowstate-cmp", "cmp", "itfrowstate",
     "ItfMesRow::state (`row->state`): itfMesMngRequestMessage sets 1, itfMesUpdateRow sets -1 after the last page, the popup command sets -2 while it waits for the close, the commands reset it to 0; "
     "evtMessageWindowUpdate waits for `itfMesMngGetRowState < 0`",
     names=["state"], recv=r"row->$", files=ITF_SRC)
rule("itfrowstate-assign", "assign", "itfrowstate", "the stores to the same field", names=["state"], recv=r"row->$", files=ITF_SRC)
rule("itfchoicestate-cmp", "cmp", "itfchoicestate",
     "ItfMesSelection::state: itfMesMngOpenChoice sets 1, itfMesUpdateChoice moves 1 -> 2 -> 3 (confirmFade 0x80 .. 0) -> 4 (scrolls the window back) -> -1; the script commands reset it to 0",
     names=["state"], recv=r"selection->$", files=ITF_SRC)
rule("itfchoicestate-assign", "assign", "itfchoicestate", "the stores to the same field", names=["state"], recv=r"selection->$", files=ITF_SRC)
rule("itfvar-call", "call", "itfvar", "the `format` argument of itfMesMngSetVariable(window, slot, value, format) and nmMesWindowSetCurrentValue(slot, value, format): 0 is the decimal number",
     calls=[("itfMesMngSetVariable", 3), ("nmMesWindowSetCurrentValue", 2)])
rule("itfvar-switch", "cmp", "itfvar", "itfMesMngSetVariable's `switch (format)`: decimal text, item / skill / arcana / character name, decorated number, raw value, the tables 6 / 7 / 9",
     names=["format"], files=ITF_SRC, func="itfMesMngSetVariable")
rule("itfclub-bound", "bound", "itfclub", "itfMesCmdInsertClubName asserts the club id < 7 (sItfMesClubNames has 7 rows)",
     names=["place"], files=r"^src/frTagTable\.c$", func="itfMesCmdInsertClubName")
rule("frstate-bits", "flagbits", "frstate", "gFrFontStateFlags: the bits the tag handlers leave during a text build (set by the handlers, read through frFontMaskFlags)",
     member="gFrFontStateFlags", recv=r"^$")
rule("frstate-call", "call", "frstate", "the mask argument of frFontMaskFlags: the state bits the caller asks about (3 = end | no label, 0xc0 = the two auto advance bits)",
     calls=[("frFontMaskFlags", 0)])
rule("frstate-row", "flagbits", "frstate", "ItfMesRow::flags is `frFontMaskFlags(3)` (end and no-label bits) in itfMesBuildPageText",
     recv=r"row->$", files=ITF_SRC, func="itfMesBuildPageText")
rule("frstate-local", "flagbits", "frstate", "itfMesBuildPageText's `fontFlags = frFontMaskFlags(0xc0)` local", member="fontFlags", recv=r"^$", files=ITF_SRC, func="itfMesBuildPageText")
rule("frglyph-bits", "flagbits", "frglyph", "gFrFontGlyphFlags: the glyph defaults the text builders and tag handlers read (frFontCreateGlyphNode copies them into glyph->flags)",
     member="gFrFontGlyphFlags", recv=r"^$")
rule("frglyph-call", "call", "frglyph", "the bits handed to frFontSetFlagBits / frFontClearFlagBits (1 proportional, 2 fixed pitch, 0x80 choice action, 0x100 no voice)",
     calls=[("frFontSetFlagBits", 0), ("frFontClearFlagBits", 0)])
rule("fralign-call", "call", "fralign", "the `alignFlags` argument of frFontDrawText / frFontDrawTextSpaced / frFontDrawTextWidthScaled (_frFontEx.c: bit 2 right, 4 bottom, 8 centre x, 0x10 middle)",
     calls=[("frFontDrawText", 7), ("frFontDrawTextSpaced", 7), ("frFontDrawTextWidthScaled", 7)])
rule("fralign-bits", "flagbits", "fralign", "the three draw functions' own tests of alignFlags", member="alignFlags", recv=r"^$", files=r"^src/_frFontEx\.c$")
rule("freffect-glyph", "cmp", "freffect", "glyph->effect in frFontStepNodeIntensity: effect 1 shifts the glyph vertically while it appears, 0 is no effect",
     names=["effect", "previousEffect"], files=r"^src/_frFont\.c$", func="frFontStepNodeIntensity")
rule("freffect-type", "assign", "freffect", "frFontFadeNodes fades the glyphs whose effect is 2 (alpha -8 per frame, moved down): its local `type`",
     names=["type"], files=r"^src/_frFont\.c$", func="frFontFadeNodes")
rule("frwait-cmp", "cmp", "frwait", "the line command tokens (FrFontLineLayout::commandOwner / commandPending) the font loops switch on: tags 0x14 / 0x15 / 0x46 / 0x47 with two units, 0x17 with one",
     names=["commandOwner", "commandPending"], recv=r"(line|previousLine)->$", files=r"^src/_frFont\.c$")

# ------------------------------------------------------------------------------------------------ enums-6 (w6-sys, w6-mdl, w6-eff)
MC_STEPS = "H_Memcard_StepSave|H_Memcard_StepLoad|H_Memcard_StepSlotScan|H_Memcard_StepBootAreaCheck|H_Memcard_StepSlotAreaCheck|H_Memcard_CheckCard"
MC_FILE = r"^src/Kernel/h_memcard\.c$"
rule("memres-ret", "ret", "memres",
     "the return values of the six step functions (every one ends with `return 0` while its command runs, `return 100` when it finished; the negative values are the error classes mc.c / "
     "datCalendar.c switch on)", files=MC_FILE, func=MC_STEPS, signed=True)
rule("memio-cmp", "cmp", "memio",
     "`result` is the raw libmc2 result (u32, low 16 bits) of the finished command: the step functions switch on it (0x2 no file, 0x11 exists, 0x1c no space, 0x2f unformatted, 0x9001 / 0x9003 card states)",
     names=["result", "cardCode"], files=MC_FILE, func=MC_STEPS)
rule("memsave-cmp", "cmp", "memsave", "H_Memcard_StepSave's `switch (sMemcardSeqMode)` over its 14 states (the other steps reuse the word with their own numbering)",
     names=["sMemcardSeqMode"], files=MC_FILE, func="H_Memcard_StepSave")
rule("memsave-assign", "assign", "memsave",
     "the stores of H_Memcard_StepSave (each state names its successor), H_Memcard_BeginSave (state 0) and the two answer setters (9 after the overwrite answer, 4 after the format answer)",
     names=["sMemcardSeqMode"], files=MC_FILE, func="H_Memcard_StepSave|H_Memcard_BeginSave|H_Memcard_SetSeqMode9|H_Memcard_SetSeqMode4")
rule("memfile-cmp", "cmp", "memfile", "H_Memcard_StepSave's `switch (sMemcardFileKind)` / `== 2` test: the three files of a save folder (data, icon.ico, icon.sys)",
     names=["sMemcardFileKind"], files=MC_FILE, func="H_Memcard_StepSave")
rule("memfile-assign", "assign", "memfile", "H_Memcard_BeginSave starts with the save data file", names=["sMemcardFileKind"], files=MC_FILE, func="H_Memcard_BeginSave")
rule("memfree-bound", "bound", "memfree", "`sMemcardInfo[2] >= 0x4e` in the boot and slot area checks: 78 KB free are needed (the retail text of the capacity message says 78KB)",
     names=["sMemcardInfo[2]"], files=MC_FILE)
MC_CALLERS = "mcStepCheckOperation|mcStepPrepareSlotOperation|mcStepSaveOperation|mcStepLoadOperation"
rule("memres-switch", "switchexpr", "memres",
     "mc.c's four operation steppers switch on the result of the step function they poll (`switch (status = H_Memcard_StepSave())`, `switch (H_Memcard_CheckCard())`)",
     switchexprs=[r"(?:\w+\s*=\s*)?H_Memcard_(?:Step\w+|CheckCard)\(\)"], files=r"^src/mc\.c$", signed=True)
rule("memres-cmp", "cmp", "memres", "the local that holds the step result in the same functions (`result` / `status` / `error`)",
     names=["result", "status", "error"], files=r"^src/mc\.c$", func=MC_CALLERS, signed=True)
rule("memres-cmp-seq", "cmp", "memres", "mcUpdateWindowSequence's `status = H_Memcard_CheckCard()` switch (`result` there is mcStepOperation's own result)",
     names=["status"], files=r"^src/mc\.c$", func="mcUpdateWindowSequence", signed=True)
rule("memres-assign", "assign", "memres", "mcStepSaveOperation forwards the question results to its second switch (`status = 1` / `= 2`)",
     names=["status"], files=r"^src/mc\.c$", func="mcStepSaveOperation")

HSND_SRC = r"^src/h_snd\.c$"
rule("hsndbank-call", "call", "hsndbank",
     "the bank slot argument of the SE API: H_Snd_PlaySeCue(bank, cue, variant, pan), H_Snd_LoadBankFile / H_Snd_LoadBankFromMemory / H_Snd_IsBankSlotReady(bankSlot), H_Snd_StopSeCue(bankSlot, cue): "
     "slot 0 holds the common SE bank (kwlnRootCreateTask loads file 1, comse), slot 1 the battle SE bank (file 2, bse), slot 2 the in-memory skill SE banks of btlSoundUpdateSkillSEPacket",
     calls=[("H_Snd_PlaySeCue", 0), ("H_Snd_LoadBankFile", 0), ("H_Snd_LoadBankFromMemory", 0), ("H_Snd_IsBankSlotReady", 0), ("H_Snd_StopSeCue", 0)])
rule("hsndchannel-call", "call", "hsndchannel",
     "the channel argument of H_Snd_PlayFile / H_Snd_IsAuxStreamActive / H_Snd_StopChannelFade / H_Snd_StopChannel: 0 the BGM channel, 2 the event voice (itfPanel), 3 the event ADX (datCalendar, results), 4 the field ambience",
     calls=[("H_Snd_PlayFile", 0), ("H_Snd_IsAuxStreamActive", 0), ("H_Snd_StopChannelFade", 0), ("H_Snd_StopChannel", 0)],
     files=r"^src/(?!Battle/btlSupport\.c|Graphics/Model/mdlFile\.c)")  # battle voice streams and model cues use channels 3 / 4 for other things
rule("hsndslot-cmp", "cmp", "hsndslot", "HsndSlotWork::state in h_snd.c: hsndSlotUpdate's `switch (slot->state)` and the tests / stores of the two load requests, H_Snd_Init's reset",
     names=["state"], recv=r"(slot->|sSlotWork\[[^\]]*\]\.)$", files=HSND_SRC)
rule("hsndslot-assign", "assign", "hsndslot", "the stores to the same field (init 0, the first update 1, a request 2, the update that starts the load 3, the finished load 1)",
     names=["state"], recv=r"(slot->|sSlotWork\[[^\]]*\]\.)$", files=HSND_SRC)
rule("hsndslot-sndcom", "cmp", "hsndslot", "H_SndCom_IsBankSlotReady and the request / release functions of h_sndcom.c test the decode slot's state against the idle state 1 (the state machine behind it has more states, "
     "only the idle one is named)", names=["state"], recv=r"(slot->|sSndBankSlots\[bankSlot\]\.)$", files=r"^src/h_sndcom\.c$",
     func="H_SndCom_RequestBankFile|H_SndCom_RequestBankMemory|H_SndCom_IsBankSlotReady|H_SndCom_ReleaseBankSlot")
rule("hsndstream-cmp", "cmp", "hsndstream", "HsndStreamTaskWork::state: H_Snd_AfsLoadTaskUpdate's `switch (work->state)` and H_Snd_PollAndDestroyCompletedAfsLoad's test",
     names=["state"], recv=r"work->$", files=HSND_SRC, func="H_Snd_AfsLoadTaskUpdate|H_Snd_PollAndDestroyCompletedAfsLoad")
rule("hsndstream-assign", "assign", "hsndstream", "the stores of H_Snd_AfsLoadTaskUpdate (start -> wait -> done, restart on status 4)",
     names=["state"], recv=r"work->$", files=HSND_SRC, func="H_Snd_AfsLoadTaskUpdate")
rule("hsndfile-assign", "assign", "hsndfile", "H_Snd_LoadBankFromMemory stores 0x3E7 as the slot's file index (no file of the 3-row table)",
     names=["fileIndex"], recv=r"sSlotWork\[[^\]]*\]\.$", files=HSND_SRC, func="H_Snd_LoadBankFromMemory")
rule("hsfdkind-call", "call", "hsfdkind", "the `kind` argument of hsfdAsyncRequest: the reader hsfdAsyncWorkerMain runs (0 RwTextureRead, 1 world stream, 2 clump stream, 7 animation, 8 texture dictionary)",
     calls=[("hsfdAsyncRequest", 0)])
SFD_ENTRY = r"(entry->|sSfdEntries\[[^\]]*\]\.|entries\[[^\]]*\]\.|queueSlot->entry->|next->)$"
rule("hsfdstate-cmp", "cmp", "hsfdstate", "HSfdAsyncEntry::state in h_sfdply.c: hsfdAsyncStepQueue's `switch (entry->state)`, hsfdAsyncTakeResult's `state == 3`, the free-entry tests",
     names=["state"], recv=SFD_ENTRY, files=r"^src/h_sfdply\.c$")
rule("hsfdstate-assign", "assign", "hsfdstate", "the stores to the same field (request 0, queue start 1 / 2, the worker's 3)",
     names=["state"], recv=SFD_ENTRY, files=r"^src/h_sfdply\.c$")
rule("hsfdkind-cmp", "cmp", "hsfdkind", "the `switch (entry->kind)` of hsfdAsyncTakeResult and hsfdAsyncWorkerMain's reader switch",
     names=["kind"], recv=r"(entry|queueSlot->entry)->$", files=r"^src/h_sfdply\.c$")
rule("hsfdid-call", "call", "hsfdid", "the `movieId` argument of H_SfdPlay_CreateTask (op_root.c alternates ids 0x23 and 1: the two title movies P3CTOP2 and P3CTOP)",
     calls=[("H_SfdPlay_CreateTask", 1)])
rule("kwlnscope-call", "call", "kwlnscope", "the `scope` argument of kwlnTaskEnableFlags / kwlnTaskDisableFlags (kwlnTaskSetFlags' switch: 0 the task, 1 all others, 2 its hierarchy, 3 all tasks)",
     calls=[("kwlnTaskEnableFlags", 2), ("kwlnTaskDisableFlags", 2)])
rule("kwlnscope-cmp", "cmp", "kwlnscope", "kwlnTaskSetFlags' `switch (scope)` and the `scope == N` tests of its task-list loops", names=["scope"],
     files=r"^src/Kernel/Kwln/kwlnTask\.c$", func="kwlnTaskSetFlags")
rule("kwlnprio-call", "call", "kwlnprio", "the priority argument of kwlnTaskInit in kwlnRoot.c: each draw skeleton task passes the priority next to its retail name string ('2D Draw Begin', ...)",
     calls=[("kwlnTaskInit", 1)], files=r"^src/Kernel/Kwln/kwlnRoot\.c$")
rule("kwlnprio-band", "bound", "kwlnprioband", "kwlnTaskUpdate's three skip ranges: the draw / UI band while the hold flags are set, the two priority gates",
     names=["priority"], recv=r"task->$", files=r"^src/Kernel/Kwln/kwlnTask\.c$", func="kwlnTaskUpdate")
rule("kwlnflag-call", "call", "kwlnflag", "the `flag` argument of kwlnSetFlags: the hold bit set at boot (kwln.c) and cleared by kwlnRootUpdateTask, the error + 3D draw pair fclCombineEffect.c clears",
     calls=[("kwlnSetFlags", 0)])
HPAD_SRC = r"^src/h_pad\.c$"
rule("hpadmode-cmp", "cmp", "hpadmode", "H_Pad_Poll's `switch (mainMode)` over the requested main mode: the four scePadSetMainMode configurations", names=["mainMode", "requestedMainMode"], files=HPAD_SRC)
rule("hpadmode-assign", "assign", "hpadmode", "the stores to the same words (H_Pad_Init: current 0, requested 3 = analog locked)", names=["mainMode", "requestedMainMode"], files=HPAD_SRC)
GS_PACK = "gsPackBitbltBuf|gsPackTrxPos|gsPackTrxReg|gsPackTrxDir"
rule("gsreg-assign", "assign", "gsreg", "each gsPack* function stores its register's address in the A+D word (out[2]): BITBLTBUF 0x50, TRXPOS 0x51, TRXREG 0x52, TRXDIR 0x53",
     names=["out[2]"], files=r"^src/Kernel/h_malloc\.c$", func=GS_PACK)
rule("dmatag-call", "call", "dmatag", "the `id` argument (index 4) of gsPackDmaTag: 1 CNT (heads and register blocks), 3 REF (the pixel columns), 7 END",
     calls=[("gsPackDmaTag", 4)], files=r"^src/Kernel/h_malloc\.c$")
rule("rtfs-bits", "flagbits", "rtfs", "H_Cdvd_HddFileOpen's `flags` argument: the bits it maps to the PS2 open flags (1 read, 2 write, 4 create, 8 keep the file)",
     member="flags", recv=r"^$", files=r"^src/h_cdvd\.c$", func="H_Cdvd_HddFileOpen")

MDL_EFF = r"^src/Graphics/Model/mdlEffect\.c$"
MDL_MAN = r"^src/Graphics/Model/mdlManager\.c$"
rule("mdlefflayer-call", "call", "mdlefflayer",
     "the effect draw layer: kwlnSetDrawLayer(layer) selects the pool row new effects are queued in, mdlEffectDrawLayer(layer) is called with each task's layer (the retail task names 'effect_back' .. 'effect_fade' "
     "map the first eight), mdlSetEffectLayer(mdl, layer) sets the layer a model's effects use",
     calls=[("kwlnSetDrawLayer", 0), ("mdlEffectDrawLayer", 0), ("mdlSetEffectLayer", 1)])
rule("mdlefflayer-cmp", "cmp", "mdlefflayer", "Model::runtimeData.cueAndEffectState.effectLayer holds the effect layer (mdlSetEffectLayer stores it): mdlDraw flushes the immediate layer 8 right after drawing the model",
     names=["effectLayer"], recv=r"cueAndEffectState\.$", files=MDL_MAN)
rule("mdlefflayer-assign", "assign", "mdlefflayer", "mdlInit's default layer of a new model (the 3D layer)", names=["effectLayer"], recv=r"cueAndEffectState\.$", files=MDL_MAN)
rule("mdleffslot-index", "index", "mdleffslot", "the callbacks[N] hook of a gEffectRecordCallbacks row (MdlDispatch13): each dispatcher calls one column, see the slot enum in mdlEffectIds.h for the vocabulary choice",
     names=["callbacks"], files=MDL_EFF)
BTL_EPL_FADES = "btlEplStepUnitFadeInOut|btlEplStepColorPairFade|btlEplStepUnitRgbaFade|btlEplStepFieldLightPairFade|btlEplStepColorFade|btlEplStepLightFadeInOut"
rule("btleplfade-cmp", "cmp", "btleplfade", "the local `mode` of the six btlEplStep*Fade steps: 0 hold, 1 fading in (count <= fadeIn), 2 fading out (count >= total - fadeOut); the steps switch on it",
     names=["mode"], files=MDL_EFF, func=BTL_EPL_FADES)
rule("btleplfade-assign", "assign", "btleplfade", "the stores to the same local in the same steps", names=["mode"], files=MDL_EFF, func=BTL_EPL_FADES)
rule("tlpflag-bits", "flagbits", "tlpflag", "MdlEffectFrameAnim::flags in TlpSelectFrame: bit 1 loops the frame time (frame % total, else clamps), bit 4 doubles the scale",
     member="flags", recv=r"anim->$", files=MDL_EFF, func="FUN_00322fd0")  # TlpSelectFrame (the w6-mdl name, 0x322fd0)
rule("mdlefftex-call", "call", "mdlefftex", "mdlEffectGetTexture(index): the strip texture the wind creators fall back to (0x14) and the distortion quad texture (0x15) of the 22 loaded be_%04d.tmx textures",
     calls=[("mdlEffectGetTexture", 0)])
rule("mdlfile-armor", "cmp", "item", "`switch (equipment)` of mdlFileFormatModelPath: equipment is datGetEquipmentId(pcId, datGetEquipmentIdx(pcId, EQUIPMENT_TYPE_ARMOR)), the equipped armor id; "
     "each case picks the costume file (player/bcNNN_cK.RMD)", names=["equipment"], files=r"^src/Graphics/Model/mdlFile\.c$", func="mdlFileFormatModelPath")
MDL_RECV = r"(?:(?<![\w])(?:mdl|model|wpnMdl|weapon)|\.wpnMdl)->$"
rule("mdlflag-bits", "flagbits", "mdlflag", "Model::flags in mdlManager.c (every `mdl` / `wpnMdl` / `weapon` there is a Model*), btlUnit.c (`mdl` is a Model*, unit->mdl) and k_spipe.c's shadow model",
     member="flags", recv=MDL_RECV, files=r"^src/(Graphics/Model/mdlManager|Battle/btlUnit|Kosaka/k_spipe)\.c$")
rule("mdlanimflag-bits", "flagbits", "mdlanimflag", "MdlAnim::flags in mdlManager.c (`slot->anim.flags`, `anim->flags` of mdlAnimSlotUpdate / mdlAnimSlotSet)", member="flags", recv=r"(?:anim)(?:->|\.)$", files=MDL_MAN)
rule("mdllookflag-bits", "flagbits", "mdllookflag", "MdlLookAt::flags in mdlManager.c (the look-at controller and mdlAnimSlotUpdate)", member="flags", recv=r"lookAt(?:->|\.)$", files=MDL_MAN)
rule("mdlshadowflag-bits", "flagbits", "mdlshadowflag", "Model::shadowFlags: the shadow-light bits mdlDrawPlanarShadow reads and the battle code sets", member="shadowFlags", recv=r"(?:mdl|model|wpnMdl)->$")
rule("rpmatfx-switch", "switchexpr", "rpmatfx", "the `switch (func_00469030(material))` forms of the UV animation code: RpMatFXMaterialGetEffects 5 / 6 are the UV transform materials",
     switchexprs=[r"func_00469030\([^()]*\)"], files=MDL_MAN)
rule("rpmatfx-cmp", "cmp", "rpmatfx", "mdlSetupMatFXMaterial's `switch (effects)` and func_00314730's `switch (kind)`: both hold RpMatFXMaterialGetEffects' result", names=["effects", "kind"], files=MDL_MAN,
     func="mdlSetupMatFXMaterial|func_00314730")
rule("rpmatfx-mask", "mask", "rpmatfx", "mdlAtomicEnableEnvMapState tests `RpMatFXMaterialGetEffects(material) & 2`: the environment map bit (ENVMAP and BUMPENVMAP)", andcalls=["func_00469030"], files=MDL_MAN)
rule("mdlchunk-switch", "switchexpr", "mdlchunk", "mdlStreamParseChunks' `switch (chunk.type)` over the RMD chunk ids", switchexprs=[r"chunk\.type"], files=MDL_MAN)
rule("mdlchunk-matanim", "switchexpr", "mdlchunk", "mdlMatAnimReadChunk's `switch (chunkTag)` over the four material animation channels", switchexprs=[r"chunkTag"],
     files=r"^src/Graphics/Model/mdlFile\.c$")
rule("mdlwpnslot-call", "call", "mdlwpnslot", "the attached weapon slot of the weapon attachers in mdlFile.c: func_00319490 / func_003192a0 (create the weapon in slot N) and mdl003196d0 (set its helper)",
     calls=[("func_00319490", 1), ("func_003192a0", 1), ("mdl003196d0", 1)], files=r"^src/Graphics/Model/mdlFile\.c$")
rule("mdlhelper-call", "call", "mdlhelper", "the helper id argument of mdl003196d0(mdl, slot, helper): 500 right hand, 501 left hand", calls=[("mdl003196d0", 2)], files=r"^src/Graphics/Model/mdlFile\.c$")
rule("mdltype-call", "call", "mdltype", "the `type` argument of mdlSearch / mdlCreateFromRmdMemory and of the weapon creators (u16 type, ModelType): mdlEffectCreateUniqueModel's effect model is type 6",
     calls=[("mdlSearch", 0), ("mdlCreateFromRmdMemory", 0), ("func_00319490", 2), ("func_003192a0", 2)])

PERMIX = r"^src/h_permixefc\.c$"
rule("gstdraw-call", "call", "gstdraw", "the `drawMode` argument of h_permixefcStartTransition (GsTransition::drawMode): 0 only moves / fades the record (the caller draws), 1 also draws its sprite tile",
     calls=[("h_permixefcStartTransition", 1)])
rule("gstpos-call", "call", "gstpos", "the `positionMode` argument (GsTransition::positionMode): h_permixefcEvalTransitionPosition's four curves", calls=[("h_permixefcStartTransition", 2)])
rule("gstfade-call", "call", "gstfade", "the `alphaMode` argument (GsTransition::alphaMode): h_permixefcEvalTransitionAlpha's fades", calls=[("h_permixefcStartTransition", 3)])
rule("gstdraw-cmp", "cmp", "gstdraw", "h_permixefcStepTransition's `switch (work->drawMode)`", names=["drawMode"], recv=r"work->$", files=PERMIX, func="h_permixefcStepTransition")
rule("gstpos-cmp", "cmp", "gstpos", "h_permixefcEvalTransitionPosition's `switch (mode)` over transition->positionMode", names=["mode"], files=PERMIX, func="h_permixefcEvalTransitionPosition")
rule("gstfade-cmp", "cmp", "gstfade", "h_permixefcEvalTransitionAlpha's `switch (transition->alphaMode)`", names=["alphaMode"], recv=r"transition->$", files=PERMIX, func="h_permixefcEvalTransitionAlpha")
rule("partypanel-call", "call", "partypanel", "the `mode` argument of h_permixefcSetPartyPanelMode(task, pcId, mode): K_Encount / y_stparts pass 0 normal, 1 fight start, 2 knocked out, 3 level up",
     calls=[("h_permixefcSetPartyPanelMode", 2), ("SupportSetPcPanel", 1)])  # SupportSetPcPanel: k_support.c's narrowing wrapper
rule("partypanel-cmp", "cmp", "partypanel", "h_permixefcSetPartyPnlSubMode's `switch (mode)`: the PartyPanelMode it maps to a draw mode", names=["mode"], files=PERMIX, func="h_permixefcSetPartyPnlSubMode")
PPD = "h_permixefcDrawPartyPnlSub|h_permixefcSetPartyPnlSubMode|h_permixefcUpdatePartyPnlSubDrawTask|h_permixefcDrawPartyPnlFightStart|func_0018d320"
rule("partypnldraw-cmp", "cmp", "partypnldraw", "PartyPnlSubWork::drawMode / resumeDrawMode: h_permixefcDrawPartyPnlSub's `switch (subPanel->drawMode)` over the five looks",
     names=["drawMode", "resumeDrawMode"], recv=r"(work|subPanel)->$", files=PERMIX, func=PPD)
rule("partypnldraw-assign", "assign", "partypnldraw", "the stores to the same fields (the sub mode setter, the burst's end, the reset)",
     names=["drawMode", "resumeDrawMode"], recv=r"(work|subPanel)->$", files=PERMIX, func=PPD)
rule("mixraid-cmp", "cmp", "mixraid", "GsB270Header::state in h_permixefcUpdatePerEfcMixraidDrawTask: six states, one per loading step", names=["state"], recv=r"header->$", files=PERMIX,
     func="h_permixefcUpdatePerEfcMixraidDrawTask")
rule("mixraid-assign", "assign", "mixraid", "the stores to the same field (each state names its successor)", names=["state"], recv=r"header->$", files=PERMIX, func="h_permixefcUpdatePerEfcMixraidDrawTask")
rule("btlesc-cmp", "cmp", "btlesc", "BtlEscEfectWork::mode in h_permixefcUpdateBtlEscEfectDrawTask (and its local copy `mode`)", names=["mode"], files=PERMIX, func="h_permixefcUpdateBtlEscEfectDrawTask")
rule("btlesc-assign", "assign", "btlesc", "the stores to the same field", names=["mode"], recv=r"work->$", files=PERMIX, func="h_permixefcUpdateBtlEscEfectDrawTask")
rule("btlescarg-cmp", "cmp", "pc", "BtlEscEfectWork::arg is a PcId: the two `switch (work->arg)` pick the c41_4b0N movie file by character (2 Yukari .. 10 Koromaru; the hero and 0 / 6 fall back to 4b00)",
     names=["arg"], recv=r"work->$", files=PERMIX, func="h_permixefcUpdateBtlEscEfectDrawTask")
UTT = r"^src/uttmx\.c$"
rule("maestrocutin-cmp", "cmp", "maestrocutin", "MaestroResourceWork::state of a cut-in resource task: uttmxUpdateCutInDrawTask's switch, uttmxStartCutIn's test (2), uttmxDrawCutInFrame / AdvanceCutInFrame act only in 3",
     names=["state"], recv=r"work->$", files=UTT, func="uttmxUpdateCutInDrawTask|uttmxStartCutIn|uttmxDrawCutInFrame|uttmxAdvanceCutInFrame")
rule("maestrocutin-assign", "assign", "maestrocutin", "the stores to the same field (the update task steps 0 -> 1 -> 2, uttmxStartCutIn 2 -> 3)", names=["state"], recv=r"work->$", files=UTT,
     func="uttmxUpdateCutInDrawTask|uttmxStartCutIn")
rule("perefect2-cmp", "cmp", "perefect2", "MaestroPerEffectWork::state in h_perefect2UpdatePerEfect2DrawTask: 3 parked, 4 set by h_perefect2StartPerEfect2, 5 the playing state", names=["state"], recv=r"work->$",
     files=r"^src/h_perefect2\.c$", func="h_perefect2UpdatePerEfect2DrawTask")
rule("perefect2-assign", "assign", "perefect2", "the stores to the same field (the update task's 3 and 5)", names=["state"], recv=r"work->$", files=r"^src/h_perefect2\.c$", func="h_perefect2UpdatePerEfect2DrawTask")
rule("aftercmd-switch", "switchexpr", "aftercmd", "effAfterRunCommands' `switch (*cursor)` over the u16 opcodes of an AfPack command stream", switchexprs=[r"\*cursor"],
     files=r"^src/Graphics/Effect/eff_after\.c$")
rule("afpackkind-cmp", "cmp", "afpackkind", "AfPackBindResource's `switch (header->kind)`: 0x64 = 0x18-byte section records, 0x65 = 0x20-byte records with a layout mode and a width", names=["kind"], recv=r"header->$",
     files=r"^src/Graphics/Effect/eff_afpack\.c$")
rule("afterribbon-cmp", "cmp", "afterribbon", "effAfterCreateRibbon / effAfterRebuildTrailMesh switch on the queue's layout: 0 a two-edge strip (sections * 2 + 1 vertices), 1 and 2 three edges (sections * 3 + 6)",
     names=["mode"], recv=r"queue->$", files=r"^src/Graphics/Effect/eff_after\.c$", func="effAfterCreateRibbon|effAfterRebuildTrailMesh")
rule("afterribbon-assign", "assign", "afterribbon", "AfPackBindResource: the 0x64 section records have no mode word, the layout is forced to 0", names=["mode"], recv=r"dst->$",
     files=r"^src/Graphics/Effect/eff_afpack\.c$", func="AfPackBindResource")
rule("tmxformat-cmp", "cmp", "tmxformat", "uttmxCreateRasterFromTmx's `switch (tmx->pixelFormat)` / `switch (tmx->paletteFormat)`: the GS pixel storage mode numbers of the TMX header", names=["pixelFormat", "paletteFormat"],
     recv=r"tmx->$", files=UTT)

# Reviewed field/event ids (enums-7).
rule("evtmovie-format-member", "cmp", "evtmovieformat",
     "EvtMovieFile.format from EvtSceneSource.header: 4 selects EvtScenePackedRecord in evtSceneSourceBind and the scene loaders",
     names=["format"], recv=r"^source->header->$", files=r"^src/Event/mt_(misc|evtLoadSave)\.c$")
rule("evtmovie-format-local", "cmp", "evtmovieformat",
     "Local copies of EvtSceneSource.header->format in the scene node/child loaders; 4 selects packed records",
     names=["format"], recv=r"^$", files=r"^src/Event/mt_evtLoadSave\.c$",
     func=r"evtLoad(ChildFromRecord|UnitChildren|CtlCamNode|BustUpNodes|KomaNodes|P3EffNodes|CEventNodes|FieldObjNodes|PackUnitNodes|SceneNodes)|FUN_0038fa10")
rule("evtcamera-res-call", "call", "evtcamerares",
     "The two type-7 resource keys assigned by evtLoadCtlCamNode; event player and editor pass the full keys to the resource API, not local ids 600/601",
     calls=[("MT_Scene_GetRes", 0), ("MT_Scene_SetActiveCameraRes", 0), ("MT_Scene_LinkCameraRes", 0),
            ("FUN_003bb390", 0), ("MT_Scene_UnlinkCameraRes", 0), ("FUN_003bb400", 0)],
     files=r"^src/Event/mt_evt(Main|Misc|Menu|LoadSave)\.c$")
rule("evtcamera-mode-call", "call", "evtcameramode",
     "evtSetCameraMode's second argument selects the primary or secondary event camera",
     calls=[("evtSetCameraMode", 1), ("FUN_0038a0c0", 1)], files=r"^src/Event/mt_evt(Main|Misc|Menu|LoadSave)\.c$")
rule("evtcamera-mode-get", "getcmp", "evtcameramode",
     "evtGetCameraMode returns the same stored selection; evtMainToggleCameraMode switches on its result",
     getters=["evtGetCameraMode", "FUN_0038a0b0"], files=r"^src/Event/mt_evtMain\.c$")
rule("evtcamera-mode-select", "switchexpr", "evtcameramode",
     "evtSetCameraMode and evtCameraApplySelection dispatch on camera mode to set the active event camera",
     switchexprs=[r"mode"], files=r"^src/Event/mt_evtMisc\.c$",
     func=r"evtSetCameraMode|FUN_0038a0c0|evtCameraApplySelection|FUN_0038a730")
rule("yene-mode-call", "call", "yenemode",
     "Y_StParts_SetEneMode(slot, mode) writes YUnitCtlWork.mode and resets the sub-states for the new mode",
     calls=[("Y_StParts_SetEneMode", 1)], files=r"^src/Yajima/y_stparts\.c$")
rule("yene-mode-store", "assign", "yenemode",
     "Direct stores to the YUnitCtlWork.mode byte of a typed enemy think work pointer",
     names=["mode"], recv=r"^(work|reset)->$", files=r"^src/Yajima/y_stparts\.c$")
rule("yene-mode-compare", "cmp", "yenemode",
     "YUnitCtlWork.mode dispatch in Y_StParts_UpdateEneThinkProcTask and restored pursuit mode check in its creator",
     names=["mode"], recv=r"^work->$", files=r"^src/Yajima/y_stparts\.c$",
     func=r"Y_StParts_(Update|Create)EneThinkProcTask")
rule("yene-mode-open-dispatch", "switchexpr", "yenemode",
     "Y_StParts_UpdateEneThinkOpenField dispatches on the same enemy mode byte with a signed cast",
     switchexprs=[r"\(s8\)\s*work->mode"], files=r"^src/Yajima/y_stparts\.c$",
     func=r"Y_StParts_UpdateEneThinkOpenField|FUN_00454110")
rule("yformation-call", "call", "yformation",
     "Y_Misc_SetFollowerFormation sets the formation byte, which selects gather or single-file in Y_Misc_UpdateFollowerFollowMode",
     calls=[("Y_Misc_SetFollowerFormation", 0), ("func_00434f60", 0)], files=r"^src/(Yajima/y_misc|Kosaka/Field/k_unit)\.c$")
rule("yformation-switch", "cmp", "yformation",
     "Formation byte in Y_Misc_UpdateFollowerFollowMode: 0 enters the gathering steps and 1 the single-file steps",
     names=["gYFollowerFormation", "DAT_007ce6c0"], recv=r"^$", files=r"^src/Yajima/y_misc\.c$",
     func=r"Y_Misc_UpdateFollowerFollowMode")
rule("yformation-store", "assign", "yformation",
     "The follower reset stores the initial gather formation in the byte used by the follow update",
     names=["gYFollowerFormation", "DAT_007ce6c0"], recv=r"^$", files=r"^src/Yajima/y_misc\.c$")


rule("btlactionflag-bits", "flagbits", "btlactionflag",
     "BtlAction.flags bit set when btlOrderUpdate takes the queued action and cleared by btlOrderFinishAction",
     files=r"^src/Battle/btl(?:Order|Action|Support)\.c$", recv=r"^(?:action|actions\[BTLORDER_CURRENT\])->$")
rule("btlencountflag-bits", "flagbits", "btlencountflag",
     "BtlEncountTable.flags in btlScrCmdGetEncounterFlag20 and btlMainInitStateUnitCreate; btlSoundRequestRecord aliases the same row",
     files=r"^src/Battle/btl(?:Efficacy|Target|Main)\.c$", recv=r"^(?:gEncountTbl\[[^\]]+\]\.|(?:effectInfo|encounter)->)$")
rule("btlflag-global", "flagbits", "btlflag",
     "gBtl->flags (Battle.flags, not flags2); light gate, ending state, auto-action and boss setup bits",
     recv=r"^gBtl->$")
rule("btlflag-local", "flagbits", "btlflag",
     "The Battle* in btlMainUpdateSceneLights aliases gBtl; it gates updates on the light bit",
     files=r"^src/Battle/btlMain\.c$", func=r"btlMainUpdateSceneLights", recv=r"^battle->$")
rule("btlflag-light-snapshot", "flagbits", "btlflag",
     "The light packet updates snapshot Battle.flags into their local flags before testing the light override bit",
     files=r"^src/Battle/btlMain\.c$", recv=r"^$",
     func=r"btlMainFieldColorFadePacketUpdate|FUN_0029f760|btlMainUpdateFieldLightBlendPacket|btlMainUpdateColorWorkPacket|btlMainUpdateFadePacket")
rule("btlflag-rush-pointer", "flagbits", "btlflag",
     "btlTargetUpdateRushToggle passes &gBtl->flags to btlTargetSetRushMode",
     files=r"^src/Battle/btlTarget\.c$", func=r"btlTargetSetRushMode", recv=r"^$")
rule("btlflag-rush-snapshot", "flagbits", "btlflag",
     "The flagsValue local in btlTargetUpdateRushToggle is a copy of Battle.flags",
     files=r"^src/Battle/btlTarget\.c$", func=r"btlTargetUpdateRushToggle", member="flagsValue", recv=r"^$")
rule("btlflag-packet", "call", "btlflag",
     "btlCreateSetFlagsPacket and btlCreateRemoveFlagsPacket update the Battle.flags word",
     calls=[("btlCreateSetFlagsPacket", 0), ("btlCreateRemoveFlagsPacket", 0)])
rule("btlformationplace-kind", "cmp", "btlformationplace",
     "BtlFormationEffectParams.type indexes placement handlers at 0x00696490; rotation and follow-scale switches use the same value",
     files=r"^src/Battle/btlFormation\.c$", names=["type"], recv=r"^(?:params->|entry->params\.)$")
rule("btlorderflag-bits", "flagbits", "btlorderflag",
     "BtlOrder.flags is set by btlOrderStart/FinishAction, and btlOrderUpdate reads enable, ready and turn-order rebuild bits",
     recv=r"^gBtl->order\.$")
rule("btlorderflag-snapshot", "flagbits", "btlorderflag",
     "btlOrderUpdate reads its local flags from gBtl->order.flags",
     files=r"^src/Battle/btlOrder\.c$", func=r"btlOrder(?:0029ae40|Update)", recv=r"^$")
rule("btlsoundevent-call", "call", "btlsoundevent",
     "Second argument of both APIs indexes 0x006978f0; btlSoundCreateRecordRequestPacket forwards it to btlSoundRequestRecord",
     calls=[("btlSoundRequestRecord", 1), ("btlSoundCreateRecordRequestPacket", 1)])
rule("btlsoundevent-oracle", "assign", "btlsoundevent",
     "The result of FUN_002d5b50 is stored in the action's sound event slot and consumed by btlSoundCreateRecordRequestPacket",
     files=r"^src/Battle/btlTarget\.c$", func=r"FUN_002d5b50|btlSkillGetOracleEffectKind", names=["result"], recv=r"^$")
rule("btlunitmodelmode-call", "call", "btlunitmodelmode",
     "Second argument of btlUnitApplyModelMode / btlUnitRestoreModelMode selects inverse model changes",
     calls=[(fn, 1) for fn in ("FUN_00287b20", "FUN_00287cf0", "btlUnitApplyModelMode", "btlUnitRestoreModelMode")])
rule("btlunitmodelmode-switch", "cmp", "btlunitmodelmode",
     "The btlUnitApplyModelMode / btlUnitRestoreModelMode switches on their second argument select inverse model changes",
     files=r"^src/Battle/btlUnit\.c$", func=r"FUN_00287b20|FUN_00287cf0|btlUnitApplyModelMode|btlUnitRestoreModelMode",
     names=["event", "mode"], recv=r"^$")
rule("btlvoiceselector-call", "call", "btlvoiceselector",
     "btlVoiceCreateRequestPacket takes an index into the voice selector table at 0x00697c10 in argument 2",
     calls=[("btlVoiceCreateRequestPacket", 1)])
rule("btlvoiceselector-condition", "assign", "btlvoiceselector",
     "btlMainInitStateCondition passes its local integer cue (not message) to btlVoiceCreateRequestPacket",
     files=r"^src/Battle/btlMain\.c$", func=r"btlMainInitStateCondition", names=["cue"], recv=r"^$")


BTLB_BCM = r"^src/Main/Battle/Cmd/bcm_main\.c$"
BTLB_BP = r"^src/Main/Battle/Panel/bp_root\.c$"
BTLB_BR = r"^src/Main/Battle/Result/br_root\.c$"
BTLB_SFL = r"^src/Main/Battle/Result/sfl_root\.c$"
for kind in ("assign", "cmp"):
    rule("bcm-menu-" + kind, kind, "bcmmenu", "BcmWork.state dispatcher and list open paths; r2 wheel/list traces",
         files=BTLB_BCM, names=["state"], recv=r"^(?:p|work|gBcmWork)->$", usuffix=True)
    rule("bcm-wheel-" + kind, kind, "bcmwheel", "BcmWork.wheelIndex follows cursor moves in the r2 wheel trace",
         files=BTLB_BCM, names=["wheelIndex"], recv=r"^work->$", usuffix=True)
    rule("br-result-state-" + kind, kind, "brrootstate", "BrRootWork.state in the result dispatcher and visit trace",
         files=BTLB_BR, names=["state"], recv=r"^work->$", usuffix=True,
         func=r"brRootCreateBattleResultTask|brRootUpdateBattleResultTask|brRootStartRewardPhase|func_001f0ab0|brRootAddRewardItems|brRootBeginResult")
    rule("br-shuffle-state-" + kind, kind, "brcardstate", "BrCardWork.state in the shuffle dispatcher and r2 shuffle traces",
         files=BTLB_BR, names=["state"], recv=r"^work->$", usuffix=True,
         func=r"brRoot(?:Create|Update)ShuffleRootTask")
    rule("sfl-root-state-" + kind, kind, "brcardstate", "State writes and tests of BrCardWork in sfl_root.c",
         files=BTLB_SFL, names=["state"], recv=r"^(?:work|card)->$", usuffix=True)
rule("bcm-menu-local", "cmp", "bcmmenu", "bcmDraw tests, and close/cancel routines switch on, a direct copy of BcmWork.state",
     files=BTLB_BCM, names=["state"], recv=r"^$", usuffix=True,
     func=r"bcmDraw|bcmCancelConfirmedCommand|FUN_00205410|bcmFinishPanelTransition")
rule("bcm-wheel-refresh-switch", "switchexpr", "bcmwheel", "bcmRefreshCommandWheel loops through the wheel entries in retail row order",
     files=BTLB_BCM, switchexprs=[r"selector"], func=r"bcmRefreshCommandWheel|FUN_00201880")
rule("bcm-wheel-to-command", "cmp", "bcmwheel", "mode is the return of bcmGetSelectedCommand, i.e. the wheel index, in this switch only",
     files=BTLB_BP, names=["mode"], recv=r"^$", func=r"bpRootGetCommandResult",
     guard=r"mode\s*=\s*bcmGetSelectedCommand\(\)\s*;\s*$")
rule("bp-command-result-state", "assign", "btlcommand", "btlEffect stores BpRootCommandResult.state into BtlTarget.commandId; Triangle shortcut is RUSH (13)",
     files=BTLB_BP, func=r"bpRootGetCommandResult", names=["state"], recv=r"^result->$", usuffix=True)
rule("bcm-operation-row", "switchexpr", "bcmrow", "The operation list dispatcher switches on BcmActionEntry.type, not BcmPanelRecordC.type",
     files=BTLB_BCM, switchexprs=[r"(?:action|entry)->type", r"work->actions\[work->actionList\.selected\]\.type"])
rule("bcm-build-operation-row", "assign", "bcmrow", "bcmBuildOperationRows writes the member and special row tags in BcmActionEntry",
     files=BTLB_BCM, func=r"bcmBuildOperationRows", names=["type"], recv=r"^(?:row->|work->actions\[\w+\]\.)$", usuffix=True)
rule("bcm-tactics-action-row", "switchexpr", "bcmrow", "Tactic confirmation dispatches on dispatchRow->type and the iterated BcmActionEntry row->type",
     files=BTLB_BCM, func=r"bcmConfirmTactic(?:Target)?|FUN_002063F0|FUN_002065A0", switchexprs=[r"type", r"row->type"])
rule("bcm-support-row", "switchexpr", "bcmsupport", "bcmCreateSupportList and the row-text/confirm routines switch on the chosen supportTypes entry",
     files=BTLB_BCM, func=r"bcmCreateSupportList|bcmRefreshSupportRowTexts|FUN_00207010|bcmConfirmSupportCommand|FUN_00207340",
     switchexprs=[r"\*typeEntry", r"work->supportTypes\[entryIndex\]", r"type", r"mode"])
rule("bcm-support-row-store", "assign", "bcmsupport", "bcmCreateSupportList fills supportTypes through typeEntry",
     files=BTLB_BCM, func=r"bcmCreateSupportList", names=["typeEntry"], recv=r"^$", usuffix=True)
rule("bcm-tactics-id-switch", "switchexpr", "aitactic", "bcmCreateTacticsList and bcmConfirmTactic switch on the AiTactic id ordered by sBcmTacticNames",
     files=BTLB_BCM, func=r"bcmCreateTacticsList|bcmConfirmTactic|FUN_002063F0", switchexprs=[r"id"])
rule("bcm-assign-target-cmp", "cmp", "aitactic", "bcmCommitTactics tests the member row's tactic for Assign Target",
     files=BTLB_BCM, func=r"bcmEndCommandInput|bcmCommitTactics|FUN_00204AF0", names=["value"], recv=r"^(?:action|entry)->$")
rule("br-result-state-local", "switchexpr", "brrootstate", "Direct copy of BrRootWork.state in the reward dispatcher",
     files=BTLB_BR, func=r"func_001f0d70", switchexprs=[r"state"])
rule("sfl-root-reward-state-local", "switchexpr", "brcardstate", "sflRootBeginReward dispatches on the sampled BrCardWork.state",
     files=BTLB_SFL, func=r"sflRootBeginReward|func_001f53a0", switchexprs=[r"state"])
rule("bcm-work-flag", "flagbits", "bcmflag", "BcmWork.flags bits in r2 wheel, tactics, support and shortcut traces",
     files=BTLB_BCM, recv=r"^(?:p|work|gBcmWork)->$")
rule("bcm-flags-copy", "flagbits", "bcmflag", "flags is a direct copy of BcmWork.flags in the update input loop/lock predicate",
     files=BTLB_BCM, func=r"bcmUpdate|bcmIsInputLocked|FUN_00201AF0", recv=r"^$")
rule("bp-root-work-flag", "flagbits", "bprootflag", "BpRootWork.flags; command and selection lifecycle stores, plus two unidentified bits from the reviewed trace",
     files=BTLB_BP, recv=r"^work->$")
rule("bp-root-flags-alias", "flagbits", "bprootflag", "The unqualified flags aliases in bp_root.c are copies or first-word pointers to BpRootWork.flags",
     files=BTLB_BP, recv=r"^$")
rule("bcm-panel-list-bit", "flagbits", "bcmpanellist", "BcmPanel.flags2 selects the overlay union layout; each list open sets the corresponding bit",
     files=r"^src/Main/Battle/Panel/bcm_panel\.c$", member="flags2", recv=r"^(?:base|panel|work)->$")
rule("bpp-party-hide-bit", "flagbits", "bppmainflag", "BppMainWork.flags bits drive the party-panel slide in bppMainUpdate",
     files=r"^src/Main/Battle/Cmd/bpp_main\.c$", recv=r"^(?:gBppMainWork|work)->$")
rule("bpp-party-hide-copy-bit", "flagbits", "bppmainflag", "initialFlags is a direct copy of BppMainWork.flags",
     files=r"^src/Main/Battle/Cmd/bpp_main\.c$", func=r"bppMainUpdate", member="initialFlags", recv=r"^$")
rule("br-card-work-flag", "flagbits", "brcardflag", "BrCardWork.flags during creation, loading, the pick and reward of Shuffle Time",
     files=BTLB_BR, recv=r"^work->$", func=r"brRoot(?:Create|Update|Shutdown)ShuffleRootTask|brRootShutdownShuffleSubsystems")
rule("sfl-root-card-flag", "flagbits", "brcardflag", "work->flags in sfl_root.c is BrCardWork.flags, not SflCardNode.flags",
     files=BTLB_SFL, recv=r"^work->$")


FC2_EFFECT = r"^src/Event/Fcl/fclCombineEffect\.c$"
FC2_FUSION = r"^src/Event/Fcl/fclCombine\.c$"
FC2_SHOP = r"^src/Event/Fcl/fclShop\.c$"
FC2_MISC = r"^src/Event/Fcl/fclShopMisc\.c$"
FC2_SHOP_PAIR = r"^src/Event/Fcl/fclShop(?:Misc)?\.c$"
FC2_BANK = r"^src/Event/Fcl/fclBankManager\.c$"
rule("fc2item-key", "cmp", "fc2item", "The low byte of FclCmbEffItem, script command and load-request keys selects the payload family.",
     files=FC2_EFFECT, names=["kind"], recv=r"^(?:request|item|cmd|command)->key\.$")
rule("fc2item-node", "cmp", "fc2item", "The fusion item pool's create and destroy callbacks receive the kind via NmlistNode.kind.",
     files=FC2_EFFECT, names=["kind"], recv=r"^node->$", func=r"FUN_00418(?:130|230)|fclCmbEffItem(?:Create|Destroy)Callback")
rule("fc2item-scene", "bound", "fc2item", "When unpacking a scene command, fclCmbEffRunScript drops the key's high byte before pool lookup.",
     files=FC2_EFFECT, names=["kind"], recv=r"^cmd->key\.$", func=r"FUN_0041b5c0|fclCmbEffRunScript", bounds={0x40: "FCLCMBEFF_ITEM_SCENE"})
rule("fc2cmd-skip", "cmp", "fc2cmd", "fclCmbEffCmdMusicAndSkip updates in-progress move and rotate commands before skipping frames.",
     files=FC2_EFFECT, names=["handler"], recv=r"^cmdNode->cmd->$")
rule("fc2item-flags", "flagbits", "fc2itemflag", "FclCmbEffItem.flags gates visibility and the four draw passes; not the mesh or command flags.",
     files=FC2_EFFECT, recv=r"^(?:item|panel)->$")
rule("fc2pool-flags", "flagbits", "fc2poolflag", "fclCmbEffCmdFinish and fclCmbEffCmdAbortActiveCommands set the bits consumed by fclCmbEffRunScript.",
     files=FC2_EFFECT, recv=r"^(?:work->)?pool->$")
rule("fc2work-flags", "flagbits", "fc2workflag", "The fusion effect calc and draw tasks read and write FclCmbEffWork.flags.",
     files=FC2_EFFECT, recv=r"^work->$")
rule("fc2rowmenu-call", "call", "fc2rowmenu", "fclCombineHelpNodeUpdate and the shop root/help nodes select the label list for fclRowMenuCreate.",
     files=r"^src/Event/Fcl/(?:fclCombine|fclShop)\.c$", calls=[("fclRowMenuCreate", 0)])
rule("fc2rowmenu-mode", "cmp", "fc2rowmenu", "fclRowMenuCreate uses the mode as a label-list index; fclRowMenuDrawRows also branches on it.",
     files=FC2_MISC, names=["mode"], recv=r"^(?:(?:work|current)->)?$", func=r"fclRowMenuCreate|FUN_0040cc30|fclRowMenuDrawRows")
rule("fc2rowmenu-range", "bound", "fc2rowmenu", "The row menu labels are an inclusive range from Velvet topics to the Elizabeth menu.",
     files=FC2_MISC, names=["mode"], recv=r"^$", func=r"fclRowMenuCreate",
     bounds={0: "FCL_ROW_MENU_VELVET_TOPICS", 2: "FCL_ROW_MENU_ELIZABETH_MENU"})
rule("fc2shop-mode", "cmp", "fc2shopmode", "FclShopMain.mode drives shop tasks and indexes the load schedule (mode 3 is the school store).",
     files=FC2_SHOP, names=["mode"], recv=r"^(?:shop|owner|main)->$")
rule("fc2shop-buy-node-mode", "cmp", "fc2shopmode", "The BUY update copies shop->mode to choose the shop-specific quote path.",
     files=FC2_SHOP, names=["mode"], recv=r"^$", func=r"fclShopBuyNodeUpdate")
rule("fc2shop-open-mode", "cmp", "fc2shopmode", "The public shop start mode selects the retail shop task and its schedule.",
     files=FC2_SHOP, names=["mode"], recv=r"^$", func=r"fclShopStart")
rule("fc2shop-script-mode", "cmp", "fc2shopmode", "Script mode 7 waits for or closes the separate fusion sequence; 0..6 and 8 route to shop tasks.",
     files=FC2_MISC, names=["gFclScriptShopMode"])
rule("fc2shop-script-open-mode", "cmp", "fc2shopmode", "The facility open command switches on the input just stored in gFclScriptShopMode.",
     files=FC2_MISC, names=["mode"], recv=r"^$", func=r"fclShopScriptOpen")
rule("fc2shop-buy-mode", "cmp", "fc2shopmode", "The buy list's shopMode argument or saved work field selects the shop stock and retail callback set.",
     files=FC2_MISC, names=["shopMode"], recv=r"^(?:work->)?$")
rule("fc2shop-pack-mode", "call", "fc2shopmode", "The fusion loader requests the same mode-7 sprite pack slot reserved for the Velvet Room.",
     files=FC2_FUSION, func=r"fclCombineLoadNodeUpdate", calls=[("FUN_003efed0", 0), ("fclGetSpritePackFile", 0)])
rule("fc2shop-node", "call", "fc2shopnode", "The node descriptor key strings establish the ids on gFclShopContext, not other Nm sequences.",
     files=FC2_SHOP, calls=[("nmSeqCreateNode", 1)], argpat={0: r"^gFclShopContext$"})
rule("fc2display-case", "switchexpr", "fc2display", "nmCmdListGetDisplayState masks the four display codes out of the packed status; not NmManager.state or nmCmdListUpdate results.",
     files=FC2_SHOP_PAIR, switchexprs=[r"nmCmdListGetDisplayState\(\w+\)"])
rule("fc2display-local", "getcmp", "fc2display", "Some shop list update callbacks hold the display result in a local before testing it.",
     files=FC2_MISC, getters=["nmCmdListGetDisplayState"])
rule("fc2status-mask", "mask", "fc2status", "The high part of nmCmdListGetStatus reports input state; the low part is the display state.",
     files=r"^(?:src/nmCmdList\.c|src/Event/Fcl/fcl(?:CombineList|Shop|ShopMisc)\.c)$", andcalls=["nmCmdListGetStatus"])
rule("fc2item-categories", "cmp", "fc2category", "Only category locals sourced from datGetItemRecord or the category bits of FclShopItem.attrs.",
     files=FC2_MISC, names=["category"], recv=r"^$",
     guard=r"datGetItemRecord\([^\n]+&category\)|category\s*=\s*\(s32\)\(node->item\.attrs")
rule("fc2item-category-equip", "switchexpr", "fc2category", "The equipment draw helper switches directly on the category nibble.",
     files=FC2_MISC, func=r"fclShopDrawEquipmentStats", switchexprs=[r"\(s32\)\(entry->item\.attrs & (?:0xf00|FCL_SHOP_ATTR_CATEGORY_MASK)\) >> 8"])
rule("fc2item-category-sort", "switchexpr", "fc2category", "The comparison callbacks take the same category nibble from each FclShopItem.attrs.",
     files=FC2_MISC, switchexprs=[r"\(attrs[AB] & (?:0xf00|FCL_SHOP_ATTR_CATEGORY_MASK)\) >> 8"])
rule("fc2attrs", "flagbits", "fc2attrs", "FclShopItem.attrs is a separate word from stock and entry flags.",
     files=FC2_SHOP_PAIR, member="attrs", recv=r"^(?:\w+(?:->|\.))*\w+(?:->|\.)$")
rule("fc2attrs-sort", "mask", "fc2attrs", "The shop-row comparators load each row's packed attrs before masking the subtype and category.",
     files=FC2_MISC, ands=["attrsA", "attrsB"])
rule("fc2attrs-pack", "flagbits", "fc2attrs", "The flags accumulator in fclShopPackItemAttrs is the output item attribute word, not its input mask.",
     files=FC2_MISC, recv=r"^$", func=r"FUN_003f1a10|fclShopPackItemAttrs")
rule("fc2bank-flags", "flagbits", "fc2bankflag", "These receivers are FclBankSlot; ready, shown and channel are separate bits in the same S16 word.",
     files=FC2_BANK, recv=r"^(?:slot|target|other|entry)->$")
rule("fc2bank-copy", "flagbits", "fc2bankflag", "The s16 flags local is loaded from FclBankSlot.flags in these bank routines.",
     files=FC2_BANK, recv=r"^$", func=r"fclBankManager(?:003cf(?:3a0|440|520|5d0)|GetShownInfo|CloseAll(?:AndFlush)?|EndHidden|IsBusy|CloseSameSide|UpdateSlots)|fclBankFindEvictableSlot")
rule("fc2rowfl-stock", "flagbits", "fc2rowflag", "The list row carries sale, highlight and limit bits, distinct from stock-entry flags in the same functions.",
     files=FC2_MISC, recv=r"^row->$", func=r"FUN_003f(?:2320|8180|f460)|fclShop(?:ApplyStockDiscount|AddStockRowItems|AddEntryListItems|ListDrawRowShown|ListDrawRowWeapon|DrawSlidingStock|MarkChangedOfferRows)")
rule("fc2rowfl-entry", "flagbits", "fc2rowflag", "Refresh and drawing work with the flags of a FclShopListNode, not a skill or request node.",
     files=FC2_MISC, recv=r"^entry->$", func=r"fclShopRefreshRowState|fclShopDrawListRow")
rule("fc2rowfl-local", "flagbits", "fc2rowflag", "The flags local is copied from the entry in fclShopRefreshRowState.",
     files=FC2_MISC, recv=r"^$", func=r"fclShopRefreshRowState")
rule("fc2rowfl-node", "flagbits", "fc2rowflag", "The node local has type FclShopListNode in the new-row marker and equipment row builder.",
     files=FC2_MISC, recv=r"^node->$", func=r"FUN_003f3dc0|fclShopMarkNewRows|fclShopAddOwnedEquipRows")
rule("fc2rowfl-update", "flagbits", "fc2rowflag", "These shop sequence updates read the flags of the typed selection from the item list.",
     files=FC2_SHOP, recv=r"^(?:row|item|itemRow)->$", func=r"fclShop(?:Buy|Sell|ArmsCombine)NodeUpdate")
rule("fc2ui-cue", "call", "fc2ui", "The fourth argument chooses the facility UI cue for the common SE bank with both other selectors zero.",
     files=r"^src/Event/Fcl/fcl(?:Shop|ShopMisc|Combine|CombineList)\.c$", calls=[("H_Snd_PlaySeCue", 3)],
     argpat={0: r"^\s*(?:HSND_BANK_COMMON_SE|0)\s*$", 1: r"^\s*0\s*$", 2: r"^\s*0\s*$"})
rule("fc2combine-asset", "cmp", "fc2casset", "fclCombineLoadNodeUpdate uses combine assets 4 scene, 5 title and 6 battle-result base.",
     files=FC2_FUSION, names=["asset"], recv=r"^step->$", func=r"fclCombineLoadNodeUpdate")
rule("fc2shop-asset", "cmp", "fc2sasset", "fclShopLoadNodeUpdate uses shop assets 4 message window, 5 scene and 6 BG layout.",
     files=FC2_SHOP, names=["asset"], recv=r"^step->$", func=r"fclShopLoadNodeUpdate")

# The explicit C table and shop nodes[kind - 1] edits need no generic rule. The former changes only the first
# member of each Fcl{Shop,Combine}LoadStep, and the latter folds the proven node id minus one, not a node count.


R2_CUTIN = r"^src/h_cutin\.c$"
R2_MAESTRO_SCENES = "func_00115f00|H_Maestro_UpdatePerEfect0DrawTask|func_001167f0|H_Maestro_UpdatePerEfect1DrawTask"
R2_MAESTRO_STREAM = "H_Maestro_UpdateCutInPlayerTask|func_001114b0|H_Maestro_IsCutInLoaded|func_00111530|H_Maestro_StartCutIn"
R2_CAMP_PACK_UPDATE = "func_00112110|campD8UpdateSpritePack"
R2_CAMP_LIST = r"^src/Camp/_(?:h_camp_comu|h_camp_fr_status)\.c$"
rule("r2-sky-state", "call", "r2skystate", "RpSkyRenderStateSet dispatches 2 to GS ALPHA_1 and 3 to GS TEST_1 in rwcore.c", calls=[("RpSkyRenderStateSet", 0)],
     files=r"^src/(?:h_cutin|h_permixefc|h_perefect2|itfPanel|fmGslCont|Graphics/Model/mdlEffect|Main/OpEd/op_menu)\.c$")
rule("r2-task-destroy", "getcmp", "r2kwlndestroy", "kwlnTaskGetState returns KwlnTaskState; 3 means DESTROY (H_Maestro_UpdatePerEfect0DrawTask already uses the name)", getters=["kwlnTaskGetState"],
     files=r"^src/(?:Camp/[^/]+|h_cutin|h_fade|h_permixefc|h_perefect2|itfPanel|Main/OpEd/[^/]+|Kernel/h_fileSetup)\.c$")
rule("r2-maestro-prio", "call", "r2maestroprio", "The recurring 0x18bd Camp priority slot used by H_Maestro_CreateTask, without inferring names for the neighboring slots", calls=[("H_Maestro_CreateTask", 1)], files=r"^src/Camp/")
rule("r2-maestro-scene-cmp", "cmp", "r2scenestate", "PerEfect0 and PerEfect1 wait for their cut-in players at WAIT_LOAD and park at READY", names=["state"], recv=r"^work->$", files=R2_CUTIN, func=R2_MAESTRO_SCENES)
rule("r2-maestro-scene-assign", "assign", "r2scenestate", "Stores to MaestroSceneWork and MaestroPartWork state in the update callbacks", names=["state"], recv=r"^work->$", files=R2_CUTIN, func=R2_MAESTRO_SCENES)
rule("r2-maestro-stream-cmp", "cmp", "r2streamstate", "The cut-in player parent task reads archive entries before making a draw child; this is not the draw child's state", names=["state"], recv=r"^work->$", files=R2_CUTIN, func=R2_MAESTRO_STREAM)
rule("r2-maestro-stream-assign", "assign", "r2streamstate", "Stores to MaestroStreamWork.state in the update callback and the start API", names=["state"], recv=r"^work->$", files=R2_CUTIN, func=R2_MAESTRO_STREAM)
rule("r2-sprite-pack-cmp", "cmp", "r2packstate", "campD8UpdateSpritePack switches on MaestroBlobNode.state, from request to loaded", names=["state"], recv=r"^node->$", files=R2_CUTIN, func=R2_CAMP_PACK_UPDATE)
rule("r2-sprite-pack-assign", "assign", "r2packstate", "Stores to MaestroBlobNode.state in campD8UpdateSpritePack", names=["state"], recv=r"^node->$", files=R2_CUTIN, func=R2_CAMP_PACK_UPDATE)
rule("r2-choice-cond-switch", "cmp", "r2choicecond", "First command operand of FRFONT_TAG_HIDE_CHOICE_IF; each arm consumes a different condition selector", names=["operation"], files=r"^src/frTagTable\.c$", func="itfMesCmdHideChoiceIf")
rule("r2-choice-cond-base", "sub", "r2choicecond", "The first selector of each consecutive stat or flag-bank range gives the base for its zero-based index", names=["operation"], files=r"^src/frTagTable\.c$", func="itfMesCmdHideChoiceIf")
rule("r2-camp-category-switch", "switchexpr", "r2campcategory", "These item-list switches consume the lowest set equipment type bit index, not the raw equipment mask in target lists",
     switchexprs=[r"campEquipmentEntry\(work, entry\)->categoryMask", r"(?:list->entries\[item\]|work->entries\[work->firstVisibleEntry \+ cursor\])\.categoryMask"], files=R2_CAMP_LIST)
rule("r2-camp-category-count", "bound", "r2campcategory", "The scans of the equipment type masks and counts have 21 entries (not the 32-bit width in h_campGetEquipmentCategoryIndex)", names=["category"], files=r"^src/Camp/_h_camp_comu\.c$")
rule("r2-geom-kind-create", "assign", "r2geomkind", "PTank and multipart geometry creators set different combinations of flags in the shared prefix", names=["kind"], recv=r"^(?:block|clone)->$", files=MDL_EFF,
     func="FUN_003234f0|GeometryCreatePTankBlock|GeometryCreateMultiPart")
rule("r2-geom-kind-source", "flagbits", "r2geomkind", "GeometryCloneBlock and GeometryBlockDestroy test the PTank clone-from-source flag", member="kind", recv=r"^(?:self|block)->$", files=MDL_EFF, func="GeometryCloneBlock|GeometryBlockDestroy")
# Also applied manually: casted GS ALPHA_1/TEST_1 payloads, casted scene/pack fields,
# direct dereference in campD8IsSpritePackLoaded, typed geometry consumers, and
# the 16-bit geometry clear masks. Existing mdltype / gstpos / gstfade rules
# cover the stale proposals; mdltype-call should accept mdlCreateAttachedWpn
# and mdlCreateAttachedWpnFromPath too after the reviewed function rename.


# ------------------------------------------------------------------------------------------------ declarative rules (config/enum_rules.txt)
# The rules above are Python calls; a reviewed proposal row becomes a rule WITHOUT a Python edit by writing a record in config/enum_rules.txt
# (same fields, same engine: the records are appended to RULES after the Python ones). The file also declares the families (enum or macro
# groups) a rule needs. Format (docs/naming.md "Naming the magic numbers"; `python tools/enum_sites.py --help`):
#
#   # a comment line                                  (blank lines separate nothing: a record is a header line plus indented attributes)
#   family btlfoo
#     enum: include/Battle/btlFoo.h BtlFooKind        or `defines: include/Battle/btlFoo.h BTLFOO_FLAG_` (a regex prefix) or
#                                                     `values: BTLFOO_A=1, BTLFOO_B=0x20` (no header yet)
#     include: Battle/btlFoo.h                        the header a rewritten file must include (`-`: the unit defines it itself)
#     zero_ok: yes   compose: yes | N                  optional (N = the longest OR a flag word may be named as, default 3); `skip: A, B`; repeated `bounds: 0x1d0 SKILL_ACTIVE_COUNT`
#     declaration_only: yes                           the constants name something no C site writes (a script command table): --check
#                                                     needs a header constant of the right value for its rows, but no rule
#   rule btlfoo-cmp
#     kind: cmp                                       one of RULE_KINDS
#     family: btlfoo                                  a family of this file or of load_families()
#     names: kind, type                               comma separated (also `ands`, `andcalls`, `getters`, `not_funcs`, `marks`); repeatable
#     calls: btlFooCreate:1, btlFooStart:0            function:argument index
#     recv: (?:work|self)->$                          regexes are the rest of the line, verbatim (no quoting, no escaping)
#     files: ^src/Battle/btlFoo\.c$
#     func: btlFooUpdate|btlFooInit
#     evidence: one line: what the retail code / callers / strings show (the lane notes quote it)
#
# Attributes: kind, family, evidence (required); names, calls, param, ands, andcalls, getters, marks, not_funcs, member, table, arglit,
# recv, not_recv, files, func, guard, switch_guard, min_value, signed, usuffix, callchain; `invert: 8 | 16 | 32` (flagbits: the clear masks of a
# u8 / u16 / u32 field, `x &= 0xdf`, and the long spelling `x = x & 0xfffeffff` of a u32 one, become `~NAME` / `~(A | B)`); switchexpr (one regex per line, repeatable),
# argpat `INDEX regex` and bounds `VALUE NAME` (one pair per line). `python tools/enum_sites.py --export-rules` writes every rule in this
# format (the round trip of all Python rules is a test): a rule can move between the two forms without changing a site.
RULE_FILE = os.path.join(ROOT, "config", "enum_rules.txt")
RULE_KINDS = ("call", "cmp", "assign", "orassign", "mask", "bound", "sub", "index", "ladder", "bswitch", "pairminor", "getcmp", "ret", "selector",
              "flagbits", "switchexpr", "affinity")
_R_SCALAR = ("kind", "family", "evidence", "recv", "not_recv", "files", "func", "guard", "switch_guard", "after", "param", "member", "table", "arglit", "block_guard")
_R_BOOL = ("signed", "usuffix", "callchain", "positive_only", "indirect", "bitexpr", "indexed")
_R_LIST = ("names", "ands", "andcalls", "getters", "not_funcs")
_R_ORDER = ("kind", "family", "calls", "param", "not_funcs", "names", "ands", "andcalls", "getters", "marks", "switchexprs", "recv", "not_recv",
            "files", "func", "guard", "switch_guard", "after", "member", "table", "arglit", "argpat", "bounds", "min_value", "invert", "signed", "usuffix",
            "callchain", "positive_only", "indirect", "bitexpr", "indexed", "block_guard", "evidence")
_F_ATTRS = ("enum", "defines", "values", "include", "zero_ok", "compose", "skip", "bounds", "declaration_only", "numeric_ids")
#: regex-valued attributes (compiled at load: a bad pattern is a problem, not a silent no-match)
_R_REGEX = ("recv", "not_recv", "files", "func", "guard", "switch_guard", "after", "arglit", "block_guard")
#: what each kind of rule must select with (find_* functions read these attributes; a rule without them can never match)
_R_NEEDS = {"call": ("calls", "param"), "cmp": ("names",), "assign": ("names",), "orassign": ("names",), "bound": ("names",), "sub": ("names",),
            "index": ("names",), "mask": ("calls", "param", "ands", "andcalls"), "getcmp": ("getters",), "affinity": ("getters",),
            "selector": ("table",), "ladder": ("marks",), "switchexpr": ("switchexprs",)}
RULE_LINES = {}           # (type, name) -> line in RULE_FILE, for messages


def _split_items(value):
    return [x.strip() for x in value.split(",") if x.strip()]


def _int(value, what, bad):
    try:
        return int(value, 0)
    except ValueError:
        bad("%s: `%s` is not a number" % (what, value))
        return None


def parse_rule_text(text, source="enum_rules.txt"):
    """Records of a rule file -> (families, rules, problems). A family is {name, line, attrs: {...}}, a rule the dict rule() would build.
    Problems are `source:line: message` strings; a record with a problem is dropped from the result (nothing is half-loaded)."""
    families, rules, problems = [], [], []
    recs, cur = [], None
    for n, raw in enumerate(text.splitlines(), 1):
        if not raw.strip() or raw.lstrip().startswith("#"):
            continue
        if not raw[0].isspace():
            m = re.match(r"^(rule|family)\s+([\w.-]+)\s*$", raw)
            if not m:
                problems.append("%s:%d: expected `rule NAME` or `family NAME`, got `%s`" % (source, n, raw.strip()[:60]))
                cur = None
                continue
            cur = {"type": m.group(1), "name": m.group(2), "line": n, "attrs": []}
            recs.append(cur)
            continue
        m = re.match(r"^\s+([a-z_]+):(?:\s+(.*?))?\s*$", raw)
        if not m or cur is None:
            problems.append("%s:%d: expected `  attribute: value` inside a record, got `%s`" % (source, n, raw.strip()[:60]))
            continue
        if m.group(2) is None:
            problems.append("%s:%d: `%s:` has no value" % (source, n, m.group(1)))
            continue
        cur["attrs"].append((n, m.group(1), m.group(2)))
    seen = set()
    for rec in recs:
        where = "%s:%d" % (source, rec["line"])
        if (rec["type"], rec["name"]) in seen:
            problems.append("%s: %s %s is defined twice" % (where, rec["type"], rec["name"]))
            continue
        seen.add((rec["type"], rec["name"]))
        RULE_LINES[(rec["type"], rec["name"])] = rec["line"]
        mine = []

        def bad(msg, n=rec["line"]):
            mine.append("%s:%d: %s %s: %s" % (source, n, rec["type"], rec["name"], msg))

        out = _build_family(rec, bad) if rec["type"] == "family" else _build_rule(rec, bad)
        if mine:
            problems.extend(mine)
        elif rec["type"] == "family":
            families.append(out)
        else:
            rules.append(out)
    return families, rules, problems


def _build_rule(rec, bad):
    r, once = {"name": rec["name"]}, set()
    for n, key, val in rec["attrs"]:
        def err(msg, n=n, key=key):
            bad("line %d `%s`: %s" % (n, key, msg))

        if key in _R_SCALAR:
            if key in once:
                err("given twice")
            once.add(key)
            r[key] = val
        elif key == "min_value":
            v = _int(val, "min_value", err)
            if v is not None:
                r[key] = v
        elif key == "invert":
            if val.lower() in ("yes", "true"):
                r[key] = 32
            elif val.strip() in ("8", "16", "32"):
                r[key] = int(val)
            else:
                err("want 8, 16, 32 or yes")
        elif key in _R_BOOL:
            if val.lower() not in ("yes", "no", "true", "false"):
                err("want yes or no")
            r[key] = val.lower() in ("yes", "true")
        elif key in _R_LIST:
            r.setdefault(key, []).extend(_split_items(val))
        elif key == "marks":
            r.setdefault("marks", []).extend(v for v in (_int(x, "marks", err) for x in _split_items(val)) if v is not None)
        elif key == "calls":
            for item in _split_items(val):
                fn, _, idx = item.rpartition(":")
                if not fn or not idx.isdigit():
                    err("`%s` is not function:index" % item)
                else:
                    r.setdefault("calls", []).append((fn, int(idx)))
        elif key == "switchexpr":
            r.setdefault("switchexprs", []).append(val)
        elif key == "argpat":
            idx, _, rx = val.partition(" ")
            if not idx.isdigit() or not rx.strip():
                err("want `INDEX regex`")
            else:
                r.setdefault("argpat", {})[int(idx)] = rx.strip()
        elif key == "bounds":
            v, _, nm = val.partition(" ")
            iv = _int(v, "bounds", err)
            if iv is None or not re.fullmatch(r"[A-Za-z_]\w*(?:\([\w ]*\))?", nm.strip()):
                err("want `VALUE NAME`")
            else:
                r.setdefault("bounds", {})[iv] = nm.strip()
        else:
            err("unknown attribute (known: %s)" % ", ".join(sorted(set(_R_ORDER) | {"switchexpr"})))
    for k in ("kind", "family", "evidence"):
        if not r.get(k):
            bad("missing `%s`" % k)
    if r.get("kind") and r["kind"] not in RULE_KINDS:
        bad("kind `%s` is not one of %s" % (r["kind"], ", ".join(RULE_KINDS)))
    if r.get("kind") != "flagbits" and (r.get("positive_only") or r.get("indirect")):
        bad("positive_only and indirect are flagbits options")
    if r.get("bitexpr") and not all(r.get(k) for k in ("positive_only", "recv", "files", "func")):
        bad("bitexpr needs positive_only and explicit recv, files and func guards")
    if r.get("indexed") and r.get("kind") != "cmp":
        bad("indexed is a cmp option")
    if r.get("positive_only") and r.get("invert"):
        bad("positive_only excludes inverted masks; cannot combine with invert")
    needs = _R_NEEDS.get(r.get("kind"))
    if needs and not any(r.get(k) for k in needs):
        bad("a `%s` rule selects with %s" % (r["kind"], " or ".join("`%s`" % k for k in needs)))
    for k in _R_REGEX:
        if r.get(k):
            try:
                re.compile(r[k])
            except re.error as exc:
                bad("`%s` is not a regular expression: %s" % (k, exc))
    for rx in r.get("switchexprs", []) + list(r.get("argpat", {}).values()):
        try:
            re.compile(rx)
        except re.error as exc:
            bad("`%s` is not a regular expression: %s" % (rx, exc))
    return r


def _build_family(rec, bad):
    f, once = {"name": rec["name"], "bounds": {}, "skip": []}, set()
    for n, key, val in rec["attrs"]:
        def err(msg, n=n, key=key):
            bad("line %d `%s`: %s" % (n, key, msg))

        if key in ("enum", "defines"):
            path, _, tail = val.partition(" ")
            if not path.startswith(("include/", "src/")) or not tail.strip():
                err("want `PATH TAG` (PATH under include/ or src/)" if key == "enum" else "want `PATH PREFIX`")
            else:
                f[key] = (path, tail.strip())
        elif key == "values":
            vals = collections.OrderedDict()
            for item in _split_items(val):
                nm, _, v = item.partition("=")
                iv = _int(v.strip(), "values", err) if v.strip() else None
                if iv is None or not re.fullmatch(r"[A-Za-z_]\w*", nm.strip()):
                    err("`%s` is not NAME=value" % item)
                else:
                    vals[nm.strip()] = iv
            f.setdefault("values", collections.OrderedDict()).update(vals)
        elif key == "include":
            f["include"] = None if val == "-" else val
            once.add("include")
        elif key == "compose" and val.strip().isdigit():
            f[key] = int(val)                   # `compose: 8`: a flag word may be named as an OR of up to 8 constants (default limit 3)
        elif key in ("zero_ok", "compose", "declaration_only", "numeric_ids"):
            if val.lower() not in ("yes", "no", "true", "false"):
                err("want yes or no")
            f[key] = val.lower() in ("yes", "true")
        elif key == "skip":
            f["skip"].extend(_split_items(val))
        elif key == "bounds":
            v, _, nm = val.partition(" ")
            iv = _int(v, "bounds", err)
            if iv is None or not re.fullmatch(r"[A-Za-z_]\w*(?:\([\w ]*\))?", nm.strip()):
                err("want `VALUE NAME`")
            else:
                f["bounds"][iv] = nm.strip()
        else:
            err("unknown attribute (known: %s)" % ", ".join(_F_ATTRS))
    srcs = [k for k in ("enum", "defines", "values") if k in f]
    if len(srcs) != 1:
        bad("exactly one of `enum`, `defines`, `values` names the constants (got %s)" % (", ".join(srcs) or "none"))
    if f.get("numeric_ids") and "values" not in f:
        bad("numeric_ids requires explicitly listed values, not an entire header")
    if "include" not in once:
        bad("missing `include:` (the header a rewritten file includes; `-` when the unit defines the constants itself)")
    return f


def make_declared_families(specs, taken=()):
    """Family objects of the file's family records -> ({name: Family}, problems); also registers each family's include header."""
    out, problems = {}, []
    for spec in specs:
        where = "%s:%s: family %s" % (os.path.basename(RULE_FILE), RULE_LINES.get(("family", spec["name"]), "?"), spec["name"])
        if spec["name"] in taken:
            problems.append("%s: the name is already a family of tools/enum_sites.py" % where)
            continue
        try:
            if "enum" in spec:
                names = parse_enum(*spec["enum"])
            elif "defines" in spec:
                names = parse_defines(*spec["defines"])
            else:
                names = spec["values"]
        except (OSError, AttributeError, ValueError) as exc:
            problems.append("%s: cannot read the constants (%s: %s)" % (where, type(exc).__name__, exc))
            continue
        if not names:
            problems.append("%s: no constants found in %s" % (where, " ".join(spec.get("enum") or spec.get("defines") or ("values",))))
            continue
        inc = spec["include"]
        texts = []
        for path in (spec.get("enum") or spec.get("defines") or ("",))[:1] + (("include/" + inc,) if inc else ()):
            if path and os.path.isfile(os.path.join(ROOT, path)):
                texts.append(read(os.path.join(ROOT, path)))
        if inc and not os.path.isfile(os.path.join(ROOT, "include", inc)):
            problems.append("%s: include/%s does not exist" % (where, inc))
        for nm in spec["bounds"].values():
            if texts and not any(re.search(r"\b%s\b" % re.escape(nm.split("(")[0]), x) for x in texts):
                problems.append("%s: bounds name %s is not in the header" % (where, nm))
        out[spec["name"]] = Family(spec["name"], names, inc, bounds=spec["bounds"], skip=tuple(spec["skip"]), zero_ok=spec.get("zero_ok", False),
                                   compose=spec.get("compose", False), numeric_ids=spec.get("numeric_ids", False))
        out[spec["name"]].decl_only = spec.get("declaration_only", False)
        FAMILY_INCLUDE[spec["name"]] = inc
    return out, problems


def validate_rules(rules, families, taken):
    """Problems of file rules against the families in force and the rule names already taken (Python rules first)."""
    problems = []
    for r in rules:
        where = "%s:%s: rule %s" % (os.path.basename(RULE_FILE), RULE_LINES.get(("rule", r["name"]), "?"), r["name"])
        if r["name"] in taken:
            problems.append("%s: the name is already a rule of tools/enum_sites.py" % where)
        if r["family"] not in families:
            problems.append("%s: family `%s` is neither declared in the file nor in load_families()" % (where, r["family"]))
        if len(r["evidence"]) < 20 or r["evidence"].lstrip().upper().startswith("TODO"):
            problems.append("%s: the evidence is a sentence of what the code shows (>= 20 characters, not a TODO: tools/magic_dossier.py --rule drafts one)" % where)
        guards = ("recv", "not_recv", "files", "func", "guard")
        if r["kind"] in ("cmp", "assign", "orassign", "bound", "sub", "flagbits", "switchexpr") and not any(r.get(k) for k in guards):
            problems.append("%s: WARNING: a `%s` rule with no recv / files / func / guard matches every member or variable of that name in the tree" % (where, r["kind"]))
    return problems


def rule_file_problems(families=None):
    """Every problem of config/enum_rules.txt in force: syntax, family construction, rules against families (needs load_families() first)."""
    fam = FAMILIES if families is None else families
    return list(RULE_FILE_PROBLEMS) + list(FAMILY_PROBLEMS) + validate_rules(_FILE_RULES, fam or {}, {r["name"] for r in RULES[:NPY_RULES]})


def load_rule_file(path=None):
    """(family specs, rules, problems) of config/enum_rules.txt (empty when the file is absent)."""
    path = path or RULE_FILE
    if not os.path.isfile(path):
        return [], [], []
    return parse_rule_text(_read_utf8(path), os.path.basename(path))


def _read_utf8(path):
    with open(path, "rb") as f:
        return f.read().decode("utf-8")


def rule_to_text(r):
    """One rule in the file format (the inverse of parse_rule_text for every attribute RULES uses)."""
    lines = ["rule %s" % r["name"]]
    extra = set(r) - set(_R_ORDER) - {"name"}
    if extra:
        raise ValueError("rule %s has attributes the file cannot hold: %s" % (r["name"], sorted(extra)))

    def one(key, val):
        if "\n" in str(val) or str(val) != str(val).strip():
            raise ValueError("rule %s: `%s` has a newline or edge whitespace" % (r["name"], key))
        lines.append("  %s: %s" % (key, val))

    for key in _R_ORDER:
        if key not in r:
            continue
        v = r[key]
        if key == "calls":
            one(key, ", ".join("%s:%d" % (fn, i) for fn, i in v))
        elif key in _R_LIST or key == "marks":
            if any("," in str(x) for x in v):
                raise ValueError("rule %s: a `%s` item contains a comma" % (r["name"], key))
            one(key, ", ".join(str(x) for x in v))
        elif key == "switchexprs":
            for rx in v:
                one("switchexpr", rx)
        elif key == "argpat":
            for i, rx in sorted(v.items()):
                one("argpat", "%d %s" % (i, rx))
        elif key == "bounds":
            for i, nm in sorted(v.items()):
                one("bounds", "%s %s" % (hex(i), nm))
        elif key in _R_BOOL:
            one(key, "yes" if v else "no")
        else:
            one(key, v)
    return "\n".join(lines)


def canonical_rule(r):
    """A rule dict with tuples as lists and dict keys sorted: the comparison form of the Python <-> file round trip."""
    def canon(v):
        if isinstance(v, (list, tuple)):
            return [canon(x) for x in v]
        if isinstance(v, dict):
            return {k: canon(x) for k, x in sorted(v.items())}
        return v

    return canon(r)


_FILE_FAMILY_SPECS, _FILE_RULES, RULE_FILE_PROBLEMS = load_rule_file()
RULES.extend(_FILE_RULES)    # after every Python rule: a same-site tie keeps the Python rule first (scan sorts by position, then rule name)
NPY_RULES = len(RULES) - len(_FILE_RULES)        # how many of RULES are the Python calls above


# ------------------------------------------------------------------------------------------------ site finders
class Edit:
    def __init__(self, rule, path, start, end, old, new, line, family):
        self.rule, self.path, self.start, self.end = rule, path, start, end
        self.old, self.new, self.line, self.family = old, new, line, family


def is_lit(s):
    return bool(LIT.match(s.strip()))


def lit_value(s):
    return int(s.strip().rstrip("uU"), 0)


BADSTATUS = None


def badstatus_expr(v):
    """The UNIT_BADSTATUS_ names whose bits exactly make v: a whole-word mask macro, an OR of at most four bit names, or
    the complement of such an OR (`~(A | B)`); None when a bit has no name or there are too many."""
    global BADSTATUS
    if BADSTATUS is None:
        BADSTATUS = parse_defines("include/Main/Battle/Data/datUnit.h", "UNIT_BADSTATUS_")
    named = {n: b for n, b in BADSTATUS.items() if bin(b).count("1") == 1}
    for n, b in BADSTATUS.items():
        if b == v and bin(b).count("1") > 1:
            return n

    def bits(x):
        parts, rest = [], x
        for n, b in sorted(named.items(), key=lambda kv: kv[1]):
            if rest & b:
                parts.append(n)
                rest &= ~b
        return parts if (not rest and parts and len(parts) <= 4) else None

    p = bits(v)
    if p:
        return " | ".join(p)
    if v >= 0xf0000000 or bin(v).count("1") >= 28:
        c = (~v) & 0xffffffff
        for n, b in BADSTATUS.items():
            if b == c and bin(b).count("1") > 1:
                return "~" + n
        p = bits(c)
        if p:
            return "~" + p[0] if len(p) == 1 else "~(" + " | ".join(p) + ")"
    return None


AFFINITY = None


def affinity_expr(v):
    global AFFINITY
    if AFFINITY is None:
        AFFINITY = parse_defines("include/GameIds/elementIds.h", "AFFINITY_")
    named = {n: b for n, b in AFFINITY.items() if bin(b).count("1") == 1 and b >= 0x01000000}
    parts, rest = [], v
    for n, b in sorted(named.items(), key=lambda kv: kv[1]):
        if rest & b:
            parts.append(n)
            rest &= ~b
    if rest or not parts:
        return None
    return " | ".join(parts)


def find_calls(path, t, m, rules):
    calls = {}
    for r in rules:
        for fn, idx in r.get("calls", []):
            calls.setdefault(fn, []).append((idx, r))
        if r.get("param"):
            for fn, idxs in proto_index()[r["param"]].items():
                if fn in r.get("not_funcs", ()):
                    continue
                for idx in idxs:
                    calls.setdefault(fn, []).append((idx, r))
    if not calls:
        return
    pat = re.compile(r"(?<![\w.>])(%s)\s*\(" % "|".join(map(re.escape, calls)))
    for mm in pat.finditer(m):
        spans, end = split_args(m, mm.end())
        for idx, r in calls[mm.group(1)]:
            if idx >= len(spans):
                continue
            a, b = spans[idx]
            text = t[a:b]
            if r.get("arglit"):
                matched = re.fullmatch(r["arglit"], m[a:b])
                if not matched:
                    continue
                start, end = matched.span("literal")
                s = text[start:end]
            else:
                s = text.strip()
                start = text.find(s)
                end = start + len(s)
            if not is_lit(s):
                continue
            if any(not re.search(pat_, t[spans[k][0]:spans[k][1]]) for k, pat_ in r.get("argpat", {}).items() if k < len(spans)):
                continue
            yield r, a + start, a + end, s


def chain_ok(r, chain):
    if r.get("recv") and not re.search(r["recv"], chain or ""):
        return False
    if r.get("not_recv") and re.search(r["not_recv"], chain or ""):
        return False
    return True


def find_cmp(path, t, m, rules):
    for r in rules:
        names = r.get("names")
        if not names:
            continue
        L = r"(%s(?:0[xX][0-9a-fA-F]+|\d+)%s)" % ("-?" if r.get("signed") else "", "[uU]?" if r.get("usuffix") else "")  # usuffix: `x = 4U` names the 4U; signed: `x == -1`
        ident = "|".join(map(re.escape, names))
        kind = r["kind"]
        if kind in ("cmp", "assign", "orassign"):
            ops = {"cmp": r"(?:==|!=)", "assign": r"=(?!=)", "orassign": r"\|="}[kind]
            pat1 = re.compile(r"(?<![\w])((?:\w+(?:\[[^\]]*\])?(?:->|\.))*)(?:%s)(?:\s*\[[^\]]*\])?\s*%s\s*%s(?![\w.])" % (ident, ops, L))
            pat2 = re.compile(r"(?<![\w.])%s\s*%s\s*((?:\w+(?:\[[^\]]*\])?(?:->|\.))*)(?:%s)(?![\w])" % (L, ops, ident)) if kind == "cmp" else None
            for mm in pat1.finditer(m):
                if chain_ok(r, mm.group(1)) and (not r.get("guard") or
                                                 re.search(r["guard"], m[max(0, mm.start() - 240):mm.start(2)])):
                    yield r, mm.start(2), mm.end(2), mm.group(2)
            if pat2:
                for mm in pat2.finditer(m):
                    if chain_ok(r, mm.group(2)):
                        yield r, mm.start(1), mm.end(1), mm.group(1)
            if kind == "cmp":
                yield from find_switch(path, t, m, r, ident)
        elif kind == "sub":
            pat1 = re.compile(r"(?<![\w])((?:\w+(?:\[[^\]]*\])?(?:->|\.))*)(?:%s)\s*-\s*%s(?![\w.])" % (ident, L))
            for mm in pat1.finditer(m):
                if chain_ok(r, mm.group(1)):
                    yield r, mm.start(2), mm.end(2), mm.group(2)
        elif kind == "bound":
            pat1 = re.compile(r"(?<![\w])((?:\w+(?:\[[^\]]*\])?(?:->|\.))*)(?:%s)\s*(?:<=|>=|<|>)\s*%s(?![\w.])" % (ident, L))
            for mm in pat1.finditer(m):
                if chain_ok(r, mm.group(1)) and (not r.get("guard") or
                                                 re.search(r["guard"], m[max(0, mm.start() - 240):mm.start(2)])):
                    yield r, mm.start(2), mm.end(2), mm.group(2)


def find_flagbits(path, t, m, rules):
    """`x->flags & BIT`, `x->flags |= BIT`, `x->flags &= ~BIT` and `x->flags &= 0xfffeffff` (the same clear written as the inverted
    mask) of the receivers and functions a rule names: the literal is a bit of a flag word, replaced by its FCL_*-style macro.
    A rule with `invert: 8 | 16 | 32` (the width of the member) also reads every `x->flags &= MASK` literal of a narrow member as a clear mask, and
    with `invert: 32` the long spelling `x = x & MASK` of a u32 clear (MEASURED: on a u8 / u16 member `x = x & 0xef` written `~NAME` does NOT match,
    so only the compound `&=` is rewritten there); every other literal of such a rule keeps its normal (positive) reading."""
    for r in rules:
        if r["kind"] != "flagbits":
            continue
        inv = r.get("invert")
        base = dict(r, invert=0) if inv else r
        member = re.escape(r.get("member", "flags"))
        L = r"((?:0[xX][0-9a-fA-F]+|\d+)[uU]?)(?![\w.])"
        # Keep the entire receiver in group 1 for both `recv` and the long-OR backreference.
        indirect = r"(?:\(\s*\*\s*\w+\s*\)->)?" if r.get("indirect") else ""
        suffix = r"(?:\[[^\]]*\]|\([^()]*\))?" if r.get("callchain") else r"(?:\[[^\]]*\])?"
        receiver = r"%s(?:\w+%s(?:->|\.))*" % (indirect, suffix)
        chain = "(" + receiver + ")"
        if r.get("bitexpr"):
            # Positive flag expressions, including casts of task->workData, flags[i],
            # flags | BIT in a call, and parentheses around the literal itself.
            wrapped = r"(?:\((?:\(\w+\s*\*\)\s*)?\w+(?:->\w+)*\)->)?"
            lhs = r"(?<![\w.>])(" + wrapped + receiver + ")" + member + r"(?:\[[^\]]+\])?"
            op = r"\s*(?:&|\|=?)\s*"
            for mm in re.finditer(lhs + op + r"(\(\s*)?" + L + r"(?(2)\s*\))", m):
                prev = mm.start() - 1
                while prev >= 0 and m[prev].isspace():
                    prev -= 1
                if chain_ok(r, mm.group(1)) and (prev < 0 or m[prev] != "~"):
                    yield r, mm.start(3), mm.end(3), mm.group(3)
            continue
        long_clear = set()   # `x = x & MASK` under `invert: 32`: the literal is a clear mask, not a bit test
        if inv == 32:
            long_clear = {mm.start(2) for mm in re.finditer(r"(?<![\w])" + chain + member + r"\s*=\s*\1" + member + r"\s*&\s*" + L, m)
                          if chain_ok(r, mm.group(1))}
        for mm in re.finditer(r"(?<![\w])" + chain + member + r"\s*(?:&|\|=)\s*" + L, m):
            if r.get("positive_only"):  # ~x->flags & BIT is not a positive test
                prev = mm.start() - 1
                while prev >= 0 and m[prev].isspace():
                    prev -= 1
                if prev >= 0 and m[prev] == "~":
                    continue
            if chain_ok(r, mm.group(1)) and mm.start(2) not in long_clear:
                yield base, mm.start(2), mm.end(2), mm.group(2)
        for mm in re.finditer(r"(?<![\w])" + chain + member + r"\s*=\s*\1" + member + r"\s*\|\s*" + L, m):
            if chain_ok(r, mm.group(1)):  # `x->flags = x->flags | BIT` (the long spelling of `|=`)
                yield base, mm.start(2), mm.end(2), mm.group(2)
        if r.get("positive_only"):
            continue
        for mm in re.finditer(r"(?<![\w])" + chain + member + r"\s*&=\s*~\s*" + L, m):
            if chain_ok(r, mm.group(1)):
                yield base, mm.start(2), mm.end(2), mm.group(2)
        for mm in re.finditer(r"(?<![\w])" + chain + member + r"\s*&=\s*" + L, m):  # the inverted mask: 0xfffeffff == ~0x10000
            if chain_ok(r, mm.group(1)) and (lit_value(mm.group(2)) >= 0xff000000 or inv):
                yield dict(r, invert=inv or True), mm.start(2), mm.end(2), mm.group(2)
        for mm in re.finditer(r"(?<![\w])" + chain + member + r"\s*=\s*\1" + member + r"\s*&\s*" + L, m) if inv == 32 else ():
            if chain_ok(r, mm.group(1)):
                yield dict(r, invert=32), mm.start(2), mm.end(2), mm.group(2)


def find_switchexpr(path, t, m, rules):
    """`switch (EXPR) {` where EXPR matches one of a rule's `switchexprs` regexes (an expression the name-based switch finder cannot spell:
    `gEvtFieldKinds[kind][col]`, `*part`): the depth-1 case labels."""
    for r in rules:
        if r["kind"] != "switchexpr":
            continue
        for rx in r["switchexprs"]:
            for sw in re.finditer(r"\bswitch\s*\(\s*(?:%s)\s*\)\s*\{" % rx, m):
                for s_, e_, txt in case_labels(m, sw.end(), r.get("signed", False)):
                    yield r, s_, e_, txt


def find_returns(path, t, m, rules):
    """`return N;` inside the functions a rule names (a function whose result is that kind of id)."""
    for r in rules:
        if r["kind"] != "ret":
            continue
        sg = r"-?" if r.get("signed") else r""
        for mm in re.finditer(r"\breturn\s+(" + sg + r"(?:0[xX][0-9a-fA-F]+|\d+)[uU]?)\s*;", m):
            yield r, mm.start(1), mm.end(1), mm.group(1)


def find_getcmp(path, t, m, rules):
    """Compare of a getter's result with a literal: directly, or through a local assigned from the getter in the same function."""
    for r in rules:
        if r["kind"] != "getcmp":
            continue
        g = "|".join(map(re.escape, r["getters"]))
        L = r"(0[xX][0-9a-fA-F]+|\d+)(?![\w.])"
        for a, b in top_blocks(m):
            body = m[a:b]
            if not re.search(g, body):
                continue
            for sw in re.finditer(r"\bswitch\s*\(\s*(?:%s)\s*\(\s*\)\s*\)\s*\{" % g, body):
                for s_, e_, txt in case_labels(body, sw.end()):
                    yield r, a + s_, a + e_, txt
            for sw in re.finditer(r"\bswitch\s*\(\s*(\w+)\s*\)\s*\{", body):  # a local assigned from the getter, then switched on
                if re.search(r"\b%s\s*=\s*(?:\(\w+\)\s*)?(?:%s)\s*\(" % (re.escape(sw.group(1)), g), body):
                    for s_, e_, txt in case_labels(body, sw.end()):
                        yield r, a + s_, a + e_, txt
            for gm in re.finditer(r"(?<![\w.>])(?:%s)\s*\(" % g, body):
                spans, end = split_args(body, gm.end())
                am = re.compile(r"\s*(?:==|!=)\s*" + L).match(body, end + 1)
                if am:
                    yield r, a + am.start(1), a + am.end(1), am.group(1)
            vars_ = set(re.findall(r"\b(\w+)\s*=\s*(?:\(\w+\)\s*)?(?:%s)\s*\(" % g, body))
            # a local that is also assigned from something else (a cursor, a loop counter) is not "the getter's result"
            vars_ = {v for v in vars_ if all(re.search(g, rhs) for rhs in re.findall(r"(?<![\w.>])%s\s*=(?!=)\s*([^;]*);" % re.escape(v), body))}
            for v in vars_:
                for vm in re.finditer(r"(?<![\w.>])%s\s*(?:==|!=)\s*" % re.escape(v) + L, body):
                    yield r, a + vm.start(1), a + vm.end(1), vm.group(1)
                for vm in re.finditer(r"(?<![\w.>])%s\s*(?:==|!=)\s*" % re.escape(v) + L, body):
                    pass
                for vm in re.finditer(L.replace("(?![\\w.])", "") + r"\s*(?:==|!=)\s*%s(?![\w])" % re.escape(v), body):
                    yield r, a + vm.start(1), a + vm.end(1), vm.group(1)


def find_selector(path, t, m, rules):
    """`... | 0xNN000000` in a function that indexes `table[dispatchType]` with the word it builds: NN is a kind of that table."""
    for r in rules:
        if r["kind"] != "selector":
            continue
        for a, b in top_blocks(m):
            body = m[a:b]
            if not re.search(re.escape(r["table"]) + r"\s*\[\s*dispatchType\s*\]", body):
                continue
            for mm in re.finditer(r"\|\s*(0[xX][0-9a-fA-F]{6,8})(?![\w])", body):  # `x | 0xNN000000`: the kind packed into the word
                if lit_value(mm.group(1)) & 0xffffff == 0:
                    yield r, a + mm.start(1), a + mm.end(1), mm.group(1)


def case_labels(m, i, signed=False):
    """Depth-1 `case N:` labels of the switch whose `{` was just consumed (m[i] is the first character of its body);
    signed: `case -1:` too (the label then includes its minus sign)."""
    sg = r"-?" if signed else r""
    cre = re.compile(r"\bcase\s+(" + sg + r"(?:0[xX][0-9a-fA-F]+|\d+))\s*:")
    depth, n = 1, len(m)
    while i < n and depth:
        c = m[i]
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
        elif depth == 1:
            cm = cre.match(m, i)
            if cm:
                yield cm.start(1), cm.end(1), cm.group(1)
                i = cm.end()
                continue
        i += 1


def find_switch(path, t, m, r, ident):
    index = r"\s*\[[^\]]+\]" if r.get("indexed") else ""
    for sw in re.finditer(r"\bswitch\s*\(\s*(?:\(\w+\)\s*)?((?:\w+(?:\[[^\]]*\])?(?:->|\.))*)(?:%s)%s\s*\)\s*\{" % (ident, index), m):
        if not chain_ok(r, sw.group(1)):
            continue
        if r.get("guard") and not re.search(r.get("switch_guard", r["guard"]), m[max(0, sw.start() - 500):sw.start()]):
            continue
        for s_, e_, txt in case_labels(m, sw.end(), r.get("signed", False)):
            yield r, s_, e_, txt


MINOR_OF_MAJOR = {"FLD_MAJOR_SCHOOL": "minor_school", "FLD_MAJOR_DORM": "minor_dorm", "FLD_MAJOR_PAULOWNIA_MALL": "minor_mall",
                  "FLD_MAJOR_STRIP_MALL": "minor_strip", "FLD_MAJOR_DUNGEON": "minor_dungeon", "FLD_MAJOR_GODAIGO": "minor_godaigo",
                  # R5-E2: the Tartarus block majors share one minor enum (0 generated, 50..53 fixed floors); the Answer's mall reuses the mall minors
                  "FLD_MAJOR_THEBEL": "minor_block", "FLD_MAJOR_ARQA": "minor_block", "FLD_MAJOR_YABBASHAH": "minor_block",
                  "FLD_MAJOR_TZIAH": "minor_block", "FLD_MAJOR_HARABAH": "minor_block", "FLD_MAJOR_ADAMAH": "minor_block",
                  "FLD_MAJOR_JOURNEY_BLOCK_7": "minor_block", "FLD_MAJOR_ANSWER_DUNGEON_41": "minor_block",
                  "FLD_MAJOR_ANSWER_DUNGEON_42": "minor_block", "FLD_MAJOR_ANSWER_DUNGEON_43": "minor_block",
                  "FLD_MAJOR_ANSWER_DUNGEON_44": "minor_block", "FLD_MAJOR_ANSWER_DUNGEON_45": "minor_block",
                  "FLD_MAJOR_ANSWER_DUNGEON_46": "minor_block", "FLD_MAJOR_ANSWER_DUNGEON_47": "minor_block",
                  "FLD_MAJOR_ABYSS_OF_TIME": "minor_abyss", "FLD_MAJOR_ANSWER_PAULOWNIA_MALL": "minor_mall"}


def find_pairminor(path, t, m, rules):
    """`majorId == FLD_MAJOR_X && minorId == N` (either order): N is a minor id of that major's field list. The negated form
    `majorId != FLD_MAJOR_X || minorId != N` is the same pair (a scene that is not in room N of field X)."""
    for r in rules:
        if r["kind"] != "pairminor":
            continue
        L = r"(0[xX][0-9a-fA-F]+|\d+)(?![\w.])"
        for op, join in (("==", r"&&"), ("!=", r"\|\|")):
            # R5-E2: the field helpers copy the major id into a local `major` / `mapMajor` / `fldMajor` (K_FldEvent_AreOrdersAllowed, the NPC talk code)
            maj = r"(?<!\w)(?:\w+(?:\[[^\]]*\])?(?:->|\.))*(?:majorId|fldMajorId|major|mapMajor|fldMajor)\s*" + op + r"\s*(FLD_MAJOR_\w+)"
            mino = r"(?:\w+(?:\[[^\]]*\])?(?:->|\.))*(?:minorId|fldMinorId)\s*" + op + r"\s*" + L
            for mm in re.finditer(maj + r"\s*" + join + r"\s*" + mino, m):
                fam = MINOR_OF_MAJOR.get(mm.group(1))
                if fam:
                    yield dict(r, family=fam), mm.start(2), mm.end(2), mm.group(2)
            for mm in re.finditer(r"(?:\w+(?:\[[^\]]*\])?(?:->|\.))*(?:minorId|fldMinorId)\s*" + op + r"\s*" + L + r"\s*" + join + r"\s*" + maj, m):
                fam = MINOR_OF_MAJOR.get(mm.group(2))
                if fam:
                    yield dict(r, family=fam), mm.start(1), mm.end(1), mm.group(1)


def find_ladder(path, t, m, rules):
    """A variable compared with two or more of the range starts (1000, 2000, ...) in one function: an item id ladder."""
    for r in rules:
        if r["kind"] != "ladder":
            continue
        marks = set(r["marks"])
        pat = re.compile(r"(?<![\w.>])((?:\w+(?:\[[^\]]*\])?(?:->|\.))*\w+)\s*(?:<=|>=|<|>|==|!=)\s*(0[xX][0-9a-fA-F]+|\d+)(?![\w.])")
        for a, b in top_blocks(m):
            hits = {}
            for mm in pat.finditer(m, a, b):
                if lit_value(mm.group(2)) in marks:
                    hits.setdefault(mm.group(1), []).append(mm)
            for var, ms in hits.items():
                if len({lit_value(x.group(2)) for x in ms}) >= 2:
                    for mm in ms:
                        yield r, mm.start(2), mm.end(2), mm.group(2)


def find_bswitch(path, t, m, rules):
    for r in rules:
        if r["kind"] != "bswitch":
            continue
        pat = re.compile(r"\bswitch\s*\(\s*(?:\w+(?:\[[^\]]*\])?(?:->|\.))*(?:bad|badStatus|statusMask)\s*&\s*"
                         r"(?:UNIT_BADSTATUS_STATUS_MASK|0[xX]0*[fF]{5})\s*\)\s*\{")
        for sw in pat.finditer(m):
            depth, i, n = 1, sw.end(), len(m)
            while i < n and depth:
                c = m[i]
                if c == "{":
                    depth += 1
                elif c == "}":
                    depth -= 1
                elif depth == 1:
                    cm = re.compile(r"\bcase\s+(0[xX][0-9a-fA-F]+|\d+)\s*:").match(m, i)
                    if cm:
                        yield r, cm.start(1), cm.end(1), cm.group(1)
                        i = cm.end()
                        continue
                i += 1


def func_ranges(m, name_re):
    out = []
    for a, b in top_blocks(m):
        head = m[max(0, a - 400):a]
        hm = list(re.finditer(r"(?<![\w.>])(%s)\s*\([^;{}]*\)\s*$" % name_re, head))
        if hm:
            out.append((a, b))
    return out


def find_index(path, t, m, rules):
    for r in rules:
        if r["kind"] != "index":
            continue
        for mm in re.finditer(r"(?<![\w])(?:%s)\s*\[\s*(0[xX][0-9a-fA-F]+|\d+)\s*\]" % "|".join(map(re.escape, r["names"])), m):
            yield r, mm.start(1), mm.end(1), mm.group(1)


def find_masks(path, t, m, rules):
    for r in rules:
        for ident in (r.get("ands") or []):
            pat = re.compile(r"(?<![\w])(?:\w+(?:->|\.))*%s\s*&\s*(0[xX][0-9a-fA-F]+|\d+)(?![\w.])" % re.escape(ident))
            for mm in pat.finditer(m):
                yield r, mm.start(1), mm.end(1), mm.group(1)
        for fn in (r.get("andcalls") or []):
            for mm in re.finditer(r"(?<![\w.>])%s\s*\(" % re.escape(fn), m):
                spans, end = split_args(m, mm.end())
                am = re.compile(r"\s*&\s*(0[xX][0-9a-fA-F]+|\d+)(?![\w.])").match(m, end + 1)
                if am:
                    yield r, am.start(1), am.end(1), am.group(1)


def top_blocks(m):
    """(start, end) of every top-level {...} block (function bodies, initialisers)."""
    out, depth, start = [], 0, None
    for i, c in enumerate(m):
        if c == "{":
            if depth == 0:
                start = i
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0 and start is not None:
                out.append((start, i))
    return out


def find_affinity(path, t, m, rules):
    for r in rules:
        getters = r.get("getters")
        if not getters:
            continue
        g = "|".join(getters)
        if not re.search(g, m):
            continue
        for a, b in top_blocks(m):
            body = m[a:b]
            lits = r"(0[xX][0-9a-fA-F]+|\d+)(?![\w.])"
            for gm in re.finditer(r"(?<![\w.>])(?:%s)\s*\(" % g, body):
                spans, end = split_args(body, gm.end())
                am = re.compile(r"\s*&\s*" + lits).match(body, end + 1)
                if am:
                    yield r, a + am.start(1), a + am.end(1), am.group(1)
            vars_ = set(re.findall(r"\b(\w+)\s*=\s*(?:%s)\s*\(" % g, body))
            for v in vars_:
                for vm in re.finditer(r"(?<![\w.>])%s\s*&\s*" % re.escape(v) + lits, body):
                    yield r, a + vm.start(1), a + vm.end(1), vm.group(1)


def replacement(rule_, family_name, kind, s):
    v = lit_value(s)
    if family_name == "badstatus":
        return badstatus_expr(v)
    if family_name == "affinity":
        return affinity_expr(v)
    fam = FAMILIES[family_name]
    if rule_.get("invert"):
        width = rule_["invert"] if isinstance(rule_["invert"], int) and rule_["invert"] is not True else 32
        v = (~v) & ((1 << width) - 1)  # `flags &= 0xfffeffff` clears the bit 0x10000; `u8 flags &= 0xdf` clears 0x20
        nm = fam.name_of(v)
        if nm is None and fam.compose and v:  # `&= ~(A | B)`
            parts, rest = [], v
            for b, n in sorted(fam.by_value.items()):
                if bin(b).count("1") == 1 and rest & b:
                    parts.append(n)
                    rest &= ~b
            if parts and not rest and 1 < len(parts) <= (fam.compose if fam.compose is not True else 3):
                return "~(" + " | ".join(parts) + ")"
        return "~" + nm if nm else None
    if rule_["kind"] == "selector":
        if v & 0xffffff:
            return None
        nm = fam.name_of(v >> 24)
        return "(%s << 24)" % nm if nm else None
    if family_name in ("hitoutcome", "hitkind") and rule_["kind"] in ("mask", "and"):
        defs = {n: b for b, n in fam.by_value.items()}
        if v in fam.by_value:
            return fam.by_value[v]
        parts, rest = [], v
        for b, n in sorted(fam.by_value.items()):
            if rest & b and bin(b).count("1") == 1:
                parts.append(n)
                rest &= ~b
        return " | ".join(parts) if not rest and parts else None
    if rule_.get("min_value") and v < rule_["min_value"]:
        return None
    if kind in ("bound", "ladder", "sub"):
        return rule_.get("bounds", fam.bounds).get(v)
    if v == 0 and not fam.zero_ok and family_name != "element":
        return None  # 0 is the empty slot / "no id" at every site, not the first row of the table
    nm = fam.name_of(v)
    if nm is None and fam.compose and v:  # a flag word that is the OR of several named bits (`frFontMaskFlags(3)`)
        parts, rest = [], v
        for b, n in sorted(fam.by_value.items()):
            if bin(b).count("1") == 1 and rest & b:
                parts.append(n)
                rest &= ~b
        if parts and not rest and 1 < len(parts) <= (fam.compose if fam.compose is not True else 3):  # a long OR of every bit (`&= ~0xff`) names nothing
            return " | ".join(parts)
    return nm


def s_in_call(r, t, a):
    """True when the literal at offset a is a call argument (the rule's calls), where no parentheses are needed."""
    if not r.get("calls"):
        return False
    before = t[max(0, a - 200):a]
    return bool(re.search(r"(?:%s)\s*\([^;]*$" % "|".join(fn for fn, _ in r["calls"]), before)) and not re.search(r"&\s*$", before)


def block_prefix(m, end):
    """Masked text since the innermost open brace, including any completed inner blocks."""
    depth = 0
    for i in range(end - 1, -1, -1):
        if m[i] == "}":
            depth += 1
        elif m[i] == "{":
            if depth == 0:
                return m[i + 1:end]
            depth -= 1
    return m[:end]


def scan(path, only=None):
    t = read(path)
    m = mask_text(t)
    rel = relp(path)
    rules = [r for r in RULES if (not only or r["name"] in only) and (not r.get("files") or re.search(r["files"], rel))]
    return _edits(path, t, selector_candidates(path, t, m, rules, only))


def selector_candidates(path, t, m, rules, only=()):
    """All guarded spans before value lookup or competing-rule resolution (also for a manifest's before image)."""
    found = []
    for gen in (find_calls(path, t, m, rules), find_cmp(path, t, m, rules), find_masks(path, t, m, rules),
                find_affinity(path, t, m, rules), find_ladder(path, t, m, rules), find_bswitch(path, t, m, rules), find_pairminor(path, t, m, rules),
                find_getcmp(path, t, m, rules), find_index(path, t, m, rules), find_selector(path, t, m, rules),
                find_flagbits(path, t, m, rules), find_returns(path, t, m, rules), find_switchexpr(path, t, m, rules)):
        for r, a, b, s in gen:
            # Check the literal's right context before resolving competing rules (e.g. a paired minor ID test).
            if r.get("after") and not re.compile(r["after"]).match(m, b):
                continue
            if r.get("block_guard") and not re.search(r["block_guard"], block_prefix(m, a)):
                continue
            found.append((r, a, b, s))
    if only is None or any(k in only for k in TABLE_FAMILY):
        for tr, node_ in table_sites(path, t, m):
            if only is not None and tr not in only:
                continue
            a, b, tok = node_
            if LIT.match(tok):
                found.append(({"name": tr, "kind": "table", "family": TABLE_FAMILY[tr]}, a, b, tok))
    franges = {r["name"]: func_ranges(m, r["func"]) for r in rules if r.get("func")}
    return [(r, a, b, s) for r, a, b, s in found
            if not r.get("func") or any(x <= a < y for x, y in franges[r["name"]])]


def _edits(path, t, found):
    edits, seen = [], set()
    for r, a, b, s in sorted(found, key=lambda x: (x[1], x[0]["name"])):
        if (a, b) in seen:
            continue
        new = replacement(r, r["family"], r["kind"], s)
        if new is None:
            # another rule may name the same literal (a value its own family refuses): let it try before giving up
            alt = [(r2, s2) for r2, a2, b2, s2 in found if (a2, b2) == (a, b) and r2 is not r]
            for r2, s2 in sorted(alt, key=lambda x: x[0]["name"]):
                cand = replacement(r2, r2["family"], r2["kind"], s2)
                if cand is not None:
                    r, new = r2, cand
                    break
        seen.add((a, b))
        if new and " | " in new and not new.startswith("~(") and (r.get("ands") or r.get("andcalls") or r.get("getters") or r["kind"] == "flagbits") and not s_in_call(r, t, a):
            new = "(" + new + ")"  # `x & A | B` would bind wrong: the OR goes in parentheses
        line = t.count("\n", 0, a) + 1
        edits.append(Edit(r["name"], path, a, b, s, new, line, r["family"]))
    return t, edits


# ------------------------------------------------------------------------------------------------ initialiser tables
class Node:
    """One `{ ... }` of an initialiser: children are Nodes or (start, end, text) scalars."""

    def __init__(self):
        self.items = []


def parse_init(m, i):
    """Parse the brace initialiser starting at m[i] == '{' -> (Node, index after the closing brace)."""
    assert m[i] == "{"
    node, i, n = Node(), i + 1, len(m)
    while i < n:
        c = m[i]
        if c == "}":
            return node, i + 1
        if c == "{":
            child, i = parse_init(m, i)
            node.items.append(child)
        elif c in ", \t\r\n":
            i += 1
        else:
            j = i
            while j < n and m[j] not in ",}":
                j += 1
            tok = m[i:j]
            node.items.append((i, i + len(tok.rstrip()), tok.strip()))
            i = j
    raise ValueError("unterminated initialiser")


def table_node(m, name_re):
    mm = re.search(r"\b(?:%s)\s*\[[^\]]*\]\s*=\s*(?://[^\r\n]*)?\s*\{" % name_re, m)
    if not mm:
        return None
    node, _ = parse_init(m, mm.end() - 1)
    return node


def table_sites(path, t, m):
    """(rule, start, end, text) for the id fields of the data tables in fclCombineMisc.c and fclShopMisc.c."""
    rel = relp(path)
    if rel.endswith("Event/Fcl/fclCombineMisc.c"):
        for name in ("sFclRecipes2Way", "sFclRecipes3Way", "sFclRecipesCross", "sFclRecipesPentagon", "sFclRecipesHexagon"):
            tab = table_node(m, name)
            for rec in (tab.items if tab else []):
                if not isinstance(rec, Node):
                    continue
                yield "fusion-recipe", rec.items[0]  # resultId
                for ing in rec.items[2].items[1].items:  # requirements.entries[]
                    if isinstance(ing, Node):
                        yield "fusion-recipe", ing.items[0]  # FclRecipeIngredient::id (category 0: a persona)
        tab = table_node(m, "sFclCombineRules")
        for rule_ in (tab.items if tab else []):
            if isinstance(rule_, Node):
                yield "fusion-story-rule", rule_.items[1]  # FclCombineRule::personaId: persona the rule applies to
    if rel.endswith("Event/mt_evtMenu.c"):
        for tname, rname in (("gEvtMenuLabelRows", "evtfield-label-row"), ("gEvtNodeOffsetParts", "evtoffset-parts-row")):
            tab = table_node(m, tname)
            for row in (tab.items if tab else []):
                if isinstance(row, Node) and len(row.items) >= 2 and isinstance(row.items[1], Node) and not isinstance(row.items[0], Node):
                    for ent in row.items[1].items[:lit_value(row.items[0][2])]:  # only the first `count` parts of a row are meaningful
                        if not isinstance(ent, Node):
                            yield rname, ent
    if rel.endswith("Event/Fcl/fclShopMisc.c"):
        for mm in re.finditer(r"static\s+FclShopListEntry\s+(\w+)\s*\[[^\]]*\]\s*=\s*(?://[^\r\n]*)?\s*\{", m):
            tab, _ = parse_init(m, mm.end() - 1)
            for ent in tab.items:
                if isinstance(ent, Node):
                    yield "shop-stock-item", ent.items[0]  # FclShopListEntry::id: an item id


TABLE_FAMILY = {"fusion-recipe": "persona", "fusion-story-rule": "persona",
                "shop-stock-item": "item", "evtfield-label-row": "evtfield", "evtoffset-parts-row": "evtoffsetpart"}
TABLE_EVIDENCE = {
    "fusion-recipe": "FclCombineRecipe::resultId and FclRecipeIngredient::id (category 0) of the special fusion tables: "
                     "the rows are the known special fusions (Messiah = Orpheus + Thanatos, Shiva = Rangda + Barong, Norn = "
                     "Clotho + Lachesis + Atropos, Kohryu = the four gods)",
    "fusion-story-rule": "FclCombineRule::personaId is documented `Persona the rule applies to` (flagId / id / bits)",
    "shop-stock-item": "FclShopListEntry::id is handed to datGetItemRecord / FclShopFindRowNode as the item id of the stock row",
    "evtfield-label-row": "gEvtMenuLabelRows[node kind].parts[0 .. count - 1]: the column kinds of that node kind's child list (the draw code switches on "
                          "`*part`, evtMenuDrawChildRow); the entries past `count` are padding",
    "evtoffset-parts-row": "gEvtNodeOffsetParts[node kind].parts[0 .. count - 1]: the parts of the node offset strip of that kind "
                           "(evtMenuNodeOffsetPage switches on the part)",
}


def add_include(text, inc):
    """Add `#include "inc"` after the last #include of the leading include block (EOL style of the file)."""
    if re.search(r'#\s*include\s+"%s"' % re.escape(inc), text):
        return text
    eol = "\r\n" if "\r\n" in text else "\n"
    lines = text.splitlines(True)
    last, pos, started = None, 0, False
    for ln in lines:
        st = ln.strip()
        if re.match(r"#\s*include\b", st):
            last, started = pos + len(ln.rstrip("\r\n")), True
        elif started and st and not (st.startswith(("#", "//", "/*", "*")) or st == "extern \"C\" {"):
            break
        pos += len(ln)
    if last is None:
        return None
    return text[:last] + eol + '#include "%s"' % inc + text[last:]


FCL_IDS = "Event/Fcl/fclCombineIds.h"
EVT_IDS, EVT_MENU_IDS = "Event/mt_evtIds.h", "Event/mt_evtMenuIds.h"
FAMILY_INCLUDE = {"evtnode": EVT_IDS, "evtunitmode": EVT_IDS, "evtcevent": EVT_IDS, "evtpool": EVT_IDS, "evtpm1": EVT_IDS, "evtpm2": EVT_IDS,
                  "evtpm3": EVT_IDS, "evtflag": EVT_IDS, "evtpage": EVT_MENU_IDS, "evtfield": EVT_MENU_IDS, "evtwindow": EVT_MENU_IDS,
                  "evtoffsetpart": EVT_MENU_IDS,
                  "fldfloor": "Kosaka/Field/k_dungeon.h", "fldenemy": "Kosaka/Field/k_unit.h", "fldencount": "Kosaka/Field/k_encount.h",
                  "fldphase": "Kosaka/Field/k_field.h", "fldbtleff": "Kosaka/Field/k_field.h", "fldcamtype": "Kosaka/Field/k_fldCamera.h",
                  "fldevent": "Kosaka/Field/k_event.h", "fldmovepoint": None, "dungeoncellopen": "Kosaka/Field/k_field.h",
                  "dungeoncellpattern": "Kosaka/Field/k_field.h",
                  "fldpartyspread": "Yajima/y_misc_internal.h", "fldpartycombat": "Yajima/y_misc_internal.h", "yfollowermode": "Yajima/y_misc_internal.h",
                  "yreportproc": "Yajima/y_misc_internal.h", "yaidkind": "Yajima/y_misc_internal.h", "ydirection": "Yajima/y_misc_internal.h",
                  "adminiseq": "Main/admini.h", "memres": "Kernel/h_memcard.h", "memio": "Kernel/h_memcard.h", "memsave": "Kernel/h_memcard.h",
                  "memfile": "Kernel/h_memcard.h", "memfree": "Kernel/h_memcard.h",
                  "hsndbank": "hsndIds.h", "hsndchannel": "hsndIds.h", "hsndslot": "hsndIds.h", "hsndstream": "hsndIds.h", "hsndfile": "hsndIds.h",
                  "hsfdkind": "h_sfd_async.h", "hsfdstate": "h_sfd_async.h", "hsfdid": "h_sfdply.h", "kwlnscope": "Kernel/Kwln/kwlnTask.h",
                  "kwlnprio": "Kernel/Kwln/kwlnTask.h", "kwlnprioband": "Kernel/Kwln/kwlnTask.h", "kwlnflag": "Kernel/Kwln/kwln.h", "hpadmode": "h_pad.h",
                  "gsreg": None, "dmatag": None, "rtfs": "h_cdvd.h",
                  "mdlefflayer": "Graphics/Model/mdlEffectIds.h", "mdleffkind": "Graphics/Model/mdlEffectIds.h", "mdleffslot": "Graphics/Model/mdlEffectIds.h",
                  "btleplkind": "Graphics/Model/mdlEffectIds.h", "btleplfade": "Graphics/Model/mdlEffectIds.h", "tlpflag": "Graphics/Model/mdlEffectIds.h",
                  "mdlefftex": "Graphics/Model/mdlEffectIds.h", "mdlflag": "Graphics/Model/mdlManager.h", "mdlanimflag": "Graphics/Model/mdlManager.h",
                  "mdllookflag": "Graphics/Model/mdlManager.h", "mdlshadowflag": "Graphics/Model/mdlManager.h", "mdlchunk": "Graphics/Model/mdlManager.h",
                  "rpmatfx": "rw/rpmatfx.h", "gstdraw": "Camp/DrawTransition.h", "gstpos": "Camp/DrawTransition.h", "gstfade": "Camp/DrawTransition.h",
                  "partypanel": "h_permixefc.h", "partypnldraw": None, "mixraid": None, "btlesc": None, "maestrocutin": "h_maestro.h", "perefect2": None,
                  "aftercmd": "Graphics/Effect/effAfterIds.h", "afpackkind": "Graphics/Effect/effAfterIds.h", "afterribbon": "Graphics/Effect/effAfterIds.h",
                  "tmxformat": "tmx.h", "mdlwpnslot": "Graphics/Model/mdlManager.h", "mdlhelper": "Graphics/Model/mdlManager.h", "mdltype": "Graphics/Model/mdlManager.h", "campmenupage": None, "campsystemrow": None, "campconfigrow": None, "campfrcmd": None,
                  "itfwindow": "itfMesIds.h", "itfpnl": "itfMesIds.h", "itfmesflag": "itfMesIds.h", "itfvar": "itfMesIds.h", "itfclub": "itfMesIds.h", "itfrowstate": "itfMesIds.h", "itfchoicestate": "itfMesIds.h",
                  "frstate": "frFontIds.h", "frglyph": "frFontIds.h", "freffect": "frFontIds.h", "fralign": "frFontIds.h", "frwait": "frFontIds.h",
                  "nmcmdflag": "nmCmdListIds.h", "nmcmdstate": "nmCmdListIds.h", "nmcmdupdate": "nmCmdListIds.h", "nmmeswin": "nmMesWindow.h", "mcmsg": "mc.h",
                  "mcop": None, "mcmsgkind": None, "mcwin": None, "oproot": None, "opwait": None, "opmenu": None, "oplogo": None, "edscrollcmd": None,
                  "edscrollflag": None, "edsrmode": None, "brpstate": "Main/OpEd/op_fade_mid.h", "brpflag": "Main/OpEd/op_fade_mid.h",
                  "brpreward": "Main/OpEd/op_fade_mid.h", "personalearn": "Main/Battle/Data/datPersonaTypes.h",
                  "mtsceneease": "Scene/mt_scene.h",
                  "fldmajorrange": "Kosaka/Field/k_majorIds.h",
                  "datscriptterm": "Main/Battle/Data/datScript.h", "comueventno": "comuTimerSequence.h", "comuflagbank": "g_flags.h",
                  "sflcardtype": "Main/Social/sfl_ids.h", "sflcardstate": "Main/Social/sfl_ids.h", "sflpanelmode": "Main/Social/sfl_ids.h",
                  "sflgroundmode": "Main/Social/sfl_ids.h", "comukind": "comuSasoiData.h", "comustate": "comuSasoiData.h",
                  "aigesstate": "datCalendar.h", "calcond": "datCalendarCondition.h", "moonphase": "datCalendar.h", "hpad": "h_pad.h",
                  "fclmsg": FCL_IDS, "fclspread": FCL_IDS, "fclmenu": FCL_IDS, "fclfuse": FCL_IDS, "fclnode": FCL_IDS, "fclpanel": FCL_IDS,
                  "fclnodephase": FCL_IDS, "fclspreadstate": FCL_IDS, "fclstate": FCL_IDS, "fcllist": FCL_IDS, "fclconfirm": FCL_IDS,
                  "fclmain": FCL_IDS, "fclresult": FCL_IDS, "fclsession": FCL_IDS,
                  "aiaction": "GameIds/aiActionWords.h", "sociallink": "GameIds/socialLinkIds.h", "aipick": "GameIds/aiPickIds.h", "btlcommand": "GameIds/btlCommandIds.h", "encount": "GameIds/encountIds.h",
                  "skillcost": "Battle/btlSkillData.h", "skilltype": "Battle/btlSkillData.h", "skillclass": "Battle/btlSkillData.h", "skilleffect": "Battle/btlSkillData.h", "equipeffect": "GameIds/equipEffectIds.h", "elementmask": "GameIds/elementIds.h", "minor_school": "Kosaka/Field/k_minorIds.h", "minor_dorm": "Kosaka/Field/k_minorIds.h",
                  "minor_mall": "Kosaka/Field/k_minorIds.h", "minor_strip": "Kosaka/Field/k_minorIds.h",
                  "minor_dungeon": "Kosaka/Field/k_minorIds.h", "minor_godaigo": "Kosaka/Field/k_minorIds.h", "minor_block": "Kosaka/Field/k_minorIds.h", "minor_abyss": "Kosaka/Field/k_minorIds.h", "hitoutcome": "GameIds/hitIds.h", "hitkind": "GameIds/hitIds.h", "flag": "g_flags.h", "aicond": "GameIds/aiConditionIds.h", "fldmajor": "Kosaka/Field/k_majorIds.h", "genus": "Main/Battle/Data/datUnit.h", "aitactic": "GameIds/aiTactic.h", "equiptype": "GameIds/equipTypes.h",
                  "weapontype": "GameIds/equipTypes.h", "caltime": "datCalendar.h", "calmonth": "datCalendar.h",
                  "calday": "datCalendar.h", "pc": "pcId.h", "actionstate": "Battle/btlAction.h", "btlstate": "Battle/btlMain.h", "camstate": "Battle/btlCamera.h",
                  "pc": "pcId.h", "skill": "GameIds/skillIds.h", "persona": "GameIds/personaIds.h", "char": "GameIds/charIds.h",
                  "item": "GameIds/itemIds.h", "arcana": "GameIds/arcanaIds.h", "element": "GameIds/elementIds.h",
    "evtmovieformat": EVT_IDS, "evtcamerares": EVT_IDS, "evtcameramode": EVT_IDS,
    "yenemode": "Yajima/y_misc_internal.h", "yformation": "Yajima/y_misc.h",
    "btlactionflag": "Battle/btlAction.h",
    "btlencountflag": "Battle/battle.h",
    "btlflag": "Battle/battle.h",
    "btlformationplace": "Battle/btlFormationState.h",
    "btlorderflag": "Battle/btlOrder.h",
    "btlsoundevent": "Battle/btlEfficacy.h",
    "btlunitmodelmode": "Battle/btlUnit.h",
    "btlvoiceselector": "Battle/btlVoice.h",
    "bcmmenu": "Main/Battle/Cmd/bcm_ids.h", "bcmwheel": "Main/Battle/Cmd/bcm_ids.h",
    "bcmrow": "Main/Battle/Cmd/bcm_ids.h", "bcmsupport": "Main/Battle/Cmd/bcm_ids.h",
    "bcmflag": "Main/Battle/Cmd/bcm_ids.h", "bprootflag": "Main/Battle/Panel/bp_rootIds.h",
    "bcmpanellist": "Main/Battle/Panel/bp_rootIds.h", "bppmainflag": "Main/Battle/Panel/bp_rootIds.h",
    "brcardflag": "Main/Battle/Result/br_cardIds.h", "brcardstate": "Main/Battle/Result/br_cardIds.h",
    "brrootstate": "Main/Battle/Result/br_cardIds.h",
    **dict.fromkeys(("fc2item", "fc2cmd", "fc2rowmenu", "fc2shopmode", "fc2shopnode", "fc2category", "fc2ui", "fc2casset", "fc2sasset",
                     "fc2itemflag", "fc2poolflag", "fc2workflag", "fc2attrs", "fc2rowflag", "fc2bankflag"), "Event/Fcl/fclRound2Ids.h"),
    "fc2display": "nmCmdListIds.h", "fc2status": "nmCmdListIds.h",
    "r2skystate": "rw/rwcore.h", "r2kwlndestroy": "Kernel/Kwln/kwlnTask.h", "r2maestroprio": "Kernel/Kwln/kwlnTask.h",
    "r2scenestate": None, "r2streamstate": None, "r2packstate": "h_maestro.h", "r2choicecond": "frFontIds.h",
    "r2campcategory": "Camp/h_camp.h", "r2geomkind": "eff_geometry_block_internal.h",
                  "badstatus": "Main/Battle/Data/datUnit.h", "affinity": "GameIds/elementIds.h"}


def report(base):
    """Net new uses of each name family in src/ since BASE (added minus removed identifier occurrences of `git diff -U0`)."""
    import subprocess
    fam_of = {}
    for fname, fam in FAMILIES.items():
        for v, n in fam.by_value.items():
            fam_of[n] = fname
        for v, n in fam.bounds.items():
            fam_of[n] = fname
    for prefix, fname in (("UNIT_BADSTATUS_", "badstatus"), ("AFFINITY_", "affinity")):
        for n in parse_defines("include/Main/Battle/Data/datUnit.h" if prefix == "UNIT_BADSTATUS_" else "include/GameIds/elementIds.h",
                               prefix):
            fam_of[n] = fname
    out = subprocess.run(["git", "diff", "-U0", base, "--", "src"], cwd=ROOT, capture_output=True).stdout.decode("latin-1")
    per_fam, per_mod, per_pair = collections.Counter(), collections.Counter(), collections.Counter()
    cur = None
    for ln in out.splitlines():
        if ln.startswith("+++ b/"):
            cur = ln[6:]
        elif ln.startswith("---") or ln.startswith("+++") or not ln or ln[0] not in "+-":
            continue
        else:
            sign = 1 if ln[0] == "+" else -1
            for tok in re.findall(r"\b[A-Z][A-Z0-9_]{2,}\b", ln[1:]):
                f = fam_of.get(tok)
                if f:
                    mod = "/".join(cur.split("/")[:2]) if cur.count("/") >= 2 else cur
                    per_fam[f] += sign
                    per_mod[mod] += sign
                    per_pair[(f, mod)] += sign
    print("net new name uses per family:")
    for f, n in per_fam.most_common():
        print("  %-12s %5d" % (f, n))
    print("per module (src/<dir>):")
    for mod, n in per_mod.most_common():
        print("  %-28s %5d" % (mod, n))
    print("total", sum(per_fam.values()))


# ------------------------------------------------------------------------------------------------ --check: reviewed proposal rows against the rules
MACHINE_KEY = re.compile(r"^(?:F:[\w]+(?:::\(anonymous:(?:\w+/)*\w+\))?\.[\w]+|G:\w+|L:\w+:\w+|C:\w+|A:\w+:\d+)(?:\[\])?$")


def parse_value(cell):
    """Leading integer of a `value` cell (`0x4`, `4`, `0x4 (bit 2)`, `1 << 3`), else None."""
    m = re.match(r"^\s*(?:(\d+)\s*<<\s*(\d+)|(-?0[xX][0-9a-fA-F]+|-?\d+))", cell or "")
    if not m:
        return None
    return (int(m.group(1)) << int(m.group(2))) if m.group(1) else int(m.group(3), 0)


def read_proposal_rows(path):
    """Rows of a proposal / reviewed-proposal TSV in the r2-*-enums.tsv format -> [dict(enum, key, constant, value, confidence, verdict, src)].

    The format is `enum, key, constant, value, confidence, evidence, provisional_tag` (tools/magic_dossier.py writes it). A header row
    (`enum`, `key`, `constant`/`enumerator`, `value`, `confidence`, `verdict`: any order, any subset) re-maps the columns, which is how the
    older lane files (`enum, enumerator, value, confidence, evidence`) are read; an empty enum cell repeats the one above."""
    cols = {"enum": 0, "key": 1, "constant": 2, "value": 3, "confidence": 4, "verdict": None}
    alias = {"enum": "enum", "key": "key", "constant": "constant", "constants": "constant", "enumerator": "constant", "name": "constant",
             "value": "value", "values": "value", "confidence": "confidence", "verdict": "verdict"}
    rows, last_enum, have_header = [], "", False
    for n, line in enumerate(read(path).splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        cells = line.split("\t")
        low = [c.strip().lower().split(" ")[0] for c in cells]
        if not have_header and "confidence" in low and "enum" in low:
            cols = {alias[c]: i for i, c in enumerate(low) if c in alias}
            cols.setdefault("key", None)
            have_header = True
            continue
        have_header = True

        def cell(name):
            i = cols.get(name)
            return cells[i].strip() if i is not None and i < len(cells) else ""

        enum = cell("enum") or last_enum
        last_enum = enum
        rows.append({"enum": enum.split(" ")[0], "key": cell("key"), "constant": cell("constant"), "value": parse_value(cell("value")),
                     "confidence": cell("confidence").lower(), "verdict": cell("verdict").lower(), "src": "%s:%d" % (os.path.basename(path), n)})
    return rows


def census_literals(path):
    """{(key, value): [(file, line)]} of the magic records of a `tools/readability.py --raw` file (the census' own definition of a literal)."""
    with open(path, encoding="utf-8") as f:
        raw = json.load(f)["raw"]
    out = collections.defaultdict(list)
    for rel, line, col, key, ctx, val, enum in raw["magic"]:
        for v in {val, val & 0xffffffff}:      # a signed literal is also the word it spells
            out[(key, v)].append((rel, line))
    return out


#: rule kinds whose selector is not a plain member / argument name (an expression, a table, a ladder...): they cannot be matched to a census key by name
_OPAQUE_KINDS = ("switchexpr", "ret", "ladder", "pairminor", "selector", "bswitch", "index", "affinity", "getcmp")


def rule_covers_key(r, key):
    """True when rule `r` selects the sites of the census key `key` (`F:Struct.field`, `A:callee:N`, `L:function:local`, `G:name`, `C:callee`):
    the member / argument / local / global / getter it names. A rule whose selector is an expression or a table is assumed to cover it."""
    base = key[2:][:-2] if key.endswith("[]") else key[2:]
    names = list(r.get("names", ())) + list(r.get("ands", ()))        # `ands`: members tested with `x->member & literal`
    if key[0] == "F":
        field = base.rpartition(".")[2]        # the LAST dot: an owner spelled with a path has dots (magic_owner.split_field_key)
        hit = field in names or (r["kind"] == "flagbits" and r.get("member", "flags") == field)
    elif key[0] == "A":
        callee, pos = base.split(":")[:2]
        hit = (callee, int(pos)) in [tuple(c) for c in r.get("calls", ())] or (
            bool(r.get("param")) and int(pos) in proto_index().get(r["param"], {}).get(callee, ()))
    elif key[0] == "L":
        fn, local = base.split(":")[:2]
        hit = (local in names or (r["kind"] == "flagbits" and r.get("member", "flags") == local)) and (
            not r.get("func") or bool(re.search(r["func"], fn)))
    elif key[0] == "G":
        hit = base in names
    else:
        hit = base in r.get("getters", ())
    return hit or r["kind"] in _OPAQUE_KINDS


def check_rows(rows, files=None, census=None):
    """Status of each reviewed row: ok | skipped | unreadable | no-constant | value-differs | no-rule | no-rule-for-key | literal-left | census-left.

    A row is `ok` when its constant is in a family's header with the row's value, some rule (Python or config/enum_rules.txt) is on that family
    (and, when the row's key is a census key, selects that key), and no site such a rule selects still writes the value as a literal (and,
    with a census, no site of the row's key does)."""
    by_const = collections.defaultdict(list)
    for fname, fam in FAMILIES.items():
        for nm in fam.all_names:
            by_const[nm].append(fname)
    rules_of = collections.defaultdict(list)
    for r in RULES:
        rules_of[r["family"]].append(r["name"])
        if r["kind"] == "pairminor":         # the minor id families are picked per major by the pair rule (MINOR_OF_MAJOR), not by a family of their own
            for minor_family in sorted(set(MINOR_OF_MAJOR.values())):
                rules_of[minor_family].append(r["name"])
    results, need_scan = [], collections.defaultdict(set)
    for row in rows:
        res = dict(row, status="ok", detail="", family=None, rules=[])
        results.append(res)
        if row["confidence"] not in ("high", "medium") or row["verdict"].startswith(("reject", "wrong")):
            res["status"], res["detail"] = "skipped", "confidence `%s` / verdict `%s`: only reviewed high / medium rows are applied" % (row["confidence"], row["verdict"])
            continue
        if row["value"] is None or not row["constant"]:
            res["status"], res["detail"] = "unreadable", "no constant or no leading integer in the value cell"
            continue
        fams = by_const.get(row["constant"], [])
        if not fams:
            res["status"] = "no-constant"
            res["detail"] = "no family has `%s`: add it to the enum / #define group in the header, and declare a family for a new header " \
                            "(`family` record in config/enum_rules.txt)" % row["constant"]
            continue
        good = [f for f in fams if FAMILIES[f].all_names[row["constant"]] == row["value"]]
        if not good:
            res["status"] = "value-differs"
            res["detail"] = "%s is %s in the header, the row says %s" % (row["constant"], ", ".join(hex(FAMILIES[f].all_names[row["constant"]]) for f in fams), hex(row["value"]))
            continue
        res["family"], res["rules"] = good[0], [n for f in good for n in rules_of.get(f, [])]
        if not res["rules"] and any(FAMILIES[f].decl_only for f in good):
            res["detail"] = "declaration-only family %s: the constant is in the header, no site to rewrite" % good[0]
            continue
        if not res["rules"]:
            res["status"] = "no-rule"
            res["detail"] = "family %s has no rule: write a `rule` record in config/enum_rules.txt (python tools/magic_dossier.py KEY --rule drafts one)" % good[0]
            continue
        mkey = row["key"].split(" ")[0]
        if MACHINE_KEY.match(mkey):          # a census key: the rule must select THAT member / argument, not just share the family
            by_name = {r["name"]: r for r in RULES}
            covering = [n for n in res["rules"] if rule_covers_key(by_name[n], mkey)]
            if not covering:
                res["status"] = "no-rule-for-key"
                res["detail"] = "family %s has rules (%s) but none selects %s: write one (python tools/magic_dossier.py %s --rule drafts it)" % (
                    good[0], ", ".join(res["rules"][:3]) + (" ..." if len(res["rules"]) > 3 else ""), mkey, mkey)
                continue
            res["rules"] = covering
        need_scan[tuple(sorted(res["rules"]))].add(row["value"])
    # literals a rule would still replace (the rules of the rows' families only: a scan of every rule is the plain inventory)
    left = collections.defaultdict(list)
    wanted = sorted({n for names in need_scan for n in names})
    if wanted:
        for p in (files or list(c_files())):
            _t, edits = scan(p, set(wanted))
            for e in edits:
                if e.new is not None:
                    left[(e.rule, lit_value(e.old))].append("%s:%d" % (relp(p), e.line))
    for res in results:
        if res["status"] != "ok":
            continue
        hits = [s for n in res["rules"] for s in left.get((n, res["value"]), [])]
        if hits:
            res["status"], res["detail"] = "literal-left", "%d site(s) a rule would rewrite (run --apply %s): %s" % (len(hits), " ".join(res["rules"][:3]), ", ".join(hits[:4]))
        elif census is not None and MACHINE_KEY.match(res["key"].split(" ")[0]):
            hits = census.get((res["key"].split(" ")[0], res["value"]), [])
            if hits:
                res["status"] = "census-left"
                res["detail"] = "%d site(s) of key %s still write the literal and no rule selects them: %s" % (len(hits), res["key"].split(" ")[0], ", ".join("%s:%d" % h for h in hits[:4]))
    return results


def run_check(args):
    """`--check`: the rule file is well formed; with --rows every reviewed row has a rule and no listed literal is left. Exit status 1 otherwise."""
    problems = rule_file_problems()
    errors = [p for p in problems if "WARNING" not in p]
    print("rule file %s: %d famil(ies), %d rule(s); %d Python rule(s); %d problem(s), %d warning(s)" % (
        os.path.relpath(RULE_FILE, ROOT).replace("\\", "/"), len(_FILE_FAMILY_SPECS), len(_FILE_RULES), NPY_RULES, len(errors), len(problems) - len(errors)))
    for p in problems:
        print("  " + p)
    unused = sorted(set(FAMILIES) - {r["family"] for r in RULES} - set(TABLE_FAMILY.values()) - set(MINOR_OF_MAJOR.values()))
    if unused:
        print("families with no rule: %s" % ", ".join(unused))
    failed = bool(errors)
    if args.rows:
        census = census_literals(args.raw) if args.raw else None
        rows = [r for p in args.rows for r in read_proposal_rows(p if os.path.isabs(p) else os.path.abspath(p))]
        files = [os.path.join(ROOT, f) if not os.path.isabs(f) else f for f in args.files] if args.files else None
        results = check_rows(rows, files, census)
        count = collections.Counter(r["status"] for r in results)
        shown = 0
        for r in results:
            if r["status"] not in ("ok", "skipped"):
                shown += 1
                if shown <= args.limit:
                    print("  %-14s %s %s %s = %s: %s" % (r["status"].upper(), r["src"], r["enum"], r["constant"] or "?",
                                                         hex(r["value"]) if r["value"] is not None else "?", r["detail"]))
        if shown > args.limit:
            print("  ... %d more unfinished row(s) (--limit N shows more, --json FILE has them all)" % (shown - args.limit))
        print("rows: %d (%s)" % (len(results), ", ".join("%s %d" % kv for kv in sorted(count.items()))))
        failed = failed or any(v for k, v in count.items() if k not in ("ok", "skipped"))
        if args.json:
            json.dump(results, open(args.json, "w"), indent=0)
    print("check: " + ("FAILED" if failed else "ok"))
    return 1 if failed else 0


def export_rules(path):
    """`--export-rules FILE|-`: every rule of this tool (the Python ones and the file's own) in the file format."""
    text = "\n\n".join(rule_to_text(r) for r in RULES) + "\n"
    if path == "-":
        sys.stdout.write(text)
    else:
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write(text)
        print("wrote %d rule(s) to %s" % (len(RULES), path))


def main(argv=None):
    global FAMILIES
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--apply", nargs="*", metavar="RULE", help="rewrite the files (all rules, or only the named ones)")
    ap.add_argument("--list", metavar="RULE")
    ap.add_argument("--files", nargs="*")
    ap.add_argument("--json")
    ap.add_argument("--src", help="scan this copy of src/ instead of the tree's own (counts what the rules would do there)")
    ap.add_argument("--rules", action="store_true", help="print the rule table (markdown)")
    ap.add_argument("--report", metavar="BASE", help="count the net new name uses per family and module since git rev BASE")
    ap.add_argument("--unnamed", action="store_true", help="list the literals that have no real name")
    ap.add_argument("--check", action="store_true",
                    help="validate config/enum_rules.txt (syntax, families, rules); with --rows also that every reviewed proposal row has a "
                         "family constant of that value, a rule, and no literal left; exit 1 on any problem")
    ap.add_argument("--rows", nargs="+", metavar="TSV",
                    help="reviewed proposal TSVs (enum, key, constant, value, confidence, ...: the r2-*-enums.tsv rows, tools/magic_dossier.py --skeleton) for --check")
    ap.add_argument("--raw", metavar="FILE",
                    help="with --check --rows: a `tools/readability.py --raw` file; rows with a census key (F:/A:/L:/G:/C:) must also have no site of that key left")
    ap.add_argument("--limit", type=int, default=40, help="with --check --rows: unfinished rows to print (default 40)")
    ap.add_argument("--export-rules", metavar="FILE", help="write every rule of this tool in the config/enum_rules.txt format (FILE or - for stdout)")
    ap.add_argument("--rule-file", metavar="FILE",
                    help="also load the family / rule records of FILE (config/enum_rules.txt format): try a drafted rule with --list / --check before committing it")
    args = ap.parse_args(argv)
    if args.rule_file:
        fams, rules, probs = parse_rule_text(_read_utf8(args.rule_file), os.path.basename(args.rule_file))
        _FILE_FAMILY_SPECS.extend(fams)
        _FILE_RULES.extend(rules)
        RULE_FILE_PROBLEMS.extend(probs)
        RULES.extend(rules)
    FAMILIES = load_families()
    if args.check:
        sys.exit(run_check(args))
    if args.export_rules:
        export_rules(args.export_rules)
        return
    problems = rule_file_problems()
    if [p for p in problems if "WARNING" not in p]:
        for p in problems:
            print("enum_sites: " + p, file=sys.stderr)
        sys.exit("enum_sites: config/enum_rules.txt has problems (python tools/enum_sites.py --check lists them); nothing was scanned or rewritten")
    if args.src:
        global SRC_ROOT
        SRC_ROOT = os.path.abspath(args.src)
    if args.rules:
        print("| rule | kind | family | evidence |\n| --- | --- | --- | --- |")
        for r in RULES:
            print("| `%s` | %s | %s | %s |" % (r["name"], r["kind"], r["family"], r["evidence"].replace("|", "/")))
        return
    if args.report:
        report(args.report)
        return
    only = set(args.apply) if args.apply else ({args.list} if args.list else None)
    files = [os.path.join(ROOT, f) if not os.path.isabs(f) else f for f in args.files] if args.files else list(c_files())
    total = collections.Counter()
    per_file = collections.defaultdict(collections.Counter)
    skipped = collections.Counter()
    results = []
    for p in files:
        t, edits = scan(p, only)
        good = []
        for e in edits:
            if e.new is None:
                skipped[e.rule] += 1
                if args.unnamed:
                    print("UNNAMED %s %s:%d %s" % (e.rule, relp(p), e.line, e.old))
                continue
            good.append(e)
            total[e.rule] += 1
            per_file[relp(p)][e.rule] += 1
            results.append((e.rule, relp(p), e.line, e.old, e.new))
            if args.list == e.rule:
                print("%s:%d  %s -> %s" % (relp(p), e.line, e.old, e.new))
        if args.apply is not None and good:
            out = t
            for e in sorted(good, key=lambda e: -e.start):
                new = e.new
                out = out[:e.start] + new + out[e.end:]
            for fam in sorted({e.family for e in good}):
                inc = FAMILY_INCLUDE[fam]
                if inc is None:  # the enum is defined in the unit itself
                    continue
                res = add_include(out, inc)
                if res is None:
                    print("NO INCLUDE ANCHOR", p, inc)
                else:
                    out = res
            open(p, "wb").write(out.encode("latin-1"))
    print("sites per rule:", dict(total), "no real name (left as literal):", dict(skipped))
    if not args.list:
        for f, c in sorted(per_file.items(), key=lambda kv: -sum(kv[1].values()))[:40]:
            print("  %-48s %s" % (f, dict(c)))
    if args.json:
        json.dump(results, open(args.json, "w"), indent=0)


if __name__ == "__main__":
    main()
