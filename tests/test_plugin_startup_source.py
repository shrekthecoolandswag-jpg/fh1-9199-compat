from pathlib import Path
import json
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]


class PluginStartupSourceTests(unittest.TestCase):
    def test_plugin_only_reads_kernel_and_xam_export_metadata(self):
        source = (ROOT / "plugin" / "src" / "main.rs").read_text(
            encoding="utf-8"
        )
        self.assertIn("XexGetModuleHandle(module_name.as_ptr()", source)
        self.assertIn('inspect_module(b"xboxkrnl.exe\\0", b"KRNL", log)', source)
        self.assertIn('inspect_module(b"xam.xex\\0", b"XAM", log)', source)
        self.assertIn("read_be32", source)
        self.assertIn("XEX_EXPORT_MAGIC_0", source)
        self.assertIn("XEX_SECURITY_EXPORT_TABLE_OFFSET", source)
        self.assertIn("FH1_XAM_PROVISIONAL_ORDINALS: [u16; 32]", source)
        self.assertIn("log_import_ordinal_state", source)
        self.assertNotIn("MmQueryAddressProtect", source)
        self.assertNotIn("MmSetAddressProtect", source)
        self.assertNotIn("Export table page protection=", source)
        self.assertNotIn("Export pointer page protection=", source)
        self.assertNotIn("FH1PatchEmptyXexExportSlot", source)
        self.assertNotIn("FH1SetXexExportSlotValue", source)
        self.assertNotIn("FH1ApplyXamShimInstallPlan", source)
        self.assertNotIn("MmSetAddressProtect", source)
        self.assertIn("NtCreateFile", source)
        self.assertIn("NtWriteFile", source)
        self.assertIn("NtClose", source)
        self.assertIn("LOG_WRITE_FAILURES", source)
        self.assertIn("LOG_OPEN_FAILURES", source)
        self.assertIn("FH1GetStartupLogWriteFailures", source)
        self.assertIn("FH1GetStartupLogOpenFailures", source)


    def test_xam_provisional_import_list_matches_inventory(self):
        source = (ROOT / "plugin" / "src" / "main.rs").read_text(
            encoding="utf-8"
        )
        array_body = source.split("FH1_XAM_PROVISIONAL_ORDINALS", 1)[1]
        array_body = array_body.split("= [", 1)[1].split("];", 1)[0]
        ordinals = [int(value) for value in re.findall(r"\d+", array_body)]
        inventory = json.loads(
            (ROOT / "data" / "9199_import_availability.json").read_text(
                encoding="utf-8"
            )
        )
        xam_data = inventory["inventories"]["xam"]
        self.assertEqual(xam_data["inventory_status"], "provisional_unverified")
        xam = xam_data["unavailable_fh1_import_ordinals"]
        expected = sorted(xam["empty"] + xam["outside_table"])
        self.assertEqual(ordinals, expected)
        self.assertEqual(len(set(ordinals)), 32)


    def test_kernel_unavailable_import_list_matches_9199_inventory(self):
        source = (ROOT / "plugin" / "src" / "main.rs").read_text(
            encoding="utf-8"
        )
        array_body = source.split("FH1_KERNEL_UNAVAILABLE_ORDINALS", 1)[1]
        array_body = array_body.split("= [", 1)[1].split("];", 1)[0]
        ordinals = [int(value) for value in re.findall(r"\d+", array_body)]
        inventory = json.loads(
            (ROOT / "data" / "9199_import_availability.json").read_text(
                encoding="utf-8"
            )
        )
        kernel = inventory["inventories"]["xboxkrnl"]["unavailable_fh1_import_ordinals"]
        expected = sorted(kernel["empty"] + kernel["outside_table"])
        self.assertEqual(ordinals, expected)
        self.assertEqual(len(set(ordinals)), 22)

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
