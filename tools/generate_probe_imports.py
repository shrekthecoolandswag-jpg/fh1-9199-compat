#!/usr/bin/env python3
"""Generate probe ordinal arrays from a local FH1 XEX import-audit JSON report.

The report is produced by tools/xex_import_audit.py. Game XEX files remain local;
this tool reads only the JSON report and writes a small C header.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
from typing import Any

FH1_TITLE_ID = 0x4D5309C9
REQUIRED_MODULES = {
    "default.xex", "xmediafacade_default.xex", "speechfacade_default.xex",
}

SUPPORTED_LIBRARIES = {
    "xboxkrnl.exe": "kernel", "xboxkrnl": "kernel",
    "xam.xex": "xam", "xam": "xam",
}


def collect_imports(report: dict[str, Any]) -> tuple[list[int], list[int], list[str]]:
    if report.get("format") != "fh1-9199-import-audit-v1":
        raise ValueError("unsupported import-audit report format")
    modules = report.get("modules")
    if not isinstance(modules, list) or not modules:
        raise ValueError("report has no modules")

    collected: dict[str, list[int]] = {"kernel": [], "xam": []}
    seen: dict[str, set[int]] = {"kernel": set(), "xam": set()}
    source_modules: list[str] = []
    seen_modules: set[str] = set()

    for module in modules:
        if not isinstance(module, dict):
            raise ValueError("module entry is not an object")
        module_name = module.get("module")
        if not isinstance(module_name, str) or not module_name:
            raise ValueError("module entry has no module name")
        source_modules.append(module_name)
        module_key = Path(module_name.replace(chr(92), "/")).name.casefold()
        if module_key in seen_modules:
            raise ValueError(f"duplicate FH1 module: {module_name}")
        seen_modules.add(module_key)
        title_id = module.get("title_id")
        if module_key == "default.xex" and title_id != FH1_TITLE_ID:
            raise ValueError(
                f"{module_name}: expected FH1 title ID 0x{FH1_TITLE_ID:08X}, "
                f"got {title_id!r}"
            )
        if module_key != "default.xex" and title_id not in (None, 0, FH1_TITLE_ID):
            raise ValueError(
                f"{module_name}: unexpected facade title ID {title_id!r}"
            )

        libraries = module.get("libraries")
        if not isinstance(libraries, list):
            raise ValueError(f"{module_name}: missing libraries array")

        for library in libraries:
            if not isinstance(library, dict):
                raise ValueError(f"{module_name}: invalid library entry")
            name = library.get("name")
            if not isinstance(name, str):
                raise ValueError(f"{module_name}: library has no name")
            normalized = name.strip().lower()
            if normalized not in SUPPORTED_LIBRARIES:
                raise ValueError(
                    f"{module_name}: unsupported import library {name!r}; "
                    "do not silently omit imports"
                )
            if library.get("all_record_types_valid") is not True:
                raise ValueError(f"{module_name}/{name}: invalid import record types")
            if library.get("all_iat_thunk_ordinals_match") is not True:
                raise ValueError(f"{module_name}/{name}: IAT/thunk ordinal mismatch")

            family = SUPPORTED_LIBRARIES[normalized]
            imports = library.get("imports")
            if not isinstance(imports, list):
                raise ValueError(f"{module_name}/{name}: missing imports array")
            for entry in imports:
                if not isinstance(entry, dict):
                    raise ValueError(f"{module_name}/{name}: invalid import entry")
                if entry.get("iat_address") is None:
                    # An orphan thunk or malformed record is not a real IAT entry.
                    raise ValueError(f"{module_name}/{name}: import entry has no IAT")
                ordinal = entry.get("ordinal")
                if not isinstance(ordinal, int) or not 0 <= ordinal <= 0xFFFF:
                    raise ValueError(f"{module_name}/{name}: invalid ordinal {ordinal!r}")
                if ordinal not in seen[family]:
                    seen[family].add(ordinal)
                    collected[family].append(ordinal)

    present_modules = {Path(name.replace(chr(92), "/")).name.casefold() for name in source_modules}
    missing_modules = REQUIRED_MODULES.difference(present_modules)
    if missing_modules:
        raise ValueError(
            "incomplete FH1 module set; missing: " + ", ".join(sorted(missing_modules))
        )

    return collected["kernel"], collected["xam"], source_modules


def render_header(kernel: list[int], xam: list[int], source_modules: list[str]) -> str:
    def render_array(name: str, values: list[int]) -> str:
        # C forbids zero-length arrays; a sentinel is present when count is zero.
        rendered = values or [0]
        lines = []
        for start in range(0, len(rendered), 8):
            lines.append("    " + ", ".join(f"0x{v:04X}" for v in rendered[start:start + 8]) + ",")
        return (
            f"static const uint16_t {name}[] = {{\n"
            + "\n".join(lines)
            + "\n};\n"
            + f"#define {name.upper()}_COUNT {len(values)}"
        )

    safe_modules = [Path(name.replace(chr(92), "/")).name.replace("*/", "* /").replace("\n", " ") for name in source_modules]
    module_comment = ", ".join(safe_modules)
    return (
        "/* Generated from a local FH1 XEX import-audit report.\n"
        f" * Source modules: {module_comment}\n"
        " * The ordinal list is exact for those audited files; it is not an\n"
        " * export-name map for retail 9199. Keep the XEX files local.\n"
        " */\n"
        "#ifndef FH1_IMPORT_CANDIDATES_H\n"
        "#define FH1_IMPORT_CANDIDATES_H\n\n"
        "#include <stdint.h>\n\n"
        "#define FH1_IMPORT_MANIFEST_EXACT 1\n\n"
        + render_array("fh1_kernel_candidates", kernel)
        + "\n\n"
        + render_array("fh1_xam_candidates", xam)
        + "\n\n#endif\n"
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", type=Path, help="local JSON report from xex_import_audit.py")
    parser.add_argument("-o", "--output", type=Path, required=True, help="generated C header path")
    args = parser.parse_args()

    report = json.loads(args.report.read_text(encoding="utf-8"))
    kernel, xam, modules = collect_imports(report)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(render_header(kernel, xam, modules), encoding="utf-8")
    print(
        f"Wrote {args.output}: {len(kernel)} unique xboxkrnl imports, "
        f"{len(xam)} unique XAM imports from {len(modules)} modules"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
