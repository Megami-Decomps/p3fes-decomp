#!/usr/bin/env python3
"""Census keys of the fields of records with no tag: `Owner::(anonymous:<member path>)`, never a line (QUEUE: anonymous-record keys by member path;
F:-keys split at the LAST dot). The pure helpers always run; the walker test needs libclang."""
import re
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import enum_sites as ES  # noqa: E402
import magic_dossier as M  # noqa: E402
import magic_owner as MO  # noqa: E402
import manifest as MF  # noqa: E402
import readability as R  # noqa: E402

OLD = "F:YUnitWork::(anonymous at include/Yajima/y_misc_internal.h:297:5).unitIndex"
NEW = "F:YUnitWork::(anonymous:unit).unitIndex"


class SplitTests(unittest.TestCase):
    def test_a_field_key_splits_at_the_last_dot(self):
        self.assertEqual(MO.split_field_key("F:Work.state"), ("Work", "state"))
        self.assertEqual(MO.split_field_key("F:Work.items[]"), ("Work", "items[]"))
        self.assertEqual(MO.split_field_key(OLD), ("YUnitWork::(anonymous at include/Yajima/y_misc_internal.h:297:5)", "unitIndex"))
        self.assertEqual(MO.split_field_key(NEW), ("YUnitWork::(anonymous:unit)", "unitIndex"))
        self.assertEqual(MO.named_owner("YUnitWork::(anonymous:unit)"), "YUnitWork")
        self.assertEqual(MO.named_owner("YUnitWork::(anonymous at include/Yajima/y_misc_internal.h:297:5)"), "YUnitWork")
        self.assertEqual(MO.named_owner("Work"), "Work")

    def test_the_dossier_sees_the_struct_and_field_of_either_spelling(self):
        for key in (OLD, NEW):
            self.assertEqual(M.key_family(key), "YUnitWork")
            self.assertEqual(M.label_of(key, {})[1], "unitIndex")
        self.assertEqual(M.label_of("F:Work.state", {}), ("Work", "state"))

    def test_the_rule_selector_reads_the_field_after_the_last_dot(self):
        rule = {"kind": "member", "names": ["unitIndex"]}
        for key in (OLD, NEW, NEW + "[]"):
            self.assertTrue(ES.rule_covers_key(rule, key), key)
        self.assertFalse(ES.rule_covers_key({"kind": "member", "names": ["h"]}, OLD))      # the old cut read `h:297:5).unitIndex` as the field

    def test_anchor_goes_to_the_named_struct_for_both_spellings(self):
        anchors = {"struct": {"YUnitWork": "include/Yajima/y_misc_internal.h"}}
        for key in (OLD, NEW, "F:YUnitWork.state"):
            self.assertEqual(MO.anchor_file(key, anchors), "include/Yajima/y_misc_internal.h", key)

    def test_every_key_validator_accepts_both_spellings_and_nothing_loose(self):
        deep = "F:BtlCamera::(anonymous:1/2/shift).subState"
        for key in (OLD, NEW, deep, "F:Work.state", "F:Work.items[]", "G:gThing", "A:foo:2"):
            self.assertTrue(MF.CENSUS_KEY.match(key), key)
            self.assertTrue(ES.MACHINE_KEY.match(key) or key == OLD, key)
        for key in ("F:Work::(anonymous:).x", "F:Work::(anonymous:a b).x", "F:Work::(anonymous:a//b).x", "F:Work::(anon:1).x", "F:Work::(anonymous:1)"):
            self.assertFalse(MF.CENSUS_KEY.match(key), key)
        self.assertTrue(R.ACCEPTED_KEY.match("F:BtlCamera::(anonymous:*).subState"))
        self.assertTrue(R.ACCEPTED_KEY.match(deep))
        self.assertIsNone(MO.host_problem(NEW))
        self.assertEqual(MO.portable_spelling(NEW), NEW)

    def test_an_old_spelling_is_still_made_portable(self):
        self.assertEqual(MO.portable_spelling("F:YUnitWork::(anonymous at /work/include/Yajima/y_misc_internal.h:297:5).unitIndex"), OLD)


HEADER = '''typedef int s32;
typedef struct { s32 t; } Tagged;
struct Work {
    s32 state;
    struct { s32 a; } unit;
    struct { s32 b; } items[2];
    struct { s32 c; };
    union { s32 u0; struct { s32 d; s32 e; }; };
    struct { union { s32 f; } inner; } outer;
    struct { s32 g; } *link;
    Tagged tagged;
};
'''
UNIT = '''#include "w.h"
void f(struct Work *w)
{
    if (w->unit.a == 3) { w->state = 1; }
    if (w->items[0].b == 4) { w->state = 1; }
    if (w->c == 5) { w->state = 1; }
    if (w->u0 == 6) { w->state = 1; }
    if (w->d == 7) { w->state = 1; }
    if (w->outer.inner.f == 8) { w->state = 1; }
    if (w->link->g == 9) { w->state = 1; }
    if (w->tagged.t == 10) { w->state = 1; }
}
'''

try:
    import clang.cindex  # noqa: F401
    HAVE_CLANG = True
except ImportError:
    HAVE_CLANG = False


@unittest.skipUnless(HAVE_CLANG, "python clang bindings (libclang 18) not installed")
class WalkerKeyTests(unittest.TestCase):
    def keys(self, header, root):
        (root / "src").mkdir(parents=True)
        (root / "include").mkdir()
        (root / "include" / "w.h").write_text(header, encoding="latin-1")
        (root / "src" / "unit.c").write_text(UNIT, encoding="latin-1")
        old = R.REPO
        R.REPO = root
        R._TEXT.clear()
        try:
            rec = R.Walker(str(root / "src" / "unit.c"), False, {}).run(set())
        finally:
            R.REPO = old
            R._TEXT.clear()
        return {r[5]: r[3] for r in rec["magic"] if r[3].startswith("F:") and r[3] != "F:Work.state"}

    def test_keys_follow_the_member_path_not_the_line(self):
        with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
            ka = self.keys(HEADER, Path(a) / "p3 checkout")
            kb = self.keys("\n\n/* a comment block\n   that moves everything down */\n" + HEADER.replace("struct Work {", "\nstruct Work {"), Path(b) / "other" / "x")
        want = {3: "F:Work::(anonymous:unit).a", 4: "F:Work::(anonymous:items).b",
                5: "F:Work::(anonymous:1).c", 6: "F:Work::(anonymous:2).u0", 7: "F:Work::(anonymous:2/1).d",
                8: "F:Work::(anonymous:outer/inner).f", 9: "F:Work::(anonymous:link).g", 10: "F:Tagged.t"}
        self.assertEqual(ka, want)
        self.assertEqual(kb, want)                      # a header that gained lines, in another checkout: the same keys
        for key in ka.values():
            self.assertIsNone(MO.host_problem(key), key)
            self.assertIsNone(re.search(r"\bat\b|:\d+:\d+", key), key)
            self.assertTrue(MF.CENSUS_KEY.match(key), key)


if __name__ == "__main__":
    unittest.main()
