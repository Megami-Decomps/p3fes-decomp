"""config/enum_rules.txt: the guards sitesaudit found too wide, and the one family bug a by-value rewriter cannot see (docs/notes/recovery-inventory-99.md).

The rules replace by VALUE, so the object code never changes and a wrong constant is silent: these tests pin the three records a re-apply of the round 5
rule file must not be able to turn back into the wrong spellings.
"""
from pathlib import Path
import re
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import enum_sites as E  # noqa: E402


def records():
    fams, rules, problems = E.load_rule_file()
    return {f["name"]: f for f in fams}, {r["name"]: r for r in rules}, problems


class RuleFileGuards(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.fams, cls.rules, cls.problems = records()

    def test_the_file_parses(self):
        self.assertEqual([p for p in self.problems if "WARNING" not in p], [])

    def test_no_family_lists_one_value_under_two_names(self):
        """f-formreset-call once listed UNIT_GENUS_MASK_PC=1 and BTLFORMATION_RESET_POSITION=1: by value the first name won at both arguments."""
        dup = {}
        for name, f in self.fams.items():
            seen = {}
            for const, value in (f.get("values") or {}).items():
                seen.setdefault(value, []).append(const)
            for value, consts in seen.items():
                if len(consts) > 1:
                    dup.setdefault(name, {})[hex(value)] = consts
        self.assertEqual(dup, {})

    def test_the_reset_packet_arguments_have_their_own_family(self):
        genus, flags = self.fams["f-formreset-genus"], self.fams["f-formreset-call"]
        self.assertEqual(sorted(genus["values"]), ["UNIT_GENUS_MASK_EC", "UNIT_GENUS_MASK_PC"])
        self.assertEqual(sorted(flags["values"]), ["BTLFORMATION_RESET_POSITION", "BTLFORMATION_RESET_SKIP_MOVING"])
        self.assertEqual(self.rules["r5e1-formreset-genus"]["calls"], [("btlFormationCreateResetPacket", 0)])
        self.assertEqual(self.rules["r5e1-formreset-call"]["calls"], [("btlFormationCreateResetPacket", 1)])
        self.assertEqual(self.rules["r5e1-formreset-genus"]["family"], "f-formreset-genus")
        self.assertEqual(self.rules["r5e1-formreset-call"]["family"], "f-formreset-call")

    def test_btlpacket_flags_stays_out_of_the_unit_payload_structs(self):
        """btlUnit.c's BtlUnitPacketModel / BtlUnitColorWork / BtlUnitPacketResource / BtlUnitPacketRotateTowardUnit have their own `flags` words."""
        files = self.rules["r5e1-btlpacket-flags"]["files"]
        self.assertIsNone(re.search(files, "src/Battle/btlUnit.c"))
        for ok in ("src/Battle/btlAction.c", "src/Battle/btlEffect.c", "src/Battle/btlFormation.c", "src/Battle/btlVoice.c"):
            self.assertIsNotNone(re.search(files, ok), ok)

    def test_personaflags_stays_out_of_the_resource_slots(self):
        """gc_res.c's `persona` is a GcResPersona (slot in use / loaded), not a DatPersonaWork."""
        files = self.rules["r5e3-personaflags"]["files"]
        self.assertIsNone(re.search(files, "src/Main/Social/gc_res.c"))
        for ok in ("src/Main/Battle/Data/datPersona.c", "src/Kernel/h_fileSetup.c", "src/Event/Fcl/fclCombineMisc.c"):
            self.assertIsNotNone(re.search(files, ok), ok)


if __name__ == "__main__":
    unittest.main()
