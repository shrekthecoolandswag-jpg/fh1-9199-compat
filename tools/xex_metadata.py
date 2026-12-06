#!/usr/bin/env python3
"""Read-only XEX2 header metadata inspector; does not decrypt the image."""
from __future__ import annotations
import argparse
import hashlib
import json
import struct
from pathlib import Path

EXECUTION_INFO = 0x00040006
IMPORT_LIBRARIES = 0x000103FF
STATIC_LIBRARIES = 0x000200FF

def be32(data: bytes, off: int) -> int:
    if off < 0 or off + 4 > len(data):
        raise ValueError(f"truncated 32-bit field at 0x{off:X}")
    return struct.unpack_from(">I", data, off)[0]

def parse(path: Path) -> dict:
    raw = path.read_bytes()
    if len(raw) < 0x18 or raw[:4] != b"XEX2":
        raise ValueError(f"{path}: not a complete XEX2 file")
    security_offset = be32(raw, 0x10)
    optional_count = be32(raw, 0x14)
    table_end = 0x18 + optional_count * 8
    if table_end > len(raw):
        raise ValueError(f"{path}: truncated optional-header table")

    headers = {}
    for i in range(optional_count):
        key = be32(raw, 0x18 + i * 8)
        value = be32(raw, 0x1C + i * 8)
        headers[key] = value

    result = {
        "file": path.name,
        "size": len(raw),
        "sha256": hashlib.sha256(raw).hexdigest(),
        "xex_magic": raw[:4].decode("ascii"),
        "security_info_offset": f"0x{security_offset:08X}",
        "optional_header_count": optional_count,
        "optional_headers": {f"0x{k:08X}": f"0x{v:08X}" for k, v in headers.items()},
        "execution_info": None,
        "import_libraries": None,
        "static_libraries": None,
        "limitations": [
            "Header-only parser: it does not decrypt or map the XEX image.",
            "It reports import-library metadata but does not extract ordinal thunks.",
            "A metadata minimum-version value is not proof of actual 9199 incompatibility."
        ]
    }

    if security_offset and security_offset + 0x118 <= len(raw):
        result["execution_info"] = {
            "media_id": raw[security_offset + 0x10:security_offset + 0x14].hex().upper(),
            "version": list(struct.unpack_from(">4H", raw, security_offset + 0x18)),
            "base_version": list(struct.unpack_from(">4H", raw, security_offset + 0x20)),
            "title_id": f"0x{be32(raw, security_offset + 0x30):08X}",
            "platform": f"0x{be32(raw, security_offset + 0x34):08X}",
            "executable_version": f"0x{be32(raw, security_offset + 0x38):08X}",
            "disc_number": raw[security_offset + 0x3C],
            "disc_count": raw[security_offset + 0x3D],
            "savegame_id": f"0x{be32(raw, security_offset + 0x40):08X}",
            "load_address": f"0x{be32(raw, security_offset + 0x110):08X}"
        }

    if IMPORT_LIBRARIES in headers:
        off = headers[IMPORT_LIBRARIES]
        if off + 4 <= len(raw):
            size = be32(raw, off)
            if size >= 4 and off + size <= len(raw):
                result["import_libraries"] = {
                    "offset": f"0x{off:08X}",
                    "section_size": size,
                    "raw_sha256": hashlib.sha256(raw[off:off+size]).hexdigest(),
                    "note": "Use a full XEX parser for library records and thunk ordinals."
                }

    if STATIC_LIBRARIES in headers:
        off = headers[STATIC_LIBRARIES]
        if off + 4 <= len(raw):
            size = be32(raw, off)
            if size >= 4 and off + size <= len(raw):
                result["static_libraries"] = {
                    "offset": f"0x{off:08X}",
                    "section_size": size,
                    "raw_sha256": hashlib.sha256(raw[off:off+size]).hexdigest(),
                    "note": "Raw section fingerprint only; names/versions require decoding."
                }
    return result

def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("xex", nargs="+", type=Path)
    ap.add_argument("-o", "--output", type=Path)
    args = ap.parse_args()
    report = {
        "title": "Forza Horizon (Xbox 360)",
        "expected_title_id": "4D5309C9",
        "modules": [parse(p) for p in args.xex]
    }
    rendered = json.dumps(report, indent=2)
    if args.output:
        args.output.write_text(rendered + "\n", encoding="utf-8")
    else:
        print(rendered)
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
