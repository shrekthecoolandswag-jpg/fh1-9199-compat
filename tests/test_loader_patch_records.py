import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from build_loader_patch_records import PATCHES, SENTINEL, build_patch_records


class LoaderPatchRecordTests(unittest.TestCase):
    def test_patch_table_offsets_lengths_and_words(self):
        data = build_patch_records()
        offset = 0
        decoded = []
        for address, expected_words in PATCHES:
            patch_offset, length = struct.unpack_from(">II", data, offset)
            offset += 8
            words = struct.unpack_from(">" + "I" * length, data, offset)
            offset += length * 4
            decoded.append((patch_offset, length, words))
            self.assertEqual(patch_offset, address - 0x80000000)
            self.assertEqual(length, len(expected_words))
            self.assertEqual(words, expected_words)

        self.assertEqual(decoded[0][2], (0x48000010,))
        self.assertEqual(decoded[1][2], (0x60000000,) * 3)
        self.assertEqual(decoded[2][2], (0x38600000,))
        self.assertEqual(struct.unpack_from(">I", data, offset)[0], SENTINEL)
        self.assertEqual(len(data), 48)


if __name__ == "__main__":
    unittest.main()
