"""Owner 12/12: a provisional constant has one review and only contextual conversions."""
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import magic_owner as MO
import manifest as MF
import manifest_convert as MC
import manifest_render as MR
import manifest_sites as MS
import provisional as P
import provisional_enums as PE
import readability as R
import txn

H = "include/Other/phase.h"
C = "src/Battle/choice.c"
WHY = "The selector reads slot three."
DOUBT = "Only the first caller has been traced."
MISSING = "Trace the tutorial branch."
REG = PE.registry_line("PHASE_WAIT", 3, "Phase", WHY, DOUBT, MISSING)
TAG = P.format_tag(DOUBT)
HEADER = "enum Phase {\r\n    PHASE_SHOW = 2,\r\n    PHASE_WAIT, " + TAG + "\r\n};\r\n"
USE = "choose(PHASE_WAIT);\n"
OLD = "choose(3);\n"


@pytest.fixture
def tree(tmp_path):
    t = txn.Tree(tmp_path)
    t.set_text(H, HEADER)
    t.set_text(C, USE)
    t.set_text(PE.REGISTRY, PE.HEADER + REG + "\n")
    return t


def checked(tree):
    entries, problems = PE.scan(tree)
    assert not problems
    return entries


def test_index_is_source_not_expansions_or_just_ast_magic(tree):
    tree.set_text(C, """// PHASE_WAIT
const char* text = "PHASE_WAIT // Provisional name: not a tag";
#define PICK (PHASE_WAIT | FLAG_FLY)
#ifdef NON_MATCHING
choose(PHASE_WAIT); choose(PHASE_WAIT);
#else
choose(PHASE_WAIT_MORE); /* PHASE_WAIT */ choose(PICK);
#endif
""")
    tree.set_text(H, HEADER + "#define FLAG_FLY (1u << 3) /* Provisional name: only one reader */\r\n")
    reg = PE.registry_line("FLAG_FLY", 8, "FLAG_", WHY, "only one reader", MISSING)
    tree.set_text(PE.REGISTRY, tree.text(PE.REGISTRY) + reg + "\n")
    entries = checked(tree)
    assert entries["PHASE_WAIT"].uses == [(C, 3, 15), (C, 5, 8), (C, 5, 28)]
    assert entries["FLAG_FLY"].uses == [(C, 3, 28)]
    assert entries["PHASE_WAIT"].declaration == (H, 3, 5)
    index = PE.render(entries)
    assert all(x in index for x in (WHY, DOUBT, MISSING, "`PHASE_WAIT` = `0x3`", C + ":5:28", H + ":3:5", "#L5"))
    assert PE.stage_index(tree, entries)
    txn.Transaction(tree, [C, H, PE.REGISTRY, PE.INDEX]).commit()
    assert not PE.stage_index(txn.Tree(tree.root), entries)


def test_checked_in_index_and_cli_detect_line_shift(tree, monkeypatch):
    assert P.main(["enums", "--check"]) == 0
    monkeypatch.setattr(P, "REPO", tree.root)
    txn.Transaction(tree, [C, H, PE.REGISTRY]).commit()
    assert P.main(["enums", "--check"]) == 1
    assert not (tree.root / PE.INDEX).exists()
    assert P.main(["enums"]) == 0
    assert P.main(["enums", "--check"]) == 0
    (tree.root / C).write_bytes(("\n" + USE).encode())
    assert P.main(["enums", "--check"]) == 1


@pytest.mark.parametrize("header,reg,msg", [
    (HEADER, "", "without a provisional line"),
    ("", REG, "no declaration"),
    (HEADER + HEADER, REG, "duplicate definition"),
    (HEADER, REG + "\n" + REG, "duplicate of"),
    (HEADER.replace(TAG, ""), REG, "missing trailing"),
    (HEADER.replace("Provisional", "provisional"), REG, "malformed"),
    (HEADER.replace(DOUBT, MISSING), REG, "differs from registry"),
    (HEADER.replace("= 2", "= 1"), REG, "definition value"),
    (HEADER, REG.replace("Phase", "Other"), "registry family"),
    (HEADER, REG.replace(MISSING, "?"), "not a statement"),
    (HEADER, REG.replace("provisional:", "wrong:"), "expected provisional"),
    (HEADER, "PHASE_WAIT 0x3 Phase inferred inferred: reviewed evidence", "without a provisional line"),
    ("// Provisional name: stray comment\n", "", "orphan"),
    ("int value = 1; " + TAG, "", "orphan"),
])
def test_registry_both_directions(tree, header, reg, msg):
    tree.set_text(H, header)
    tree.set_text(PE.REGISTRY, reg)
    assert any(msg in m for _, m in PE.scan(tree)[1])


def test_promote_constant_only_after_review_and_preserve_eols(tree, monkeypatch):
    txn.Transaction(tree, [C, H, PE.REGISTRY]).commit()
    monkeypatch.setattr(P, "REPO", tree.root)
    args = ["promote", "PHASE_WAIT", "--to", "inferred", "--evidence"]
    assert P.main(args + ["?"]) == 1
    assert P.main(args + ["The tutorial waits for this slot.", "--dry-run"]) == 0
    assert (tree.root / H).read_bytes() == HEADER.encode()
    assert P.main(args + ["The tutorial waits for this slot."]) == 0
    after = txn.Tree(tree.root)
    assert after.text(H) == HEADER.replace(" " + TAG, "")
    assert after.text(C) == USE
    assert "Phase inferred inferred: The tutorial waits" in after.text(PE.REGISTRY)
    assert "PHASE_WAIT" not in after.text(PE.INDEX)
    assert not list(PE.objects(checked(after)))
    assert P.main(args + ["The tutorial waits for this slot."]) == 1


def aggregate(t, monkeypatch):
    monkeypatch.setattr(R, "REPO", t.root)
    monkeypatch.setattr(R, "entity_of", lambda rel: rel)
    for path in ("SOURCES", "REVIEWED", "TRUTH_BASELINE", "GRANDFATHERED"):
        monkeypatch.setattr(R, path, t.root / path)
    import collections
    return R.aggregate(collections.defaultdict(set, {k: set() for k in R.CATS_SITE}), 1, enums=PE.scan(t))


def test_enum_identity_conversion_and_promotion(tree, monkeypatch):
    after = aggregate(tree, monkeypatch)
    snap, ids = R.snapshot(after), after["identities"]
    assert (snap["totals"][PE.USES], snap["totals"][PE.DEFS]) == (1, 1)
    assert after["sites"][PE.USES] == [(C, "1:8 PHASE_WAIT")]
    assert MO.parse(MO.dumps(ids)) == ({c: ids[c] for c in (PE.USES, PE.DEFS)}, [])
    base = R.snapshot({"totals": {}, "rows": {}})
    assert R.compare(snap, base, ids, {})[0]
    paid = PE.credits(tree, checked(tree), ids, {}, before={C: OLD})
    caps = R.enum_caps(base, ids, {}, paid)
    assert caps["areas"]["Battle"][PE.USES] == caps["areas"]["Other"][PE.DEFS] == 1
    assert not R.compare(snap, caps, ids, {}, paid)[0]
    assert R.lowered(snap, caps) == snap
    assert MO.lowered_ids(ids, {}) == {c: ids[c] for c in (PE.USES, PE.DEFS)}
    assert R.lowered(base, snap) == base
    assert not MO.lowered_ids({}, ids)


def test_other_constant_or_unit_cannot_pay_and_no_spending_twice(tree, monkeypatch):
    tree.set_text(C, USE + USE)
    ids = aggregate(tree, monkeypatch)["identities"]
    entries = checked(tree)
    old = {C: OLD + "choose(4);\n"}
    paid = PE.credits(tree, entries, ids, {}, before=old)
    assert paid[entries["PHASE_WAIT"].identity + "@" + C] == 1
    assert "+1 without a literal conversion" in R.compare_ids(ids, {}, paid)[0][0]
    wrong = {PE.USES: {"enum:Other#PHASE_IDLE#0x3@" + C: (C, 2)}, PE.DEFS: {"enum:Other#PHASE_IDLE#0x3": (H, 1)}}
    assert len(R.compare_ids(ids, wrong)[0]) == 2
    assert not PE.credits(tree, entries, ids, wrong, before={C: "choose(PHASE_OTHER);\n"})
    tree.set_text(C, "")
    unused = aggregate(tree, monkeypatch)["identities"]
    assert R.compare_ids(unused, wrong)[0]  # a declaration alone gets no credit


@pytest.mark.parametrize("old,new,paid", [("0xfc", "(u8)~PHASE_WAIT", 1), ("0xfffc", "(u16)~PHASE_WAIT", 1),
                                          ("2", "PHASE_WAIT - 1", 1), ("0xfffc", "(u8)~PHASE_WAIT", 0), ("3", "PHASE_WAIT - 1", 0)])
def test_narrow_and_offset_spellings_fund_a_use_only_when_exact(tree, monkeypatch, old, new, paid):
    tree.set_text(C, f"choose({new});\n")
    ids = aggregate(tree, monkeypatch)["identities"]
    entries = checked(tree)
    got = PE.credits(tree, entries, ids, {}, before={C: f"choose({old});\n"})
    assert got.get(entries["PHASE_WAIT"].identity + "@" + C, 0) == paid


def test_git_credit_source_matches_baseline_and_cannot_replay(tree, monkeypatch):
    def git(*args):
        subprocess.run(["git", *args], cwd=tree.root, check=True, capture_output=True)
    git("init")
    tree.set_text(MO.IDENTITIES, MO.dumps({}))
    tree.set_text(C, OLD)
    txn.Transaction(tree, [C, MO.IDENTITIES, H, PE.REGISTRY]).commit()
    git("add", C, MO.IDENTITIES)
    git("-c", "user.name=test", "-c", "user.email=test@example.org", "commit", "-m", "before")
    tree.set_text(C, USE)
    ids = aggregate(tree, monkeypatch)["identities"]
    assert len(PE.credits(tree, checked(tree), ids, {})) == 2
    with pytest.raises(ValueError, match="current enum identities"):
        PE.credits(tree, checked(tree), ids, {PE.DEFS: ids[PE.DEFS]})


def test_literal_proof_is_token_based_even_outside_magic_census():
    env = {"A": 1, "B": 2, "ERR": -2}
    def proof(old, new):
        return [name for _, _, name in PE.conversions(f"foo({old});\r\n", f"foo({new});\r\n", env)]
    assert proof("1u", "(u32) A") == ["A"]
    assert proof("-2", "ERR") == ["ERR"]
    assert proof("0x3", "(A | B)") == ["A", "B"]
    assert proof("0xfffffffe", "~A") == ["A"]
    assert not proof("1", "B")
    assert not proof("A", "B")
    assert not proof("1", "A | A")
    assert not proof("/* 1 */", "A")
    assert not proof("1", "1 + A")


def test_narrow_complements_and_offsets_are_exact_values():
    env = {"A": 1, "B": 2, "END": 5, "ROLLED": 4, "NEG": -2, "WIDE": 0x100}
    def proof(old, new, line="foo({});\r\n", before=None, after=None):
        return [name for _, _, name in PE.conversions(before or line.format(old), after or line.format(new), env)]
    # (u8)~X / (u16)~X: the masked complement, to the bit
    assert proof("0xfb", "(u8)~ROLLED") == ["ROLLED"]
    assert proof("0xfffb", "(u16)~ROLLED") == ["ROLLED"]
    assert proof("0xfffb", "((u16)~ROLLED)") == ["ROLLED"]
    assert proof("0xfffffffb", "(u32)~ROLLED") == ["ROLLED"]          # the older path still works
    assert proof("0xfc", "(u8)~(A | B)") == ["A", "B"] == proof("0xfffc", "(u16)~(A | B)")
    assert proof("0xff", "(u8)~0") == [] and proof("0xfe", "(u8)~A") == ["A"]
    assert proof("0xff", "(u8)~WIDE") == ["WIDE"]                     # 0x100 narrows to 0xff, as C does
    assert not proof("0xfffb", "(u8)~ROLLED") and not proof("0xfb", "(u16)~ROLLED")   # wrong width: other value
    assert not proof("0xfffffffb", "(u8)~ROLLED") and not proof("0xfffffffb", "(u16)~ROLLED")
    assert not proof("0xfb", "~ROLLED") and not proof("0xfb", "(u8)ROLLED")  # no cast / no complement
    assert not proof("0xfb", "(u8)~UNKNOWN") and not proof("0xfb", "(u8)~ROLLED | A")
    assert not proof("0xfb", "(u8)~(ROLLED + 1)") and not proof("0xfb", "(s8)~ROLLED")
    # NAME - N / NAME + N: exactly the literal at that site
    assert proof("4", "END - 1") == ["END"] and proof("6", "END + 1") == ["END"]
    assert proof("4", "(END - 1)") == ["END"] and proof("0x4", "END - 1") == ["END"]
    assert proof("4u", "END - 1") == ["END"]
    assert proof("5", "END + 0") == ["END"] and proof("9", "END + 4") == ["END"]
    assert not proof("5", "END - 1") and not proof("3", "END - 1") and not proof("4", "END + 1")
    assert not proof("4", "UNKNOWN - 1") and not proof("4", "1 - END") and not proof("4", "END - A - 0")
    assert not proof("4", "END - END")
    # context: the sum must still be one operand where the literal stood
    assert proof("4", "END - 1", "x = y == {};\r\n") == ["END"] and proof("4", "END - 1", "case {}:\r\n") == ["END"]
    assert proof("4", "END - 1", "x = y & {};\r\n") == ["END"] and proof("4", "END - 1", "x = y << {};\r\n") == ["END"]
    assert not proof("3", "END - 1", "x = y - 4;\r\n", "x = y - END - 1;\r\n")      # a different value
    assert not proof("4", "END - 1", "x = {} * 2;\r\n") and proof("4", "END - 1", "x = y[{}];\r\n") == ["END"]
    assert proof("4", "(END - 1)", "x = y - {};\r\n") == ["END"] and proof("4", "(END - 1)", "x = {} * 2;\r\n") == ["END"]
    assert not proof("4", "END - 1", "x = !{};\r\n") and not proof("4", "END - 1", "x = (u8) {};\r\n")
    # a neighbour on another line is read too
    assert not list(PE.conversions("x = y -\r\n    4;\r\n", "x = y -\r\n    END - 1;\r\n", env))
    assert [n for _, _, n in PE.conversions("v = {\r\n    4,\r\n};\r\n", "v = {\r\n    END - 1,\r\n};\r\n", env)] == ["END"]


def medium(**fields):
    row = dict(family="Phase", final="PHASE_WAIT", key="A:choose:0", value=3, confidence="medium", hold=MC.MEDIUM_HOLD,
               header=H, unsure=DOUBT, missing=MISSING, evidence=[{"kind": "sheet", "text": WHY}], site_refs=[C + ":1:8"])
    return MF.new_row("enum", "held", "convert", **{**row, **fields})


def owner(**fields):
    return MF.new_row("const", "held", "define", name="PHASE_WAIT", tag="Phase", value=3, header=H, confidence="medium",
                      hold=MC.MEDIUM_HOLD, unsure=DOUBT, missing=MISSING, prov={"lane": "test"}, **fields)


def before():
    return {"magic": [(C, 1, 8, "A:choose:0", "arg", 3, 0), (C, 2, 8, "A:choose:0", "arg", 3, 0)], "named": []}


def freeze(row):
    sites = MS.Index(before()).select(row, True)[0]
    return dict(row, sites={"format": "coordinates", "n": len(sites), "hash": MF.site_hash(sites)})


@pytest.fixture
def manifest_root(tmp_path):
    t = txn.Tree(tmp_path)
    t.set_text(H, "enum Phase { PHASE_SHOW = 2 };\r\n")
    t.set_text(C, OLD + OLD)
    txn.Transaction(t, [C, H]).commit()
    return tmp_path


@pytest.mark.parametrize("explicit", [True, False])
def test_policy_selection_is_shared_exact_and_non_mutating(manifest_root, explicit):
    row = freeze(medium())
    rows = [row, medium(confidence="low", family="Unrelated"), medium(hold="another owner has it", family="Elsewhere")]
    if explicit:
        rows.append(owner())
    m = MF.Manifest(rows=rows)
    rd = MR.render(m, manifest_root, provisional_held=True, census=before())
    assert rd.ok(), rd.report()
    assert set(rd.files()) == {PE.REGISTRY, H}
    assert REG in rd.tree.text(PE.REGISTRY)
    assert "PHASE_WAIT = 0x3, " + TAG + "\r\n" in rd.tree.text(H)
    assert len(rd.recon.explained) == 2 and "PHASE_WAIT" in rd.check_rows
    assert row["status"] == "held" and not (manifest_root / PE.REGISTRY).exists()
    selected = MR._selected(m, ["approved"], True)
    MR._require_frozen(selected)
    after = {"magic": before()["magic"][1:], "named": [(C, 1, 8, "A:choose:0", "arg", "enum")]}
    assert MR.verify_sites(selected, before(), after, old={C: OLD + OLD}, new={C: USE + OLD}) == (1, [])
    assert MR.verify_sites(selected, before(), after, old={C: OLD + OLD}, new={C: OLD + USE})[1]
    assert MR.verify_sites(selected, before(), after, old={C: OLD + OLD}, new={C: USE + USE})[1]
    txn.Transaction(rd.tree, [H, PE.REGISTRY]).commit()
    again = MR.render(m, manifest_root, provisional_held=True, census=before())
    assert again.ok() and not again.files(), again.report()


def test_no_silent_demotion_or_missing_statement_or_changed_review(manifest_root):
    for row in [medium(missing="?"), medium(evidence=[], why="?"), dict(freeze(medium()), site_refs=[C + ":2:8"])]:
        rd = MR.render(MF.Manifest(rows=[row]), manifest_root, provisional_held=True, census=before())
        assert rd.errors() and not rd.recon.check(), rd.report()
    (manifest_root / H).write_bytes(b"enum Phase { PHASE_WAIT = 3 };\n")
    rd = MR.render(MF.Manifest(rows=[freeze(medium())]), manifest_root, provisional_held=True, census=before())
    assert any("missing trailing" in p.msg for p in rd.errors()), rd.report()
    for row in [medium(), freeze(medium(site_refs=[])), freeze(medium(site_refs=None)), owner(why=WHY)]:
        with pytest.raises(MF.ManifestError):
            MR._require_frozen([row])


def test_cli_transaction_and_verify_sites_see_same_medium_subset(manifest_root, monkeypatch):
    root = manifest_root
    path = str(root / "review.jsonl")
    monkeypatch.setattr(MR, "__file__", str(root / "tools" / "manifest_render.py"))
    after = {"magic": before()["magic"][1:], "named": [(C, 1, 8, "A:choose:0", "arg", "enum")]}
    monkeypatch.setattr(R, "load_raw", lambda p, **kw: (after if p == "after" else before(), 1))
    monkeypatch.setattr(MS, "sources", lambda *a: ({C: OLD + OLD}, {C: (root / C).read_text()}, {}))
    MF.Manifest(rows=[medium(), owner()]).save(path)
    write = ["render", path, "--provisional-held", "--census", "before", "--write", "--allow", "include/"]
    assert MR.main(write + [PE.REGISTRY]) == 2  # no frozen sites
    assert MR.main(["expect", path, "--provisional-held", "--census", "before", "--write"]) == 0
    assert MR.main(write + [PE.REGISTRY, "--what-if-held"]) == 2
    assert MR.main(write) == 1  # registry not on allowlist
    assert TAG not in (root / H).read_text()
    assert MR.main(write + [PE.REGISTRY]) == 0
    assert (root / PE.REGISTRY).is_file()
    verify = ["verify-sites", path, "--provisional-held", "--before", "before", "--after", "after"]
    assert MR.main(verify) == 1
    (root / C).write_bytes((USE + OLD).encode())
    assert MR.main(verify) == 0
    rows = root / "check.tsv"
    assert MR.main(["check-rows", path, "--provisional-held", "-o", str(rows)]) == 0
    assert "PHASE_WAIT" in rows.read_text()


def test_explicit_macro_anchor_and_frozen_selector(manifest_root):
    (manifest_root / H).write_bytes(b"#define PHASE_SHOW 2\r\n#endif\r\n")
    rule = "rule choose-phase\n  kind: call\n  family: phase\n  calls: choose:0\n  evidence: a reviewed argument\n"
    family = "family phase\n  defines: include/Other/phase.h PHASE_\n  include: Other/phase.h\n"
    rows = [medium(family="PHASE_*", macro=True, rule="choose-phase"),
            MF.new_row("rule", "held", "define", name="choose-phase", text=rule, confidence="medium", hold=MC.MEDIUM_HOLD),
            MF.new_row("family", "held", "define", name="phase", text=family, hold="every rule of this family is held")]
    m = MF.Manifest(rows=rows)
    rd = MR.render(m, manifest_root, provisional_held=True, census=before())
    assert rd.ok(), rd.report()
    assert "#define PHASE_WAIT 0x3 " + TAG + "\r\n#endif" in rd.tree.text(H)
    assert "PHASE_ provisional" in rd.tree.text(PE.REGISTRY)
    assert "rule choose-phase" in rd.tree.text("config/enum_rules.txt")
