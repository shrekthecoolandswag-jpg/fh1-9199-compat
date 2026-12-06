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
import sys
import tempfile
from pathlib import Path
from typing import Any


def run_xex2ool(executable: str, *args: str) -> str:
    print("xex2ool", *args, file=sys.stderr, flush=True)
    completed = subprocess.run(
        [executable, *args],
        check=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        timeout=180,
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


def decode_import_records(
    library: dict[str, Any], image: bytes, load_address: int
) -> list[dict[str, Any]]:
    """Decode the ordered XEX import-record stream.

    Type 0 records create IAT imports. A following type 1 record with the same
    ordinal supplies that import's function thunk. Variable imports may have
    only a type 0 record, so the raw record count need not be even.
    """
    records = library.get("records")
    if not isinstance(records, list):
        raise ValueError(f"{library.get('name', '<unnamed>')}: missing import records")

    decoded: list[dict[str, Any]] = []
    previous_import: dict[str, Any] | None = None

    for record_index, address in enumerate(records):
        if not isinstance(address, int):
            raise ValueError("non-integer address in xex2ool import records")

        word = read_be32(image, address, load_address)
        record_type = (word >> 24) & 0xFF
        ordinal = word & 0xFFFF
        common = {
            "record_index": record_index,
            "ordinal": ordinal,
            "ordinal_hex": f"0x{ordinal:04X}",
            "record_type": record_type,
            "record_address": f"0x{address:08X}",
            "raw_descriptor": f"0x{word:08X}",
        }

        if record_type == 0:
            entry = {
                "index": len(decoded),
                "ordinal": ordinal,
                "ordinal_hex": f"0x{ordinal:04X}",
                "iat_address": f"0x{address:08X}",
                "thunk_address": None,
                "iat_record_type": 0,
                "thunk_record_type": None,
                "iat_thunk_ordinals_match": None,
                "record_types_valid": True,
                "raw_iat_descriptor": f"0x{word:08X}",
                "raw_thunk_descriptor": None,
                "import_kind": "variable_or_unpaired",
            }
            decoded.append(entry)
            previous_import = entry
            continue

        if record_type == 1:
            if previous_import is None or previous_import["thunk_address"] is not None:
                decoded.append({
                    **common,
                    "index": len(decoded),
                    "iat_address": None,
                    "thunk_address": f"0x{address:08X}",
                    "iat_record_type": None,
                    "thunk_record_type": 1,
                    "iat_thunk_ordinals_match": False,
                    "record_types_valid": False,
                    "raw_iat_descriptor": None,
                    "raw_thunk_descriptor": f"0x{word:08X}",
                    "import_kind": "orphan_thunk",
                })
                continue

            previous_import["thunk_address"] = f"0x{address:08X}"
            previous_import["thunk_record_type"] = 1
            previous_import["iat_thunk_ordinals_match"] = (
                previous_import["ordinal"] == ordinal
            )
            previous_import["record_types_valid"] = True
            previous_import["raw_thunk_descriptor"] = f"0x{word:08X}"
            previous_import["import_kind"] = "function"
            previous_import = None
            continue

        decoded.append({
            **common,
            "index": len(decoded),
            "iat_address": None,
            "thunk_address": None,
            "iat_record_type": None,
            "thunk_record_type": None,
            "iat_thunk_ordinals_match": False,
            "record_types_valid": False,
            "raw_iat_descriptor": None,
            "raw_thunk_descriptor": None,
            "import_kind": "unknown_record_type",
        })
        previous_import = None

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
        decoded = decode_import_records(library, image, load_address)
        library_reports.append({
            "name": library.get("name"),
            "import_id": library.get("import_id"),
            "digest": library.get("digest"),
            "version": library.get("version"),
            "version_min": library.get("version_min"),
            "record_count": len(library.get("records", [])),
            "import_count": sum(
                1 for entry in decoded if entry["iat_address"] is not None
            ),
            "all_record_types_valid": all(entry["record_types_valid"] for entry in decoded),
            "all_iat_thunk_ordinals_match": all(
                entry["iat_thunk_ordinals_match"] is not False for entry in decoded
            ),
            "imports": decoded,
        })

    all_imports = [entry for lib in library_reports for entry in lib["imports"]]
    execution_info = info.get("execution_info") or {}
    return {
        "module": path.name,
        "sha256": digest,
        "title_id": execution_info.get("title_id"),
        "media_id": execution_info.get("media_id"),
        "version": execution_info.get("version"),
        "base_version": execution_info.get("base_version"),
        "load_address": f"0x{load_address:08X}",
        "image_size": info.get("image_size"),
        "extracted_image_size": len(image),
        "library_count": len(library_reports),
        "import_count": sum(1 for entry in all_imports if entry["iat_address"] is not None),
        "all_record_types_valid": all(entry["record_types_valid"] for entry in all_imports),
        "all_iat_thunk_ordinals_match": all(
            entry["iat_thunk_ordinals_match"] is not False for entry in all_imports
        ),
        "libraries": library_reports,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "xex", nargs="+", type=Path,
        help="XEX modules to audit (e.g. default.xex and facade modules)",
    )
    parser.add_argument(
        "--xex2ool", default="xex2ool",
        help="xex2ool executable (default: xex2ool on PATH)",
    )
    parser.add_argument(
        "-o", "--output", type=Path,
        help="write JSON report to this path instead of stdout",
    )
    args = parser.parse_args()

    executable = shutil.which(args.xex2ool)
    if executable is None:
        parser.error(f"cannot find xex2ool executable: {args.xex2ool}")

    report = {
        "format": "fh1-9199-import-audit-v1",
        "method": (
            "xex2ool parses the ordered XEX import-record addresses and extracts "
            "the decrypted PE image. Each descriptor is read big-endian at its "
            "virtual address minus the XEX load address. Type 0 records are IAT "
            "imports; a following type 1 record with the same ordinal is the "
            "function thunk. Variable imports may have only type 0. Descriptor "
            "type is the top byte; ordinal is the low 16 bits."
        ),
        "modules": [inspect_xex(path, executable) for path in args.xex],
        "limitations": [
            "Ordinal extraction is structural; it does not prove an export exists on retail 9199.",
            "Library version metadata is not proof of API presence or absence.",
            "Names must be resolved against an exact-build export inventory.",
            "This tool does not modify XEX files or create a compatibility patch.",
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
