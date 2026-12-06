import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from generate_probe_imports import collect_imports, render_header


def entry(ordinal):
    return {"ordinal": ordinal, "iat_address": "0x82001000"}


def library(name, ordinals):
    return {
        "name": name,
        "all_record_types_valid": True,
        "all_iat_thunk_ordinals_match": True,
        "imports": [entry(value) for value in ordinals],
    }


class ProbeImportGeneratorTests(unittest.TestCase):
    def test_collects_unique_ordinals_across_modules(self):
        report = {
            "format": "fh1-9199-import-audit-v1",
            "modules": [
                {"module": "default.xex", "libraries": [
                    library("xboxkrnl.exe", [0x100, 0x101]),
                    library("xam.xex", [0x69]),
                ]},
                {"module": "SpeechFacade_default.xex", "libraries": [
                    library("XBOXKRNL.EXE", [0x101, 0x102]),
                    library("XAM.XEX", [0x69, 0x70]),
                ]},
            ],
        }
        kernel, xam, modules = collect_imports(report)
        self.assertEqual(kernel, [0x100, 0x101, 0x102])
        self.assertEqual(xam, [0x69, 0x70])
        self.assertEqual(modules, ["default.xex", "SpeechFacade_default.xex"])

    def test_generated_header_marks_exact_manifest(self):
        header = render_header([0x100], [0x69, 0x70], ["default.xex"])
        self.assertIn("#define FH1_IMPORT_MANIFEST_EXACT 1", header)
        self.assertIn("#define FH1_KERNEL_CANDIDATES_COUNT 1", header)
        self.assertIn("#define FH1_XAM_CANDIDATES_COUNT 2", header)
        self.assertIn("0x0100", header)
        self.assertIn("0x0069, 0x0070", header)

    def test_rejects_unknown_library_instead_of_dropping_imports(self):
        report = {
            "format": "fh1-9199-import-audit-v1",
            "modules": [{"module": "default.xex", "libraries": [
                library("unknown.xex", [1])
            ]}],
        }
        with self.assertRaisesRegex(ValueError, "unsupported import library"):
            collect_imports(report)

    def test_rejects_bad_record_validation(self):
        bad = library("xam.xex", [0x69])
        bad["all_iat_thunk_ordinals_match"] = False
        report = {"format": "fh1-9199-import-audit-v1",
                  "modules": [{"module": "default.xex", "libraries": [bad]}]}
        with self.assertRaisesRegex(ValueError, "ordinal mismatch"):
            collect_imports(report)


if __name__ == "__main__":
    unittest.main()
