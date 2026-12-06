#!/usr/bin/env python3
"""Extract per-module XEX import ordinals using xex2ool and the loaded PE image.

Requires xex2ool (landaire/acceleration). Reads local XEX files only; never
uploads, modifies, or writes back to the supplied game files.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import struct
import subprocess
import tempfile
from pathlib import Path
from typing import Any


def run_xex2ool(executable: str, *args: str) -> str:
    completed = subprocess.run(
        [executable, *args],
        check=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )
    return completed.stdout


def read_be32(image: bytes, address: int, load_address: int) -> int:
    offset = address - load_address
    if offset < 0 or offset + 4 > len(image):
        raise ValueError(
            f"record VA 0x{address:08X} maps outside extracted image "
            f"(load base 0x{load_address:08X}, image size 0x{len(image):X})"
        )
    return struct.unpack_from(">I", image, offset)[0]


def decode_import_pairs(library: dict[str, Any], image: bytes,
                        load_address: int) -> list[dict[str, Any]]:
    records = library.get("records")
    if not isinstance(records, list) or len(records) % 2:
        raise ValueError(
            f"{library.get('name', '<unnamed>')}: import record list is not "
            "an even-length IAT/thunk address sequence"
        )

    decoded = []
    for index in range(0, len(records), 2):
        iat_address, thunk_address = records[index:index + 2]
        if not isinstance(iat_address, int) or not isinstance(thunk_address, int):
            raise ValueError("non-integer address in xex2ool import records")

        iat_word = read_be32(image, iat_address, load_address)
        thunk_word = read_be32(image, thunk_address, load_address)
        iat_type = (iat_word >> 24) & 0xFF
        thunk_type = (thunk_word >> 24) & 0xFF
        iat_ordinal = iat_word & 0xFFFF
        thunk_ordinal = thunk_word & 0xFFFF

        decoded.append({
            "index": index // 2,
            "ordinal": iat_ordinal,
            "ordinal_hex": f"0x{iat_ordinal:04X}",
            "iat_address": f"0x{iat_address:08X}",
            "thunk_address": f"0x{thunk_address:08X}",
            "iat_record_type": iat_type,
            "thunk_record_type": thunk_type,
            "iat_thunk_ordinals_match": iat_ordinal == thunk_ordinal,
            "record_types_valid": iat_type == 0 and thunk_type == 1,
            "raw_iat_descriptor": f"0x{iat_word:08X}",
            "raw_thunk_descriptor": f"0x{thunk_word:08X}",
        })
    return decoded


def inspect_xex(path: Path, xex2ool: str) -> dict[str, Any]:
    path = path.resolve()
    digest = hashlib.sha256(path.read_bytes()).hexdigest()

    info_text = run_xex2ool(xex2ool, "-f", "json", "info", str(path))
    info = json.loads(info_text)
    load_address = info.get("load_address")
    if not isinstance(load_address, int):
        raise ValueError(f"{path.name}: xex2ool info did not return load_address")

    imports_text = run_xex2ool(xex2ool, "-f", "json", "imports", str(path))
    imports = json.loads(imports_text)
    libraries = imports.get("libraries")
    if not isinstance(libraries, list):
        raise ValueError(f"{path.name}: xex2ool imports JSON has no libraries array")

    with tempfile.TemporaryDirectory(prefix="fh1-xex-audit-") as temp_dir:
        pe_path = Path(temp_dir) / (path.stem + ".pe")
        run_xex2ool(xex2ool, "basefile", str(path), "-o", str(pe_path))
        image = pe_path.read_bytes()

    library_reports = []
    for library in libraries:
        decoded = decode_import_pairs(library, image, load_address)
        library_reports.append({
            "name": library.get("name"),
            "import_id": library.get("import_id"),
            "digest": library.get("digest"),
            "version": library.get("version"),
            "version_min": library.get("version_min"),
            "record_count": len(library.get("records", [])),
            "import_count": sum(1 for entry in decoded if entry["iat_address"] is not None),
            "imports": decoded,
        })

    all_imports = [entry for lib in library_reports for entry in lib["imports"]]
    return {
        "module": path.name,
        "sha256": digest,
        "title_id": (info.get("execution_info") or {}).get("title_id"),
        "media_id": (info.get("execution_info") or {}).get("media_id"),
        "version": (info.get("execution_info") or {}).get("version"),
        "base_version": (info.get("execution_info") or {}).get("base_version"),
        "load_address": f"0x{load_address:08X}",
        "image_size": info.get("image_size"),
        "extracted_image_size": len(image),
        "library_count": len(library_reports),
        "import_count": len(all_imports),
        "all_record_types_valid": all(x["record_types_valid"] for x in all_imports),
        "all_iat_thunk_ordinals_match": all(x["iat_thunk_ordinals_match"] for x in all_imports),
        "libraries": library_reports,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("xex", nargs="+", type=Path,
                        help="XEX modules to audit (e.g. default.xex and facade modules)")
    parser.add_argument("--xex2ool", default="xex2ool",
                        help="xex2ool executable (default: xex2ool on PATH)")
    parser.add_argument("-o", "--output", type=Path,
                        help="write JSON report to this path instead of stdout")
    args = parser.parse_args()

    executable = shutil.which(args.xex2ool)
    if executable is None:
        parser.error(f"cannot find xex2ool executable: {args.xex2ool}")

    report = {
        "format": "fh1-9199-import-audit-v1",
        "method": (
            "xex2ool parses XEX import-library address pairs and extracts the "
            "decrypted PE image. Each descriptor is read big-endian at its "
            "virtual address minus the XEX load address. Descriptor type is "
            "the top byte; ordinal is the low 16 bits."
        ),
        "modules": [inspect_xex(path, executable) for path in args.xex],
        "limitations": [
            "Ordinal extraction is structural; it does not prove an export exists on retail 9199.",
            "Library version metadata is not proof of API presence or absence.",
            "Names must be resolved against an exact-build export inventory.",
            "This tool does not modify XEX files or create a compatibility patch."
        ],
    }
    rendered = json.dumps(report, indent=2) + "\n"
    if args.output:
        args.output.write_text(rendered, encoding="utf-8")
    else:
        print(rendered)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
