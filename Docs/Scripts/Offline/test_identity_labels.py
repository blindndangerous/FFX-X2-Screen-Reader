"""Check navigation identities and reproduce the native catalog without writing files."""
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "src/navigation"))
import finish_targets
from identity_labels import (
    authored_name, event_identity, interaction_texts, model_identity, model_kind,
    npc_identity, service_identity,
)

REGENERATE = """Set FFX_EVIDENCE_ROOT to the external RepositoryEvidence directory
and FFX_DATA_PARSER to the FFXDataParser clone. From the repository root run
$E = "$env:FFX_EVIDENCE_ROOT/offline-output/FFX/20261003_audit"
node --max-old-space-size=8192 Docs/Scripts/Offline/npc_calls.mjs "$E/maps_v3.json"
node --max-old-space-size=8192 src/navigation/build_targets.mjs "$E/maps_v3.json"
python -B Docs/Scripts/Offline/infer_npcs.py "$E"
python -B src/navigation/finish_targets.py"""


class IdentityLabels(unittest.TestCase):
    def test_bound_actor_and_static_fallback(self):
        cid_dialogue = ["Cid\nFirst line", "Cid\nSecond line"]
        wakka = [(5, "WAKK", "Wakka")]
        cid = [(0x2101, "CID257", "Cid")]
        self.assertEqual(npc_identity(cid_dialogue, wakka)[:2], ("Wakka", 4))
        self.assertEqual(npc_identity(["Wakka\nFirst line", "Wakka\nSecond line"], cid)[:2], ("Cid", 4))
        self.assertEqual(npc_identity(cid_dialogue, wakka, bound=False)[:2], ("Cid", 3))
        self.assertEqual(npc_identity([], wakka, bound=False)[:2], ("Wakka", 1))
        self.assertEqual(npc_identity([], cid, bound=False)[:2], ("Villager", 1))

    def test_names_roles_and_speakers(self):
        villager = [(0x2002, "ZANA_HAN002", "")]
        al_bhed = [(0x2050, "ALBD_HAN080", "")]
        self.assertEqual(npc_identity(["Talk to Yuna"], al_bhed, "Shopkeeper")[:2], ("Yuna", 4))
        self.assertEqual(npc_identity(["Maechen\nLine one", "Maechen\nLine two"], villager)[:2], ("Maechen", 3))
        self.assertEqual(npc_identity(["\nTalk about Yuna", "\nYuna is nearby"], villager)[0], "Villager")
        self.assertEqual(npc_identity([], al_bhed)[0], "Al Bhed")
        self.assertEqual(npc_identity([], [(0x207a, "MAN_YVNSLD122", "")])[0], "Soldier")
        self.assertEqual(npc_identity([], [(0x207e, "MAN_HIPRST126", "")])[0], "Priest")
        self.assertEqual(npc_identity([], al_bhed, "Innkeeper")[0], "Innkeeper")
        self.assertEqual(npc_identity(["Auron\nLine one", "Yuna\nLine two"], villager)[0], "Villager")
        self.assertEqual(authored_name(["Talk to Yuna", "Talk to Wakka"]), "")

    def test_event_and_model_labels(self):
        self.assertEqual(event_identity(["Press the switch"], [])[0], "Switch")
        self.assertEqual(event_identity(["An inscription is carved here"], [])[0], "Inscription")
        self.assertEqual(event_identity(["A sphere-shaped recess"], [])[0], "Sphere recess")
        self.assertEqual(model_identity(0x500b, "ALBDBOOK011", ""), "Book")
        self.assertEqual(model_kind(0x500b), "object")
        self.assertEqual(model_kind(0x10fa), "character")
        self.assertEqual(model_kind(0x2000), "unknown")
        self.assertEqual(model_identity(0x10d0, "SABO_02", ""), "Cactuar")
        self.assertEqual(model_kind(0x10d0), "character")
        self.assertEqual(model_identity(0x5002, "TAKARABOX002", ""), "Treasure chest")
        for model in (0x5033, 0x5034):
            self.assertEqual(model_kind(model), "character")

    def test_choice_argument_and_services(self):
        rest = "<choice:0>Rest.\n<choice:1>Leave."
        choice = [{"call": 0x13b, "literals": [4, 1, 1, 0, 0, 0, 0]}]
        shop = choice + [{"call": 0x401d}]
        self.assertEqual(interaction_texts(["wrong", rest], choice), [rest])
        self.assertEqual(service_identity(["Would you like to rest here?", rest], choice), "Innkeeper")
        self.assertEqual(service_identity(["<choice:0>Buy.\n<choice:1>Sell."], shop), "Shopkeeper")
        self.assertFalse(service_identity(["<choice:0>Buy something for her."], shop))
        self.assertEqual(event_identity(["<choice:0>Rest."], choice)[0], "Choice event")

    def test_regeneration_matches_catalog_and_audit(self):
        evidence = finish_targets.EVIDENCE
        report = max(evidence.glob("navigation_audit_*.json"), default=None)
        if report is None:
            self.fail(f"Missing navigation audit under {evidence}.\n{REGENERATE}")
        native = finish_targets.ROOT / "src/native"
        try:
            files, summary = finish_targets.build_catalog()
            baseline = {p.name for stem in ("navigation_targets", "navigation_models")
                        for p in native.glob(f"{stem}_*") if p.suffix in (".inc", ".hpp")}
            self.assertEqual(set(files), baseline, REGENERATE)
            for name, content in files.items():
                if (native / name).read_bytes() != content:
                    self.fail(f"Regeneration changed {name}.\n{REGENERATE}")
            rows = json.loads(report.read_text(encoding="utf8"))["labels"]
            calls = json.loads((evidence / "npc_calls.json").read_text(encoding="utf8"))
        except FileNotFoundError as exc:
            self.fail(f"{exc}\n{REGENERATE}")

        # Entry masks are in the catalog. Model IDs are only in the source calls.
        models = {(r["source"], r["worker"]): sorted({
            c["literals"][-1] & 0xffff for c in r["calls"]
            if c["call"] in (1, 0x134) and c["literals"] and isinstance(c["literals"][-1], int)
        }) for r in calls}
        self.assertEqual(len(rows), len(summary["labels"]))
        for row, generated in zip(rows, summary["labels"]):
            self.assertEqual(row, generated)
            self.assertEqual(row["models"], models.get((row["source"], row["worker"]), []), row)
            if row["category"] == "NPC":
                self.assertTrue(row["models"] and all(model_kind(m) == "character" for m in row["models"]), row)
            self.assertNotRegex(row["label"], r"^(?:Talk|Speak|Interact)\b")
            self.assertNotEqual(row["label"], "Menu")

        for script, worker, label, category in [
            ("nagi0000", 10, "Belgemine", "NPC"),
            ("nagi0000", 22, "Maechen", "NPC"),
            ("swin0400", 1, "O’aka", "Shop"),
            ("kami0100", 9, "Book", "Object"),
            ("kami0100", 10, "Book", "Object"),
            ("kami0100", 16, "Primer", "Object"),
            ("guad0100", 20, "Innkeeper", "Shop"),
            ("dome0700", 33, "Trial encounter", "Exit"),
            ("dome0700", 41, "Lift to the Chamber of the Fayth", "Exit"),
        ]:
            matches = [r for r in rows if r["script"] == script and r["worker"] == worker]
            self.assertEqual({(r["label"], r["category"]) for r in matches}, {(label, category)}, (script, worker))
        self.assertEqual(sum(r["script"] == "guad0100" and r["worker"] == 20 for r in rows), 1)


if __name__ == "__main__":
    unittest.main()
