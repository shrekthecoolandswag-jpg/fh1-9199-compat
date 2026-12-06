import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from xex_import_audit import decode_import_pairs, read_be32


class ImportAuditTests(unittest.TestCase):
    def test_decodes_iat_and_thunk_descriptors(self):
        base = 0x82000000
        image = bytearray(0x100)
        struct.pack_into(">I", image, 0x20, (0 << 24) | 0x0123)
        struct.pack_into(">I", image, 0x40, (1 << 24) | 0x0123)
        library = {"name": "xboxkrnl.exe", "records": [base + 0x20, base + 0x40]}

        result = decode_import_pairs(library, bytes(image), base)

        self.assertEqual(len(result), 1)
        self.assertEqual(result[0]["ordinal"], 0x0123)
        self.assertTrue(result[0]["record_types_valid"])
        self.assertTrue(result[0]["iat_thunk_ordinals_match"])

    def test_detects_mismatched_ordinals(self):
        base = 0x82000000
        image = bytearray(0x80)
        struct.pack_into(">I", image, 0x10, (0 << 24) | 0x10)
        struct.pack_into(">I", image, 0x30, (1 << 24) | 0x11)
        result = decode_import_pairs(
            {"name": "xam.xex", "records": [base + 0x10, base + 0x30]},
            bytes(image), base,
        )
        self.assertFalse(result[0]["iat_thunk_ordinals_match"])

    def test_rejects_bad_record_type(self):
        base = 0x82000000
        image = bytearray(0x80)
        struct.pack_into(">I", image, 0x10, (1 << 24) | 0x10)
        struct.pack_into(">I", image, 0x30, (1 << 24) | 0x10)
        result = decode_import_pairs(
            {"name": "xboxkrnl.exe", "records": [base + 0x10, base + 0x30]},
            bytes(image), base,
        )
        self.assertFalse(result[0]["record_types_valid"])

    def test_rejects_out_of_range_virtual_address(self):
        with self.assertRaises(ValueError):
            read_be32(b"\0" * 8, 0x82001000, 0x82000000)

    def test_rejects_odd_record_count(self):
        with self.assertRaises(ValueError):
            decode_import_pairs({"name": "xboxkrnl.exe", "records": [0x82000000]},
                                b"\0" * 16, 0x82000000)


if __name__ == "__main__":
    unittest.main()
