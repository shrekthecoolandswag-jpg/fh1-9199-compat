#!/usr/bin/env python3
"""Build the three documented retail-9199 loader patch records.

The output is a XeBuild patch-table fragment, not a NAND image or flashable
kernel. Words are emitted big-endian, matching the PowerPC patch table.
"""
from __future__ import annotations

import argparse
import struct
from pathlib import Path

KERNEL_BASE = 0x80000000
SENTINEL = 0xFFFFFFFF

PATCHES = (
    (0x800785E4, (0x48000010,)),                 # b 0x10
    (0x800785E8, (0x60000000, 0x60000000, 0x60000000)),  # nop x3
    (0x800791C8, (0x38600000,)),                 # li r3, 0
)


def build_patch_records() -> bytes:
    output = bytearray()
    for address, words in PATCHES:
        if address < KERNEL_BASE:
            raise ValueError(f"kernel patch address below KBASE: 0x{address:08X}")
        output.extend(struct.pack(">II", address - KERNEL_BASE, len(words)))
        for word in words:
            output.extend(struct.pack(">I", word))
    output.extend(struct.pack(">I", SENTINEL))
    return bytes(output)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-o", "--output", type=Path, required=True,
                        help="output path for the patch-table fragment")
    args = parser.parse_args()
    data = build_patch_records()
    args.output.write_bytes(data)
    print(f"Wrote {len(data)} bytes to {args.output}")
    print(f"Patch-table fragment SHA-256: __HASH__")
    return 0


if __name__ == "__main__":
    import hashlib
    # Keep the digest calculation in the command-line path only.
    import sys
    source = build_patch_records()
    # Replace the placeholder print without duplicating output generation.
    main()
