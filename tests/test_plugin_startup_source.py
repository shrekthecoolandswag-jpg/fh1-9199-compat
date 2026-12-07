from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]


class PluginStartupSourceTests(unittest.TestCase):
    def test_plugin_only_reads_xam_export_metadata(self):
        source = (ROOT / "plugin" / "src" / "main.rs").read_text(
            encoding="utf-8"
        )
        self.assertIn('XexGetModuleHandle(c"xam.xex"', source)
        self.assertIn("FH1GetLoadedModuleImageInfo", source)
        self.assertIn("FH1GetModuleExportTableBounds", source)
        self.assertIn("FH1GetXexExportTableInfo", source)
        self.assertNotIn("FH1PatchEmptyXexExportSlot", source)
        self.assertNotIn("FH1SetXexExportSlotValue", source)
        self.assertNotIn("FH1ApplyXamShimInstallPlan", source)

    def test_plugin_logs_startup_summary_to_usb(self):
        source = (ROOT / "plugin" / "src" / "main.rs").read_text(
            encoding="utf-8"
        )
        self.assertIn("FH1UsbLogOpen()", source)
        self.assertIn("FH1UsbLogWrite", source)
        self.assertIn("FH1UsbLogClose()", source)


if __name__ == "__main__":
    unittest.main()
