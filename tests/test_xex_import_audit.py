import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from xex_import_audit import decode_import_records, read_be32


class ImportAuditTests(unittest.TestCase):
    def test_decodes_iat_and_thunk_descriptors(self):
        base = 0x82000000
        image = bytearray(0x100)
        struct.pack_into(">I", image, 0x20, (0 << 24) | 0x0123)
        struct.pack_into(">I", image, 0x40, (1 << 24) | 0x0123)
        library = {"name": "xboxkrnl.exe", "records": [base + 0x20, base + 0x40]}

        result = decode_import_records(library, bytes(image), base)

        self.assertEqual(len(result), 1)
        self.assertEqual(result[0]["ordinal"], 0x0123)
        self.assertEqual(result[0]["import_kind"], "function")
        self.assertTrue(result[0]["record_types_valid"])
        self.assertTrue(result[0]["iat_thunk_ordinals_match"])

    def test_accepts_single_variable_record(self):
        base = 0x82000000
        image = bytearray(0x80)
        struct.pack_into(">I", image, 0x10, (0 << 24) | 0x0020)

        result = decode_import_records(
            {"name": "xboxkrnl.exe", "records": [base + 0x10]},
            bytes(image), base,
        )

        self.assertEqual(len(result), 1)
        self.assertEqual(result[0]["import_kind"], "variable_or_unpaired")
        self.assertIsNone(result[0]["thunk_address"])
        self.assertTrue(result[0]["record_types_valid"])
        self.assertIsNone(result[0]["iat_thunk_ordinals_match"])

    def test_mixed_variable_and_function_records(self):
        base = 0x82000000
        image = bytearray(0x100)
        struct.pack_into(">I", image, 0x10, (0 << 24) | 0x0020)
        struct.pack_into(">I", image, 0x30, (0 << 24) | 0x0030)
        struct.pack_into(">I", image, 0x50, (1 << 24) | 0x0030)

        result = decode_import_records(
            {"name": "xboxkrnl.exe", "records": [base + 0x10, base + 0x30, base + 0x50]},
            bytes(image), base,
        )

        self.assertEqual(len(result), 2)
        self.assertEqual([x["import_kind"] for x in result],
                         ["variable_or_unpaired", "function"])
        self.assertTrue(result[1]["iat_thunk_ordinals_match"])
        self.assertTrue(all(x["record_types_valid"] for x in result))

    def test_detects_mismatched_ordinals(self):
        base = 0x82000000
        image = bytearray(0x80)
        struct.pack_into(">I", image, 0x10, (0 << 24) | 0x10)
        struct.pack_into(">I", image, 0x30, (1 << 24) | 0x11)
        result = decode_import_records(
            {"name": "xam.xex", "records": [base + 0x10, base + 0x30]},
            bytes(image), base,
        )
        self.assertFalse(result[0]["iat_thunk_ordinals_match"])

    def test_rejects_thunk_without_iat(self):
        base = 0x82000000
        image = bytearray(0x80)
        struct.pack_into(">I", image, 0x10, (1 << 24) | 0x10)
        result = decode_import_records(
            {"name": "xam.xex", "records": [base + 0x10]},
            bytes(image), base,
        )
        self.assertFalse(result[0]["record_types_valid"])
        self.assertEqual(result[0]["import_kind"], "orphan_thunk")

    def test_rejects_unknown_record_type(self):
        base = 0x82000000
        image = bytearray(0x80)
        struct.pack_into(">I", image, 0x10, (2 << 24) | 0x10)
        result = decode_import_records(
            {"name": "xam.xex", "records": [base + 0x10]},
            bytes(image), base,
        )
        self.assertFalse(result[0]["record_types_valid"])

    def test_rejects_out_of_range_virtual_address(self):
        with self.assertRaises(ValueError):
            read_be32(b"\0" * 8, 0x82001000, 0x82000000)


if __name__ == "__main__":
    unittest.main()
