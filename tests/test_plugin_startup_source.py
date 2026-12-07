from pathlib import Path
import json
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]


class PluginStartupSourceTests(unittest.TestCase):
    def test_plugin_only_reads_xam_export_metadata(self):
        source = (ROOT / "plugin" / "src" / "main.rs").read_text(
            encoding="utf-8"
        )
        self.assertIn('XexGetModuleHandle(c"xam.xex"', source)
        self.assertIn("read_be32", source)
        self.assertIn("XEX_EXPORT_MAGIC_0", source)
        self.assertIn("XEX_SECURITY_EXPORT_TABLE_OFFSET", source)
        self.assertIn("FH1_XAM_UNAVAILABLE_ORDINALS: [u16; 32]", source)
        self.assertIn("log_xam_ordinal_state", source)
        self.assertNotIn("FH1PatchEmptyXexExportSlot", source)
        self.assertNotIn("FH1SetXexExportSlotValue", source)
        self.assertNotIn("FH1ApplyXamShimInstallPlan", source)
        self.assertNotIn("MmSetAddressProtect", source)
        self.assertIn("NtCreateFile", source)
        self.assertIn("NtWriteFile", source)
        self.assertIn("NtClose", source)


    def test_xam_unavailable_import_list_matches_9199_inventory(self):
        source = (ROOT / "plugin" / "src" / "main.rs").read_text(
            encoding="utf-8"
        )
        match = re.search(
            r"FH1_XAM_UNAVAILABLE_ORDINALS: \\[u16; 32\\] = \\[(.*?)\\];",
            source,
            re.DOTALL,
        )
        self.assertIsNotNone(match)
        ordinals = [int(value) for value in re.findall(r"\\d+", match.group(1))]
        inventory = json.loads(
            (ROOT / "data" / "9199_import_availability.json").read_text(
                encoding="utf-8"
            )
        )
        xam = inventory["inventories"]["xam"]["unavailable_fh1_import_ordinals"]
        expected = sorted(xam["empty"] + xam["outside_table"])
        self.assertEqual(ordinals, expected)
        self.assertEqual(len(set(ordinals)), 32)

    def test_plugin_logs_startup_summary_to_usb(self):
        source = (ROOT / "plugin" / "src" / "main.rs").read_text(
            encoding="utf-8"
        )
        self.assertIn("fn open_usb_log()", source)
        self.assertIn("NtCreateFile", source)
        self.assertIn("NtWriteFile", source)
        self.assertIn("NtClose(handle)", source)


if __name__ == "__main__":
    unittest.main()
