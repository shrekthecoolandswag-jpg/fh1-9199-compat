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
