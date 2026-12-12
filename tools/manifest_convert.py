#!/usr/bin/env python3
"""Converters from the existing sheet dialects to manifest rows (tools/manifest.py), so that HELD rows of earlier lanes carry over.

Every lane wrote its own TSV: the reviewed magic-number rows (`r5erev-e1..e4.tsv`: four column layouts), the apply sheets (`R5-APPLY-e1/e2.tsv`:
group / seq / file / item / detail; `R5-APPLY-e3.tsv`, `R5-APPLY-e4.tsv`: other layouts), the stragglers sheet (`R5-APPLY-s.tsv`), the round-4 field and
data sheets (`R4-APPLY-battle / field / engine / uicalpers.tsv`), the run-evidence verdicts (`runev-1.tsv` + `runevrev.tsv`) and the plan JSONs of
`tools/rename.py`, `rename_data.py`, `rename_fields.py`. A dialect is recognised by its header row (or, for the headerless uicalpers sheet, by its
shape); a sheet in an unknown layout is an ERROR naming the header it has, never a silent empty conversion.

    python tools/manifest_convert.py auto  SHEET.tsv [SHEET2.tsv ...] -o out.manifest.jsonl --lane r5e1 --base a2f805bf98
    python tools/manifest_convert.py enum-review r5erev-e1.tsv --apply-sheet R5-APPLY-e1.tsv -o e1.manifest.jsonl
    python tools/manifest_convert.py plan PLAN.json -o plan.manifest.jsonl --kind field

What is carried over and how (the mapping is a policy, written here so a reviewer can argue with it):

  enum review rows   ACCEPT-HIGH / RENAME(HIGH) / reviewer-add HIGH -> `approved` (convert); ACCEPT-MEDIUM / MEDIUM -> `held` (the owner has not ruled that
                     MEDIUM constants are applied as provisional: r5-common.md); AGREE-LOW / LOW -> `held` (LOW is never applied); AGREE-NUMERIC /
                     NUMERIC -> `numeric-candidate`; CROSS-LANE-OK / OWNED-* -> `held` (another lane owns the header or the sites); a row with no
                     single value (`all 6 values`) -> `manual`. e2 unresolved prose, split or truncated cells are held with the original sheet fields.
                     Only simple identifiers give `const` rows. Masks/ORs are check-only expressions; the rule text freezes the selector guards.
  apply sheet rows   rule / family records are copied VERBATIM from the rules files the sheet names (`rule` / `family` rows, status from the sheet);
                     header rows give the header file of each enum tag; every other row (hand edits, renames of existing constants, notes) becomes a
                     `manual` row carrying the sheet text, `held` when the sheet holds it.
  stragglers / r4    function, data and field rows with their evidence; HIGH -> approved, MEDIUM -> approved as `provisional` (they are provisional by
                     the owner's earlier ruling for names), LOW and `D-NOT-APPLIED` -> held; retypes, splits, comments, moves -> `manual`.
  runev              `PROMOTE` -> approved `verdict`/promote, KEEP-PROVISIONAL / inconclusive -> held, contradicted -> held (rename pending review).
"""
from __future__ import annotations

import argparse
import csv
import fnmatch
import io
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import manifest as MF  # noqa: E402

csv.field_size_limit(1 << 24)


class ConvertError(ValueError):
    """A sheet is in a layout no converter knows, or a file it names cannot be read."""


# ------------------------------------------------------------------------------------------------------------- reading
def read_sheet(path):
    """-> (comment lines, header cells, rows as lists). The header is the first non-comment line (a headerless sheet: header None)."""
    text = Path(path).read_bytes().decode("utf-8")
    comments, rows = [], []
    for line in text.splitlines():
        if not line.strip():
            continue
        if line.startswith("#"):
            comments.append(line)
            continue
        rows.append(line.split("\t"))
    return comments, rows[0] if rows else None, rows[1:]


def cell(row, header, name):
    try:
        i = header.index(name)
    except ValueError:
        return ""
    return row[i].strip() if i < len(row) else ""


ENUM_DIALECTS = {
    # name: (header cells that identify it, {field: column})
    "e1": (("kind", "key", "current", "proposed", "verdict", "final", "confidence", "unsure", "missing", "reason", "enum", "value", "sites", "constant", "proposer_row", "rule"),
           {"kind": "kind", "family": "enum", "key": "key", "constant": "final", "value": "value", "confidence": "confidence", "verdict": "verdict",
            "unsure": "unsure", "missing": "missing", "reason": "reason", "sites": "sites", "rule": "rule", "proposed": "proposed"}),
    "e2": (("kind", "enum", "key", "proposed", "value", "proposer_conf", "verdict", "final", "confidence", "unsure", "missing", "reason", "sites", "rule"),
           {"kind": "kind", "family": "enum", "key": "key", "constant": "final", "value": "value", "confidence": "confidence", "verdict": "verdict",
            "unsure": "unsure", "missing": "missing", "reason": "reason", "sites": "sites", "rule": "rule", "proposed": "proposed"}),
    "e3": (("kind", "key", "current", "proposed", "verdict", "final", "confidence", "unsure", "missing", "reason", "enum", "value", "sites", "constant"),
           {"kind": "kind", "family": "enum", "key": "key", "constant": "final", "value": "value", "confidence": "confidence", "verdict": "verdict",
            "unsure": "unsure", "missing": "missing", "reason": "reason", "sites": "sites", "proposed": "proposed"}),
    "e4": (("kind", "enum", "key", "constant", "value", "proposer_conf", "verdict", "final_constant", "confidence", "unsure", "missing", "sites", "reason"),
           {"kind": "kind", "family": "enum", "key": "key", "constant": "final_constant", "value": "value", "confidence": "confidence", "verdict": "verdict",
            "unsure": "unsure", "missing": "missing", "reason": "reason", "sites": "sites", "proposed": "constant"}),
}

#: reviewer verdict -> (status, hold reason or None). Prefix match, upper case.
VERDICT_STATUS = [
    ("ACCEPT-HIGH", ("approved", None)),
    ("RENAME", ("approved", None)),
    ("ACCEPT-MEDIUM", ("held", "MEDIUM constant: applied only as a provisional name, and the owner has not ruled that enum constants may be provisional")),
    ("AGREE-LOW", ("held", "LOW confidence: no independent second evidence; stays a number until a witness is found")),
    ("AGREE-NUMERIC", ("numeric-candidate", "proposer and reviewer agree the number carries no name; an owner `accept` row can list the key")),
    ("AGREE", ("numeric-candidate", "proposer and reviewer agree the number carries no name; an owner `accept` row can list the key")),
    ("CONSISTENT", ("held", "the reviewer found the row consistent with another lane's naming: applied with that lane's rows")),
    ("CROSS-LANE-OK", ("held", "owned by another lane's rows (header / sites): applied there, listed here for the record")),
    ("SHOULD-BE-NAMED", ("manual", "the reviewer says the site needs a name the proposal did not give: a reviewer-add row is written by hand")),
    ("DOWNGRADE-LOW", ("held", "downgraded to LOW by the reviewer")),
    ("REJECT", ("held", "rejected by the reviewer")),
]
KIND_STATUS = {"numeric": "numeric-candidate", "NUMERIC": "numeric-candidate", "numeric-key": "numeric-candidate", "low": "held", "LOW": "held",
               "low-key": "held", "OWNED-E4": "held", "cross-lane": "held"}


def parse_value_cell(text):
    """A `value` cell -> int, or None when it is not one single value (`all 6 values`, `0x2, 0x3`)."""
    m = re.match(r"^\s*(?:(\d+)\s*<<\s*(\d+)|(-?0[xX][0-9a-fA-F]+|-?\d+))\s*(?:\(.*\))?\s*$", text or "")
    if not m:
        return None
    return (int(m.group(1)) << int(m.group(2))) if m.group(1) else int(m.group(3), 0)


def _sites_n(text):
    m = re.match(r"^\s*(\d+)", text or "")
    return int(m.group(1)) if m else None


def expand_pairs(g):
    """A row that names several constants for several values (`RESRC_TYPE_MODELFLD / RESRC_TYPE_11`, `10 / 11`; `A, B` and `1, 2`): [(constant, value)] when
    the counts agree and every constant is an identifier, else None (the row stays one manual row)."""
    names_src = g["constant"] if re.search(r"[A-Z0-9_]+\s*(?:/|,)", g.get("constant", "")) else g.get("proposed", "")
    if "~" in names_src or "..." in names_src or "existing" in names_src.lower():
        names_src = g.get("proposed", "")
    if "~" in names_src or "..." in names_src:
        return None
    names = [x.strip() for x in re.split(r"\s*/\s*|\s*,\s*", names_src) if x.strip()]
    vals = [x.strip() for x in re.split(r"\s*/\s*|\s*,\s*", g["value"]) if x.strip()]
    if len(names) != len(vals) or len(names) < 2 or not all(MF.IDENT.match(n) for n in names):
        return None
    parsed = [parse_value_cell(v) for v in vals]
    if any(v is None for v in parsed):
        return None
    return list(zip(names, parsed))


def detect_enum_dialect(header):
    for name, (cols, _m) in ENUM_DIALECTS.items():
        if tuple(header) == cols:
            return name
    return None


def split_rule_records(text):
    """The verbatim records of a rule file: {('rule'|'family', name): text}. A record is its `rule NAME` header and the indented lines after it."""
    out, cur, lines = {}, None, []
    for ln in text.splitlines():
        m = re.match(r"^(rule|family)\s+([\w.-]+)\s*$", ln)
        if m:
            if cur:
                out[cur] = "\n".join(lines).rstrip()
            cur, lines = (m.group(1), m.group(2)), [ln]
        elif cur and (ln.startswith((" ", "\t")) and ln.strip()):
            lines.append(ln.rstrip())
        elif cur and (not ln.strip() or ln.startswith("#")):
            if cur:
                out[cur] = "\n".join(lines).rstrip()
            cur, lines = None, []
    if cur:
        out[cur] = "\n".join(lines).rstrip()
    return out


def rule_scope(record_text):
    """The `files` regex of a rule record (its scope), else `*`."""
    m = re.search(r"^\s+files:\s*(.+?)\s*$", record_text or "", re.M)
    return m.group(1) if m else "*"


class RuleCatalog:
    """Bind review cells to selectors, including e2 `name [name=N]` and wildcard cells.

    Without a rule column (e3/e4), require the exact constant/value AND a
    compatible selector. Do not infer approvals from a key alone.
    """

    def __init__(self, records):
        import enum_sites as E
        if records is None:
            records = split_rule_records(Path(E.RULE_FILE).read_text(encoding="utf-8"))
        self.records = {(k if isinstance(k, tuple) else ("rule", k)): text for k, text in records.items()}
        families, rules, _ = E.parse_rule_text("\n\n".join(records.values()))
        self.rules = {r["name"]: r for r in rules}
        self.values = {}
        for f in families:
            try:
                if "enum" in f:
                    names = E.parse_enum(*f["enum"])
                elif "defines" in f:
                    names = E.parse_defines(*f["defines"])
                else:
                    names = f["values"]
            except (OSError, AttributeError, KeyError, ValueError):
                continue  # no proof of a name yet (e.g. a new header)
            self.values[f["name"]] = names

    def named(self, cell):
        items = re.split(r"\s*/\s*|,\s*", cell.partition("[")[0].strip())
        return [r for n, r in self.rules.items() if any(fnmatch.fnmatchcase(n, pat) for pat in items)]

    def scope(self, cell, key, spelling, value):
        import enum_sites as E
        rules = self.named(cell)
        if not cell:
            rules = [r for r in self.rules.values() if self.values.get(r.get("family"), {}).get(spelling) == value
                     and E.rule_covers_key(r, key)]
        if not rules:
            return {"rule": cell.partition("[")[0].strip()}
        # When a cell lists alternatives from different families, a name owned by
        # just one of them does not authorize the other family's receivers.
        owners = [r for r in rules if self.values.get(r.get("family"), {}).get(spelling) == value]
        if owners:
            rules = owners
        records = [self.records["rule", r["name"]] for r in rules]
        files = sorted(set(map(rule_scope, records)))
        scope = "*" if "*" in files else (files[0] if len(files) == 1 else "|".join("(?:%s)" % f for f in files))
        return {"rule": rules[0]["name"], "scope_rules": records, "scope": scope}

    def resolve(self, g):
        """An e2 prose cell may name a whole family. Resolve only complete value lists, one unique name per value."""
        values = _listed_values(g["value"])
        if not values:
            return None
        text = g["constant"]
        direct = re.fullmatch(r"(?:\(existing\)\s*|existing\s+)?([A-Za-z_]\w*)(?:\s+\(.*\))?", text)
        if direct and len(values) == 1 and direct[1].isupper():
            return [(direct[1], values[0])]
        rules = self.named(g["rule"])
        prefix = re.match(r"(?:existing\s+)?(\w+_)\*", text)
        pairs = []
        words = set(re.findall(r"\b_?([A-Z][A-Z0-9_]+)\b", text))
        for value in values:
            names = {n for r in rules for n, v in self.values.get(r.get("family"), {}).items()
                     if v == value and (not prefix or n.startswith(prefix[1]))}
            if len(names) != 1:
                return None
            name = names.pop()
            pairs.append((name, value))
        # Accept a range only when BOTH endpoints match the reviewed names and
        # the rule has a unique entry for every integer between them.
        listed = [name in words or any(name.endswith("_" + word) for word in words) for name, _ in pairs]
        if prefix or all(listed) or (".." in text and ".." in g["value"] and listed[0] and listed[-1]):
            return pairs
        return None


def _listed_values(text):
    """Integers, lists and short inclusive ranges; never parse the prefix of a truncated `0x2~` cell."""
    if "~" in text or "..." in text:
        return None
    text = re.sub(r"\s*\([^()]*\)", "", text).strip()
    text = re.sub(r"\s*\.\.\s*", "..", text)
    out = []
    for part in re.split(r"[\s,/]+", text):
        start, sep, end = part.partition("..")
        a = parse_value_cell(start)
        b = parse_value_cell(end) if sep else a
        if a is None or b is None or not a <= b <= a + 1024:
            return None
        out.extend(range(a, b + 1))
    return out


_MASK_EXPR = re.compile(r"(?:~\s*)?(?:(\()\s*)?[A-Za-z_]\w*(?:\s*\|\s*[A-Za-z_]\w*)*(?(1)\s*\))")


# ------------------------------------------------------------------------------------------------------------- enum review rows
def convert_enum_review(path, lane, base="", sheet_name=None, rules=None, width_of=None):
    """Reviewed magic-number rows -> enum or explained rows. `rules` is the output of split_rule_records;
    absent an apply sheet, bind to this tree's config/enum_rules.txt (also the source for e3/e4's missing rule column)."""
    comments, header, body = read_sheet(path)
    dialect = detect_enum_dialect(header or [])
    if dialect is None:
        raise ConvertError("%s: not a reviewed enum-row layout (header %s)" % (path, header))
    cmap = ENUM_DIALECTS[dialect][1]
    sheet = sheet_name or Path(path).name
    catalog = RuleCatalog(rules)
    rows = []
    for n, r in enumerate(body, 1):
        g = {f: cell(r, header, col) for f, col in cmap.items()}
        kind, verdict = g["kind"], g["verdict"].upper()
        conf = g["confidence"].lower().split()[0] if g["confidence"] else ""
        odd_conf = conf if conf not in ("high", "medium", "low", "") else ""
        if odd_conf:
            conf = ""                                  # `owned-by-e4`, `n/a`...: not a confidence; the row is held below
        status, hold = None, None
        for prefix, (st, why) in VERDICT_STATUS:
            if verdict == prefix or (verdict.startswith(prefix) and prefix != "AGREE"):
                status, hold = st, why
                break
        if status is None and kind in KIND_STATUS:
            status = KIND_STATUS[kind]
            hold = "%s row (%s): not applied as a name" % (kind, g["reason"][:60] or "no reason recorded")
        if status is None and verdict in ("", "OK", "NAME", "ADDED", "ACCEPT") or (status is None and conf in ("high", "medium")):
            status = "approved" if conf == "high" else "held"
            if status == "held":
                hold = "MEDIUM constant: applied only as a provisional name, and the owner has not ruled that enum constants may be provisional"
        if status is None:
            status, hold = "held", "verdict %r not recognised by the converter: kept as held for a person to classify" % verdict
        if odd_conf and status in ("approved", None):
            status, hold = "held", "the confidence column says %r: another lane owns this row (header / sites), applied there" % odd_conf
        if status == "approved" and conf not in ("high",):
            if conf == "medium":
                status, hold = "held", "MEDIUM constant: applied only as a provisional name, and the owner has not ruled that enum constants may be provisional"
            else:
                status, hold = "held", "approved verdict with confidence %r: not HIGH" % conf
        for part in ("unsure", "missing"):
            g[part] = re.sub(r"^(?:%s):\s*" % part, "", g[part], flags=re.I)       # the sheets often write `unsure: ...` inside the cell
        value = parse_value_cell(g["value"])
        constant = g["constant"] or g["proposed"]
        key = g["key"] if MF.CENSUS_KEY.fullmatch(g["key"]) else g["key"].split(" ")[0]
        family = g["family"].split(" ")[0] or "?"
        prov = {"proposer": lane, "reviewer": "r5erev-%s" % lane.split("-")[-1], "sheet": "%s:%d" % (sheet, n)}
        mask = re.sub(r"\s+\((?:0x[\da-fA-F]+|spelled out, no new constant)\)$", "", constant)
        expression = mask if ("~" in mask or "|" in mask) and _MASK_EXPR.fullmatch(mask) else None
        if dialect == "e2" and status in ("numeric-candidate", "manual"):
            pairs = None
        elif value is not None and (MF.IDENT.fullmatch(constant) or expression):
            pairs = [(expression or constant, value)]
        elif dialect == "e2":
            # A final prose cell must not fall back to a rejected or truncated proposed spelling.
            pairs = catalog.resolve(g)
            if not pairs:
                pairs = expand_pairs(dict(g, proposed="", constant=constant.removesuffix(" (existing)")))
                if pairs and any(n.startswith("_") or "_" not in n for n, _ in pairs):
                    pairs = None  # abbreviated suffixes such as _52 are not names
        else:
            pairs = expand_pairs(g)
        if dialect == "e2" and g["rule"] and not catalog.named(g["rule"]):
            pairs = None  # a missing selector (e.g. the Python pairminor guard) is NOT a wildcard
        if not pairs or kind in ("rename", "finding", "new-declaration") or not MF.CENSUS_KEY.match(key):
            if dialect == "e2" and status in ("approved", "manual"):
                status, hold = "held", "ambiguous, truncated or hand-only review cell: resolve the full key/value/spelling and guard before approval"
            elif status == "approved":
                status = "manual"
            rows.append(MF.new_row("manual", status, "note", n="%s#%d" % (sheet, n), base=base, prov=prov,
                                   text="; ".join(x for x in (kind, g["key"], constant, g["value"], g["verdict"], g["reason"][:200]) if x),
                                   review_cells=dict(zip(header, r)) if dialect == "e2" else None,
                                   hold=hold or "row has no single (key, value, constant) to convert"))
            continue
        for i, (name, val) in enumerate(pairs, 1):
            scope = catalog.scope(g.get("rule", ""), key, name, val)
            rows.append(MF.new_row("enum", status, "convert", family=family, key=key, value=val, width=(width_of(key) if width_of else 0),
                                   final=name, expression=expression, confidence=conf, base=base, prov=dict(prov, part=str(i)) if len(pairs) > 1 else prov,
                                   unsure=g["unsure"], missing=g["missing"], hold=hold, site_count=_sites_n(g["sites"]) if len(pairs) == 1 else None,
                                   evidence=([{"kind": "sheet", "loc": prov["sheet"], "text": g["reason"][:600]}] if g["reason"] else []), **scope))
    return uniq(rows, sheet)


def const_rows_from_enum_rows(enum_rows, header_of, base="", lane=""):
    """One `const` row per distinct (header, constant): the constant a row of the family needs. A constant with two values is a held conflict."""
    by = {}
    for r in enum_rows:
        if r["kind"] != "enum" or r.get("expression"):
            continue
        by.setdefault((r["family"], r["final"]), []).append(r)
    out = []
    for (family, name), rs in sorted(by.items()):
        values = sorted({r["value"] for r in rs})
        header = header_of(family) or "auto"
        statuses = {r["status"] for r in rs}
        status = "approved" if "approved" in statuses else ("held" if "held" in statuses else rs[0]["status"])
        conf = "high" if any(r["status"] == "approved" for r in rs) else rs[0].get("confidence", "")
        hold = None if status == "approved" else "its enum rows are %s: %s" % (status, (rs[0].get("hold") or "")[:200])
        unsure = next((r.get("unsure") for r in rs if r.get("unsure")), "")
        missing = next((r.get("missing") for r in rs if r.get("missing")), "")
        if len(values) > 1:
            status, hold = "held", "the constant %s is given the values %s by different rows" % (name, ", ".join(hex(v) for v in values))
        row = MF.new_row("const", status, "define", header=header, name=name, value=values[0], tag=family, confidence=conf, base=base,
                         unsure=unsure, missing=missing, hold=hold, prov={"lane": lane})
        out.append(row)
    return out


# ------------------------------------------------------------------------------------------------------------- the R5 e1 / e2 apply sheets
def sheet_status(text):
    """(status, hold) of a sheet status cell (`APPLY-HIGH`, `HOLD-MEDIUM`, `OWNER`, `NOTE`, mixed...)."""
    t = (text or "").strip()
    if t == "APPLY-HIGH":
        return "approved", None
    if t.startswith("HOLD-MEDIUM") and "APPLY" not in t:
        return "held", "MEDIUM: held until the owner rules whether MEDIUM constants are applied as provisional names"
    if t == "OWNER":
        return "held", "owner decision (the sheet row says so)"
    if t == "NOTE":
        return "manual", "a note of the sheet: nothing to render"
    return "manual", "mixed or conditional status %r: split by hand" % t


def convert_apply_sheet_e(path, lane, base="", names_dir=None):
    """`R5-APPLY-e1/e2.tsv` (group / seq / file / item / detail / confidence / status / notes). -> (rows, tag->header map).

    `rule` rows name a rules file in the `file` column and the rule in `item`: the record text is copied verbatim from that file (`names_dir`
    resolves a file that moved). Header rows (`A ...`) give `enum Tag` -> header file. Everything else becomes a `manual` row."""
    comments, header, body = read_sheet(path)
    if header != ["group", "seq", "file", "item", "detail", "confidence", "status", "notes"]:
        raise ConvertError("%s: not the e1/e2 apply-sheet layout (header %s)" % (path, header))
    sheet = Path(path).name
    rows, tag_header, rule_cache = [], {}, {}
    for n, r in enumerate(body, 1):
        g = dict(zip(header, r + [""] * (len(header) - len(r))))
        grp = g["group"].split(" ")[0]
        status, hold = sheet_status(g["status"])
        prov = {"lane": lane, "sheet": "%s:%d" % (sheet, n), "seq": g["seq"]}
        if grp == "A":
            m = re.match(r"^(?:enum\s+)?(\w+)(?:\s*\+=|:)", g["item"])
            if m and g["file"].startswith(("include/", "src/")):
                tag_header.setdefault(m.group(1), g["file"])
        if grp == "R":
            rules_file = g["file"]
            name = g["item"].strip()
            if rules_file not in rule_cache:
                p = Path(rules_file)
                if not p.is_file() and names_dir:
                    p = Path(names_dir) / p.name
                rule_cache[rules_file] = split_rule_records(p.read_bytes().decode("utf-8")) if p.is_file() else None
            recs = rule_cache[rules_file]
            text = recs.get(("rule", name)) if recs else None
            if text is None:
                rows.append(MF.new_row("manual", "manual", "note", n="%s#%d" % (sheet, n), base=base, prov=prov, text="%s %s %s" % (grp, g["file"], name),
                                       hold="rule record %s not found in %s: apply by hand" % (name, rules_file)))
                continue
            rows.append(MF.new_row("rule", status, "define", name=name, text=text, base=base, prov=prov, where="config/enum_rules.txt", hold=hold,
                                   confidence="high" if status == "approved" else "medium", family_of=re.search(r"family:\s*(\S+)", text).group(1) if re.search(r"family:\s*(\S+)", text) else ""))
            continue
        rows.append(MF.new_row("manual", "manual" if status == "approved" else status, "note", n="%s#%d" % (sheet, n), base=base, prov=prov,
                               text=" | ".join(x for x in (g["group"][:40], g["file"], g["item"], g["detail"][:300], g["notes"][:200]) if x),
                               hold=("sheet row (%s): %s" % (g["status"][:40], hold or "apply by hand from the sheet text"))))
    # the family records of every rules file the sheet used (each rule needs its family)
    seen = set()
    for rules_file, recs in rule_cache.items():
        for (kind, name), text in sorted((recs or {}).items()):
            if kind == "family" and ("family", name) not in seen:
                used = [r for r in rows if r["kind"] == "rule" and r.get("family_of") == name]
                if used:
                    seen.add(("family", name))
                    st = "approved" if any(u["status"] == "approved" for u in used) else "held"
                    rows.append(MF.new_row("family", st, "define", name=name, text=text, base=base, prov={"lane": lane, "sheet": Path(rules_file).name},
                                           where="config/enum_rules.txt", hold=None if st == "approved" else "every rule of this family is held"))
    return rows, tag_header


def convert_e_lane(enum_tsv, apply_sheet, lane, base="", names_dir=None, width_of=None):
    """The whole e1 / e2 lane: enum rows + const rows + rule / family rows + manual sheet rows. -> Manifest."""
    rules_all = {}
    sheet_rows, tag_header = convert_apply_sheet_e(apply_sheet, lane, base, names_dir)
    for r in sheet_rows:
        if r["kind"] in ("rule", "family"):
            rules_all[(r["kind"], r["name"])] = r["text"]
    enum_rows = convert_enum_review(enum_tsv, lane, base, rules=rules_all, width_of=width_of)
    consts = const_rows_from_enum_rows(enum_rows, lambda fam: tag_header.get(fam), base, lane)
    m = MF.Manifest({"manifest": MF.VERSION, "base": base, "sheets": [Path(apply_sheet).name, Path(enum_tsv).name], "lane": lane})
    for r in uniq(sheet_rows + enum_rows + consts, Path(apply_sheet).name):          # a repeated identity is a `superseded` row, never a silent drop
        m.add(r)
    return m


# ------------------------------------------------------------------------------------------------------------- stragglers (R5-APPLY-s), round 4, runev, plans
def _prov_class(confidence, source):
    c = (confidence or "").lower()
    if source == "provisional" or c == "medium":
        return "provisional"
    return "rename"


def _status_conf(conf, extra_hold=None):
    c = (conf or "").lower().split()[0] if conf else ""
    if c == "low":
        return "held", "LOW: never applied (no second independent evidence)"
    if extra_hold:
        return "held", extra_hold
    return "approved", None


def convert_apply_s(path, lane="r5s", base=""):
    """R5-APPLY-s.tsv -> func / data / field / manual rows (one per sheet row)."""
    comments, header, body = read_sheet(path)
    want = ["group", "order", "file", "kind", "key", "old", "new", "source", "confidence", "plan_or_method", "why_or_reason", "unsure", "missing", "note", "rows"]
    if header != want:
        raise ConvertError("%s: not the R5-APPLY-s layout (header %s)" % (path, header))
    sheet = Path(path).name
    rows = []
    for n, r in enumerate(body, 1):
        g = dict(zip(header, r + [""] * (len(header) - len(r))))
        kind, key = g["kind"].split(" ")[0], g["key"]
        prov = {"lane": lane, "sheet": "%s:%d" % (sheet, n), "group": g["group"]}
        ev = [{"kind": "sheet", "loc": prov["sheet"], "text": g["why_or_reason"][:600]}] if g["why_or_reason"].strip() else []
        status, hold = _status_conf(g["confidence"])
        action = _prov_class(g["confidence"], g["source"])
        if status == "approved" and action == "provisional" and not (g["why_or_reason"].strip() and g["unsure"].strip() and g["missing"].strip()):
            status, hold = "held", "a provisional (MEDIUM) row without why / unsure / missing in the sheet: the reviewer completes it"
        if re.fullmatch(r"[0-9a-fA-F]{8}", key) and kind.startswith(("fn_", "known_wrong", "unit_findings", "prov_inferred_weak")) and not MF.IDENT.match(g["new"] or "!"):
            rows.append(_manual_row(sheet, n, g, prov, base, "function row whose final text %r is not an identifier" % g["new"][:50]))
        elif re.fullmatch(r"[0-9a-fA-F]{8}", key) and kind in ("fn_placeholder", "fn_addr_named", "known_wrong", "known_wrong+", "unit_findings", "prov_inferred_weak", "fn_rename"):
            rows.append(MF.new_row("func", status, action, addr=key, token=g["old"], final=g["new"], where=g["file"], base=base, prov=prov, evidence=ev,
                                   confidence=(g["confidence"] or "").lower(), why=g["why_or_reason"] if action == "provisional" else "", unsure=g["unsure"], missing=g["missing"],
                                   lane=lane, source=g["source"], hold=hold))
        elif re.fullmatch(r"[0-9a-fA-F]{8}", key) and kind == "data_placeholder" and not MF.IDENT.match(g["new"] or "!"):
            rows.append(_manual_row(sheet, n, g, prov, base, "data row whose final text %r is not an identifier (an inline literal / a deleted extern): apply by hand from the sheet" % g["new"][:50]))
        elif re.fullmatch(r"[0-9a-fA-F]{8}", key) and kind == "data_placeholder":
            rows.append(MF.new_row("data", status, action, addr=key, token=g["old"], final=g["new"], where=g["file"], base=base, prov=prov, evidence=ev,
                                   confidence=(g["confidence"] or "").lower(), why=g["why_or_reason"] if action == "provisional" else "", unsure=g["unsure"], missing=g["missing"],
                                   lane=lane, source=g["source"], hold=hold))
        elif kind == "field_unk_touched" and "." in g["old"]:
            struct, _, old = g["old"].partition(".")
            m = re.search(r"unk_?([0-9a-fA-F]+)", old)
            off = int(m.group(1), 16) if m else None
            if off is None or not MF.IDENT.match(g["new"] or "!"):
                rows.append(_manual_row(sheet, n, g, prov, base, "field row without an offset in the old name or an identifier final name"))
            else:
                rows.append(MF.new_row("field", status, action, struct=struct, offset=off, token=old, final=g["new"], where=g["file"], base=base, prov=prov, evidence=ev,
                                       confidence=(g["confidence"] or "").lower(), why=g["why_or_reason"] if action == "provisional" else "", unsure=g["unsure"], missing=g["missing"],
                                       lane=lane, source=g["source"], hold=hold))
        else:
            rows.append(_manual_row(sheet, n, g, prov, base, "%s row (%s): not renderable by a tool, apply by hand from the sheet" % (kind, g["plan_or_method"][:60])))
    return uniq(rows, sheet)


def uniq(rows, sheet=""):
    """A sheet that lists one identity twice (the same address in two groups, the same field in two rows): the first row keeps the id, every later one
    becomes a `superseded` manual row that names it, so that no input row disappears."""
    seen, out, n = {}, [], 0
    for r in rows:
        if r["id"] in seen:
            n += 1
            conflict = r["kind"] == "enum" and seen[r["id"]].get("final") != r.get("final")
            reason = ("conflicting spellings for %s, reviewer must decide" if conflict else
                      "the same identity %s is listed twice in this sheet; the first listing is the row")
            out.append(MF.new_row("manual", "held" if conflict else "superseded", "note", n="%s#dup%d" % (sheet or "sheet", n),
                                  base=r.get("base", ""), prov=r.get("prov"), hold=reason % r["id"],
                                  text="repeats %s: %s -> %s (%s)" % (r["id"], r.get("token", ""), r.get("final", ""), (r.get("prov") or {}).get("sheet", ""))))
            continue
        seen[r["id"]] = r
        out.append(r)
    return out


def _manual_row(sheet, n, g, prov, base, hold):
    return MF.new_row("manual", "manual", "note", n="%s#%d" % (sheet, n), base=base, prov=prov, hold=hold,
                      text=" | ".join(x for x in (g.get("group"), g.get("kind"), g.get("key"), g.get("old"), g.get("new"), (g.get("why_or_reason") or "")[:200]) if x))


def convert_runev(runev_tsv, review_tsv, base="", lane="runev1"):
    """runev-1.tsv + runevrev.tsv -> `verdict` rows: PROMOTE (HIGH) approved as `promote`, everything else held with the review's reason."""
    _c1, h1, b1 = read_sheet(runev_tsv)
    _c2, h2, b2 = read_sheet(review_tsv)
    if h1[:3] != ["kind", "key", "name"] or h2[:3] != ["kind", "key", "name"]:
        raise ConvertError("run-evidence sheets: unexpected headers %s / %s" % (h1, h2))
    rev = {(cell(r, h2, "kind"), cell(r, h2, "key")): r for r in b2}
    rows = []
    for n, r in enumerate(b1, 1):
        kind, key, name = cell(r, h1, "kind"), cell(r, h1, "key"), cell(r, h1, "name")
        rr = rev.get((kind, key))
        verdict = cell(rr, h2, "reviewer_verdict") if rr else ""
        conf = cell(rr, h2, "final_conf").lower() if rr else cell(r, h1, "confidence").lower()
        prov = {"lane": lane, "sheet": "runev-1.tsv:%d" % n, "review": "runevrev.tsv"}
        if not re.fullmatch(r"[0-9a-fA-F]{8}", key):
            rows.append(MF.new_row("manual", "manual", "note", n="runev#%d" % n, base=base, prov=prov, text="%s %s %s %s" % (kind, key, name, verdict),
                                   hold="run-evidence row with key %r that is not an address" % key[:40]))
            continue
        promote = verdict.upper().startswith("PROMOTE")
        status = "approved" if promote and conf == "high" else "held"
        hold = None if status == "approved" else ("reviewer: %s (%s); %s" % (verdict or "not reviewed", conf or "?", (cell(rr, h2, "reason") if rr else "no review row")[:200]))
        ev = [{"kind": "run", "loc": cell(r, h1, "run_tag")[:80], "text": (cell(r, h1, "observation") or "run observation")[:600]},
              {"kind": "code", "loc": "decomp", "text": (cell(r, h1, "code_reading") or "code reading")[:600]}]
        rows.append(MF.new_row("verdict", status, "promote" if promote else "verdict", addr=key, token=name, verdict="promote" if promote else "unverifiable",
                               confidence=conf if conf in ("high", "medium", "low") else "", base=base, prov=prov, evidence=ev, lane=lane,
                               unsure=(cell(rr, h2, "unsure") if rr else "") or cell(r, h1, "unsure"), missing=(cell(rr, h2, "missing") if rr else "") or cell(r, h1, "missing"),
                               hold=hold, data_kind=kind))
    return uniq(rows, "runev")


R4_BATTLE = ["group", "unit", "kind", "struct", "offset", "old", "new", "source", "confidence", "why", "unsure", "missing", "note"]
R4_FIELD = ["group", "action", "key", "offset", "current", "final", "confidence", "unit", "wait_for", "why", "unsure", "missing", "note"]
R4_ENGINE = ["group", "struct", "offset", "current", "new", "type_decl", "confidence", "unsure", "missing", "note_or_why"]


def convert_r4(path, lane="r4", base=""):
    """R4-APPLY-battle / field / engine / uicalpers sheets -> field and data rows (renames); retypes / splits / comments -> manual."""
    comments, header, body = read_sheet(path)
    sheet = Path(path).name
    recs = []                                   # (group, kind, struct, offset, old, new, conf, where, why, unsure, missing, note)
    if header == R4_BATTLE:
        for r in body:
            g = dict(zip(header, r + [""] * 13))
            recs.append((g["group"], g["kind"], g["struct"], g["offset"], g["old"], g["new"], g["confidence"], g["unit"], g["why"], g["unsure"], g["missing"], g["note"], g["source"]))
    elif header == R4_FIELD:
        for r in body:
            g = dict(zip(header, r + [""] * 13))
            struct, _, old = g["key"].partition(".")
            recs.append((g["group"], g["action"], struct, g["offset"], g["current"] or old, g["final"], g["confidence"], g["unit"], g["why"], g["unsure"], g["missing"], g["note"], ""))
    elif header == R4_ENGINE:
        for r in body:
            g = dict(zip(header, r + [""] * 10))
            recs.append((g["group"], "field", g["struct"], g["offset"], g["current"], g["new"], g["confidence"], "", g["note_or_why"], g["unsure"], g["missing"], g["type_decl"], ""))
    else:                                       # the headerless uicalpers sheet: group, key, old, new, where, confidence, why, unsure, missing, note
        allrows = ([header] if header else []) + body
        for r in allrows:
            r = r + [""] * (10 - len(r))
            key = r[1]
            m = re.match(r"^(\w+) \+0x([0-9a-f]+)", key)
            struct, off = (m.group(1), "0x" + m.group(2)) if m else ("", "")
            recs.append((r[0], "uic", struct, off, r[2], r[3], r[5], r[4], r[6], r[7], r[8], r[9], ""))
    rows = []
    for n, (group, kind, struct, off, old, new, conf, where, why, unsure, missing, note, source) in enumerate(recs, 1):
        prov = {"lane": lane, "sheet": "%s:%d" % (sheet, n), "group": group}
        conf = (conf or "").lower().split()[0] if conf else ""
        note_l = (note or "").lower()
        is_field = bool(struct) and re.fullmatch(r"0x[0-9a-fA-F]+", off or "") and MF.IDENT.match(new or "!") and MF.IDENT.match(old or "!") and "rename" in (kind + " " + note_l + " rename") \
            and not kind.startswith(("retype", "split", "merge", "comment", "delete")) and not group.startswith(("FS", "TT", "RT", "C", "D-NOT"))
        if is_field and re.fullmatch(r"[A-Za-z_]\w*", struct):
            status, hold = _status_conf(conf)
            action = "provisional" if (conf == "medium" and "pad" not in (kind + new) and "unused" not in new and not re.match(r"^(pad_|unused|raw_)", new)) else "rename"
            if conf == "medium" and action == "rename" and not MF.RESOLVED_SPELLING.match(new):
                action = "provisional"
            if action == "provisional" and not all(len((x or "").strip()) >= 8 for x in (why, unsure, missing)):
                status, hold = "held", "a provisional field row without why / unsure / missing statements (>= 8 characters) in the sheet"
            rows.append(MF.new_row("field", status, action, struct=struct, offset=MF.parse_int(off), token=old, final=new, where=where, base=base, prov=prov, confidence=conf,
                                   why=why if action == "provisional" else "", unsure=unsure, missing=missing, lane=lane, source=("provisional" if action == "provisional" else source or "inferred"),
                                   evidence=([{"kind": "sheet", "loc": prov["sheet"], "text": why[:600]}] if why else []), hold=hold))
        else:
            rows.append(MF.new_row("manual", "manual", "note", n="%s#%d" % (sheet, n), base=base, prov=prov,
                                   text=" | ".join(x for x in (group, kind, struct, off, old, new, (why or "")[:200], (note or "")[:160]) if x),
                                   hold="%s row: not a plain field rename (retype / split / data / comment): apply by hand from the sheet" % (kind or group)))
    return uniq(rows, sheet)


def convert_plan(path, kind=None, lane="plan", base=""):
    """A plan JSON of rename.py / rename_data.py / rename_fields.py -> rows (all `approved`: a plan is what a lane decided to apply)."""
    import json
    plan = json.loads(Path(path).read_text(encoding="utf-8"))
    rows = []
    for n, e in enumerate(plan, 1):
        prov = {"lane": lane, "sheet": "%s:%d" % (Path(path).name, n)}
        src = e.get("source", "inferred")
        action = "provisional" if src == "provisional" else "rename"
        if "struct" in e:
            rows.append(MF.new_row("field", "approved", action, struct=e["struct"], offset=MF.parse_int(e["offset"]) if e.get("offset") is not None else 0, token=e["old"], final=e["new"],
                                   base=base, prov=prov, why=e.get("why", ""), unsure=e.get("unsure", ""), missing=e.get("missing", ""), lane=e.get("lane", lane), source=src,
                                   confidence="medium" if action == "provisional" else "high"))
        else:
            k = kind or e.get("kind") or ("data" if e.get("old") and int(e["addr"], 16) >= 0x5A0000 else "func")
            rows.append(MF.new_row(k, "approved", action, addr=e["addr"], token=e.get("old", ""), final=e["new"], where=e.get("file", ""), base=base, prov=prov,
                                   why=e.get("why", ""), unsure=e.get("unsure", ""), missing=e.get("missing", ""), lane=e.get("lane", lane), source=src, size=e.get("size", 0),
                                   evidence_text=e.get("reason", ""), confidence="medium" if action == "provisional" else "high"))
    return uniq(rows, Path(path).name)


E3_SHEET = ["id", "kind", "target", "item", "detail", "confidence", "note"]
E4_SHEET = ["group", "action", "item", "final_text_or_rule", "sites", "files / apply lane", "wait_for / order", "note"]


def convert_apply_generic(path, lane="lane", base=""):
    """The e3 (`id kind target item detail confidence note`) and e4 (`group action item final_text_or_rule sites ...`) apply sheets. Their rows are
    instructions (new headers, rule records in a companion file, notes): every row becomes a `manual` row that carries the sheet text, `held` when the sheet
    marks it MEDIUM / held / owner, so that nothing a sheet says is lost; the rule records of their companion files are `convert_rules_file`'s."""
    comments, header, body = read_sheet(path)
    if header not in (E3_SHEET, E4_SHEET):
        raise ConvertError("%s: not the e3 / e4 apply-sheet layout (header %s)" % (path, header))
    sheet = Path(path).name
    rows = []
    for n, r in enumerate(body, 1):
        g = dict(zip(header, r + [""] * (len(header) - len(r))))
        text = " | ".join(x[:300] for x in g.values() if x)
        blob = (g.get("confidence", "") + " " + g.get("note", "") + " " + g.get("action", "") + " " + g.get("wait_for / order", "")).lower()
        held = any(w in blob for w in ("medium", "held", "owner decision", "optional"))
        rows.append(MF.new_row("manual", "held" if held else "manual", "note", n="%s#%d" % (sheet, n), base=base,
                               prov={"lane": lane, "sheet": "%s:%d" % (sheet, n)}, text=text,
                               hold=("sheet row marked MEDIUM / held / optional: " if held else "sheet instruction, applied by hand in the order of the sheet: ") + (g.get("note") or g.get("item") or "")[:120]))
    return rows


def convert_rules_file(path, lane="lane", base="", status="approved", hold=None, families_only=False):
    """A rules file (`rule NAME` / `family NAME` records, e.g. R5-APPLY-e3-rules.txt, r5erev-e1-rules-medium.txt) -> `family` and `rule` rows, text verbatim."""
    recs = split_rule_records(Path(path).read_bytes().decode("utf-8"))
    rows = []
    for (kind, name), text in sorted(recs.items()):
        rows.append(MF.new_row(kind, status, "define", name=name, text=text, base=base, where="config/enum_rules.txt", prov={"lane": lane, "sheet": Path(path).name},
                               confidence="high" if status == "approved" else "medium", hold=None if status == "approved" else (hold or "the rules file is held")))
    return rows


def coverage(manifest, sheet_name, n_rows):
    """The conservation check of a conversion: every data row (1..n_rows) of `sheet_name` is the provenance of at least one manifest row.
    -> sorted list of the missing row numbers."""
    seen = set()
    for r in manifest.rows.values():
        sh = (r.get("prov") or {}).get("sheet", "") or r.get("n", "")
        for part in (sh, r.get("n", "")):
            if part.startswith(sheet_name + ":") or part.startswith(sheet_name + "#"):
                tail = part.split(":", 1)[1] if ":" in part else part.split("#", 1)[1]
                if tail.isdigit():
                    seen.add(int(tail))
    return [i for i in range(1, n_rows + 1) if i not in seen]


# ------------------------------------------------------------------------------------------------------------- auto
def detect(path):
    """The dialect name of a sheet, or raise ConvertError with the header the file has."""
    if str(path).endswith(".json"):
        return "plan"
    comments, header, body = read_sheet(path)
    if header is None:
        raise ConvertError("%s: empty" % path)
    if detect_enum_dialect(header):
        return "enum-review"
    if header == ["group", "seq", "file", "item", "detail", "confidence", "status", "notes"]:
        return "apply-e"
    if header in (E3_SHEET, E4_SHEET):
        return "apply-generic"
    if header[:3] == ["kind", "key", "name"] and "reviewer_verdict" not in header:
        return "runev"
    if header[:3] == ["kind", "key", "name"]:
        return "runevrev"
    if header and header[0] == "group" and header[1] == "order":
        return "apply-s"
    if header in (R4_BATTLE, R4_FIELD, R4_ENGINE) or (header and re.match(r"^F[HPUS]\d", header[0] or "")):
        return "r4"
    raise ConvertError("%s: unknown sheet layout (header %s): add a dialect to tools/manifest_convert.py" % (path, header[:8]))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("mode", choices=("auto", "enum-review", "apply-e", "apply-generic", "apply-s", "r4", "plan", "runev", "rules"))
    ap.add_argument("files", nargs="+")
    ap.add_argument("-o", "--out", required=True)
    ap.add_argument("--lane", default="lane")
    ap.add_argument("--base", default="")
    ap.add_argument("--apply-sheet", help="enum-review: the R5-APPLY sheet of the lane (headers, rules, held rows)")
    ap.add_argument("--names-dir", default="<worktree>", help="where the rules files a sheet names live when its absolute path is gone")
    ap.add_argument("--rule-file", help="enum-review without an apply sheet: reviewed selectors and families (default config/enum_rules.txt)")
    ap.add_argument("--kind", help="plan: func | data")
    ap.add_argument("--hold", help="rules: the records are held, for this reason (MEDIUM rule files)")
    args = ap.parse_args(argv)
    mode = args.mode
    try:
        if mode == "auto":
            kinds = {detect(f) for f in args.files}
            if len(kinds) != 1:
                raise ConvertError("auto: the files are of different layouts: %s" % sorted(kinds))
            mode = kinds.pop()
        if mode == "enum-review" and args.apply_sheet:
            m = convert_e_lane(args.files[0], args.apply_sheet, args.lane, args.base, args.names_dir)
        else:
            m = MF.Manifest({"manifest": MF.VERSION, "base": args.base, "sheets": [Path(f).name for f in args.files], "lane": args.lane})
            for f in args.files:
                if mode == "enum-review":
                    records = split_rule_records(Path(args.rule_file).read_text(encoding="utf-8")) if args.rule_file else None
                    rows = convert_enum_review(f, args.lane, args.base, rules=records)
                elif mode == "apply-e":
                    rows = convert_apply_sheet_e(f, args.lane, args.base, args.names_dir)[0]
                elif mode == "apply-generic":
                    rows = convert_apply_generic(f, args.lane, args.base)
                elif mode == "rules":
                    rows = convert_rules_file(f, args.lane, args.base, "held" if args.hold else "approved", args.hold)
                elif mode == "apply-s":
                    rows = convert_apply_s(f, args.lane, args.base)
                elif mode == "r4":
                    rows = convert_r4(f, args.lane, args.base)
                elif mode == "plan":
                    rows = convert_plan(f, args.kind, args.lane, args.base)
                elif mode == "runev":
                    rows = convert_runev(f, args.files[1], args.base, args.lane)
                else:
                    raise ConvertError("mode %s needs both files" % mode)
                for r in rows:
                    if r["id"] in m.rows:                # the same identity in two sheets: the later sheet's row is superseded by the first
                        r = MF.new_row("manual", "superseded", "note", n="%s#%s" % (Path(f).name, r["id"]), base=args.base, prov=r.get("prov"),
                                       text="repeats %s of an earlier sheet" % r["id"], hold="the identity %s is already a row of the manifest (an earlier sheet)" % r["id"])
                    m.add(r)
                if mode == "runev":
                    break
    except (ConvertError, MF.ManifestError, OSError) as exc:
        print("manifest_convert: %s" % exc, file=sys.stderr)
        return 2
    m.save(args.out)
    for f in list(args.files) + ([args.apply_sheet] if args.apply_sheet else []):
        if str(f).endswith(".tsv"):
            try:
                n_rows = len(read_sheet(f)[2])
            except (OSError, UnicodeDecodeError):
                continue
            if not any(((r.get("prov") or {}).get("sheet", "") + r.get("n", "")).startswith(Path(f).name) or ((r.get("prov") or {}).get("review") == Path(f).name)
                       for r in m.rows.values()):
                continue
            miss = [] if any((r.get("prov") or {}).get("review") == Path(f).name for r in m.rows.values()) else coverage(m, Path(f).name, n_rows)
            print("  %s: %d sheet row(s); %s" % (Path(f).name, n_rows, "all carried into the manifest" if not miss else "NOT carried: rows %s" % miss[:10]))
    probs = m.problems()
    print("wrote %s: %d row(s) %s; %d schema problem(s)" % (args.out, len(m.rows), dict(sorted((f"{k}/{s}", n) for (k, s), n in m.counts().items())), len(probs)))
    for rid, msg in probs[:10]:
        print("  %s: %s" % (rid, msg))
    return 0


if __name__ == "__main__":
    sys.exit(main())
