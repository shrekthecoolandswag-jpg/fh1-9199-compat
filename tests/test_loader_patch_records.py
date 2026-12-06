import re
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

    def test_assembly_fragment_matches_generated_records(self):
        source_path = Path(__file__).resolve().parents[1] / "patches/9199/fh1_loader_checks.S"
        source = source_path.read_text(encoding="utf-8")
        blocks = re.findall(
            r"KMAKEPATCH\\s+(0x[0-9A-Fa-f]+)\\s+0:\\s*(.*?)\\s*9:",
            source,
            flags=re.DOTALL,
        )
        parsed = []
        for address, body in blocks:
            instructions = [
                line.split("/*", 1)[0].split("#", 1)[0].strip().lower()
                for line in body.splitlines()
            ]
            instructions = [line for line in instructions if line]
            parsed.append((int(address, 16), tuple(instructions)))

        self.assertEqual(
            parsed,
            [
                (0x800785E4, ("b 0x10",)),
                (0x800785E8, ("nop", "nop", "nop")),
                (0x800791C8, ("li %r3, 0",)),
            ],
        )


if __name__ == "__main__":
    unittest.main()
