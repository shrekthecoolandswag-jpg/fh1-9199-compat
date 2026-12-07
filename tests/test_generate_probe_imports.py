import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from generate_probe_imports import collect_imports, render_header

FH1_TITLE_ID = 0x4D5309C9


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
    def test_collects_unique_ordinals_across_all_three_modules(self):
        report = {
            "format": "fh1-9199-import-audit-v1",
            "modules": [
                {"module": "default.xex", "title_id": FH1_TITLE_ID, "libraries": [
                    library("xboxkrnl.exe", [0x100, 0x101]),
                    library("xam.xex", [0x69]),
                ]},
                {"module": "XMediaFacade_default.xex", "title_id": FH1_TITLE_ID,
                 "libraries": [library("xboxkrnl.exe", [0x102])]},
                {"module": "SpeechFacade_default.xex", "title_id": FH1_TITLE_ID,
                 "libraries": [
                    library("XBOXKRNL.EXE", [0x101, 0x102]),
                    library("XAM.XEX", [0x69, 0x70]),
                ]},
            ],
        }
        kernel, xam, modules = collect_imports(report)
        self.assertEqual(kernel, [0x100, 0x101, 0x102])
        self.assertEqual(xam, [0x69, 0x70])
        self.assertEqual(
            modules,
            ["default.xex", "XMediaFacade_default.xex", "SpeechFacade_default.xex"],
        )

    def test_generated_header_marks_exact_manifest(self):
        header = render_header([0x100], [0x69, 0x70], ["default.xex"])
        self.assertIn("#define FH1_IMPORT_MANIFEST_EXACT 1", header)
        self.assertIn("#define FH1_KERNEL_CANDIDATES_COUNT 1", header)
        self.assertIn("#define FH1_XAM_CANDIDATES_COUNT 2", header)
        self.assertIn("0x0100", header)
        self.assertIn("0x0069, 0x0070", header)


    def test_committed_manifest_produces_all_exact_import_ordinals(self):
        manifest_path = Path(__file__).resolve().parents[1] / "data" / "fh1_import_manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        kernel, xam, modules = collect_imports(manifest)
        self.assertEqual(len(modules), 3)
        self.assertEqual(len(kernel), 239)
        self.assertEqual(len(xam), 182)
        self.assertEqual(kernel, sorted(set(kernel)))
        self.assertEqual(xam, sorted(set(xam)))
        header = render_header(kernel, xam, modules)
        self.assertIn("#define FH1_IMPORT_MANIFEST_EXACT 1", header)
        self.assertIn("#define FH1_KERNEL_CANDIDATES_COUNT 239", header)
        self.assertIn("#define FH1_XAM_CANDIDATES_COUNT 182", header)

    def test_rejects_unknown_library_instead_of_dropping_imports(self):
        report = {
            "format": "fh1-9199-import-audit-v1",
            "modules": [{"module": "default.xex", "title_id": FH1_TITLE_ID,
                         "libraries": [library("unknown.xex", [1])]}],
        }
        with self.assertRaisesRegex(ValueError, "unsupported import library"):
            collect_imports(report)

    def test_rejects_bad_record_validation(self):
        bad = library("xam.xex", [0x69])
        bad["all_iat_thunk_ordinals_match"] = False
        report = {
            "format": "fh1-9199-import-audit-v1",
            "modules": [{"module": "default.xex", "title_id": FH1_TITLE_ID,
                         "libraries": [bad]}],
        }
        with self.assertRaisesRegex(ValueError, "ordinal mismatch"):
            collect_imports(report)


    def test_accepts_facade_modules_without_execution_id(self):
        report = {
            "format": "fh1-9199-import-audit-v1",
            "modules": [
                {"module": "default.xex", "title_id": FH1_TITLE_ID, "libraries": []},
                {"module": "XMediaFacade_default.xex", "title_id": None, "libraries": []},
                {"module": "SpeechFacade_default.xex", "title_id": 0, "libraries": []},
            ],
        }
        kernel, xam, modules = collect_imports(report)
        self.assertEqual(kernel, [])
        self.assertEqual(xam, [])
        self.assertEqual(len(modules), 3)

    def test_rejects_wrong_title_id(self):
        report = {
            "format": "fh1-9199-import-audit-v1",
            "modules": [{"module": "default.xex", "title_id": 0x12345678,
                         "libraries": []}],
        }
        with self.assertRaisesRegex(ValueError, "expected FH1 title ID"):
            collect_imports(report)


    def test_rejects_duplicate_modules(self):
        module = {"module": "default.xex", "title_id": FH1_TITLE_ID, "libraries": []}
        report = {
            "format": "fh1-9199-import-audit-v1",
            "modules": [module, module,
                {"module": "XMediaFacade_default.xex", "title_id": None, "libraries": []},
                {"module": "SpeechFacade_default.xex", "title_id": None, "libraries": []}],
        }
        with self.assertRaisesRegex(ValueError, "duplicate FH1 module"):
            collect_imports(report)

    def test_rejects_incomplete_module_set(self):
        report = {
            "format": "fh1-9199-import-audit-v1",
            "modules": [{"module": "default.xex", "title_id": FH1_TITLE_ID,
                         "libraries": []}],
        }
        with self.assertRaisesRegex(ValueError, "incomplete FH1 module set"):
            collect_imports(report)


if __name__ == "__main__":
    unittest.main()
