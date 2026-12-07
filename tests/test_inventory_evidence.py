"""Keep unverified XAM slot data from becoming an installer prerequisite."""

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class InventoryEvidenceTests(unittest.TestCase):
    def test_xam_inventory_is_explicitly_provisional(self):
        report = json.loads(
            (ROOT / "data" / "9199_import_availability.json").read_text()
        )
        xam = report["inventories"]["xam"]
        self.assertEqual(xam["inventory_status"], "provisional_unverified")
        self.assertIn("has no committed derivation", xam["provenance_note"])
        self.assertIn("first-block decryption did not match", xam["provenance_note"])
        self.assertIn("devkit-key result has not been checked", xam["provenance_note"])

    def test_kernel_sha384_ordinal_is_imported_but_semantically_suspect(self):
        availability = json.loads(
            (ROOT / "data" / "9199_import_availability.json").read_text()
        )
        manifest = json.loads(
            (ROOT / "data" / "fh1_import_manifest.json").read_text()
        )
        suspect = availability["inventories"]["xboxkrnl"]["suspect_present_imports"]
        self.assertEqual(suspect[0]["ordinal"], 792)
        self.assertEqual(suspect[0]["ordinal_hex"], "0x0318")
        self.assertIn(792, manifest["union"]["xboxkrnl.exe"])
        self.assertEqual(
            suspect[0]["evidence_status"],
            "reported_static_analysis_not_independently_reproduced",
        )

    def test_kernel_inventory_records_the_expected_input_hash(self):
        report = json.loads(
            (ROOT / "data" / "9199_import_availability.json").read_text()
        )
        kernel = report["inventories"]["xboxkrnl"]
        self.assertEqual(kernel["inventory_status"], "offline_source_hash_recorded")
        self.assertEqual(
            kernel["source_sha256"],
            "16b376a2584db6585825890d661d4019dff3168e98aa7739e49b5d2d9e012021",
        )


if __name__ == "__main__":
    unittest.main()
