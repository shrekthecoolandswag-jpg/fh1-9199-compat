#!/usr/bin/env python3
"""Compare a local FH1 import audit with captured retail-9199 probe output.

This is a preflight planner only. It never writes console memory, XEX files,
NAND, or a patch binary.
"""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path
from typing import Any

from generate_probe_imports import collect_imports

SUMMARY_RE = re.compile(
    r"^(KRNL(?: support)?|XAM(?: support)?) "
    r"b=(0x[0-9A-Fa-f]+) n=(0x[0-9A-Fa-f]+) q=(0x[0-9A-Fa-f]+) "
    r"p=(0x[0-9A-Fa-f]+) z=(0x[0-9A-Fa-f]+) "
    r"range=(0x[0-9A-Fa-f]+) mismatch=(0x[0-9A-Fa-f]+)$"
)
MISSING_RE = re.compile(r"^(KRNL(?: support)?|XAM(?: support)?) miss:\s*(.*)$")
PROTECT_RE = re.compile(r"^XAM prot=(0x[0-9A-Fa-f]+)(?:/(0x[0-9A-Fa-f]+))?$")

# No 9199 shim has a verified historical identity, signature, and behavior.
# Keep these registries empty until each candidate is independently proven.
SUPPORTED_XAM_SHIMS: dict[int, str] = {}
WRITABLE_PAGE_PROTECTIONS = {0x04, 0x08, 0x40, 0x80}

# Forwarding wrappers are disabled until 9199 export identities and ABI
# contracts are verified from the target kernel/XAM build.
XMSG_WRAPPERS: dict[int, str] = {}


def parse_probe_output(text: str) -> dict[str, Any]:
    summaries: dict[str, dict[str, int]] = {}
    missing: dict[str, set[int]] = {}
    protection: list[int] = []

    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line:
            continue
        if line.startswith("FH1 manifest: exact local XEX audit"):
            continue
        match = SUMMARY_RE.match(line)
        if match:
            label = match.group(1)
            summaries[label] = {
                "base": int(match.group(2), 16),
                "count": int(match.group(3), 16),
                "requested": int(match.group(4), 16),
                "present": int(match.group(5), 16),
                "empty": int(match.group(6), 16),
                "out_of_range": int(match.group(7), 16),
                "resolver_mismatch": int(match.group(8), 16),
            }
            continue
        match = MISSING_RE.match(line)
        if match:
            label = match.group(1)
            values = {
                int(token, 16)
                for token in re.findall(r"0x[0-9A-Fa-f]{4}", match.group(2))
            }
            missing.setdefault(label, set()).update(values)
            continue
        match = PROTECT_RE.match(line)
        if match:
            protection = [int(value, 16) for value in match.groups() if value]
    return {
        "exact_manifest": "FH1 manifest: exact local XEX audit" in text,
        "complete": "FH1 probe complete; exact imports" in text,
        "shim_selftest_pass": "FH1 shim self-test: PASS" in text,
        "overlay_selftest_pass": "Export overlay self-test: PASS" in text,
        "summaries": summaries,
        "missing": {key: sorted(values) for key, values in missing.items()},
        "xam_page_protection": protection,
    }


def classify_ordinal(
    family: str, ordinal: int, probe: dict[str, Any]
) -> tuple[str, str | None]:
    label = "KRNL" if family == "kernel" else "XAM"
    summary = probe["summaries"].get(label)
    if not summary:
        return "unknown", None
    base = summary["base"]
    end = base + summary["count"]
    if ordinal < base or ordinal >= end:
        return "out_of_range", None
    if ordinal in set(probe["missing"].get(label, [])):
        return "empty_slot", None
    if summary["resolver_mismatch"]:
        return "resolver_mismatch", None

    if family == "xam" and ordinal in XMSG_WRAPPERS:
        return "present_wrap", XMSG_WRAPPERS[ordinal]
    if family == "xam" and ordinal in SUPPORTED_XAM_SHIMS:
        return "present", SUPPORTED_XAM_SHIMS[ordinal]
    return "slot_present_identity_unverified", None


def build_plan(report: dict[str, Any], probe_text: str) -> dict[str, Any]:
    kernel, xam, modules = collect_imports(report)
    probe = parse_probe_output(probe_text)
    if not probe["exact_manifest"] or not probe["complete"]:
        raise ValueError(
            "probe output must identify an exact FH1 import manifest and a completed run"
        )

    if "KRNL" not in probe["summaries"] or "XAM" not in probe["summaries"]:
        raise ValueError("probe output is missing the KRNL or XAM summary")
    if probe["summaries"]["KRNL"]["requested"] != len(kernel):
        raise ValueError("KRNL probe output does not cover the exact import manifest")
    if probe["summaries"]["XAM"]["requested"] != len(xam):
        raise ValueError("XAM probe output does not cover the exact import manifest")
    for label in ("KRNL", "XAM"):
        summary = probe["summaries"][label]
        reported_missing = len(probe["missing"].get(label, []))
        expected_missing = summary["empty"] + summary["out_of_range"]
        if reported_missing != expected_missing:
            raise ValueError(f"{label} missing-ordinal output is incomplete")

    imports: list[dict[str, Any]] = []
    uncovered: list[dict[str, Any]] = []
    shim_actions: list[dict[str, Any]] = []
    for family, ordinals in (("kernel", kernel), ("xam", xam)):
        for ordinal in ordinals:
            status, name = classify_ordinal(family, ordinal, probe)
            item = {
                "library": "xboxkrnl.exe" if family == "kernel" else "xam.xex",
                "ordinal": ordinal,
                "ordinal_hex": f"0x{ordinal:04X}",
                "status": status,
                "api_candidate": name,
            }
            imports.append(item)

            if status == "empty_slot" and family == "xam" and ordinal in SUPPORTED_XAM_SHIMS:
                shim_actions.append({
                    **item,
                    "action": "fill_empty_export_slot",
                    "shim": SUPPORTED_XAM_SHIMS[ordinal],
                })
            elif status == "present_wrap":
                shim_actions.append({
                    **item,
                    "action": "replace_export_with_forwarding_wrapper",
                    "shim": name,
                })
            elif status in ("empty_slot", "out_of_range", "resolver_mismatch", "unknown", "slot_present_identity_unverified"):
                uncovered.append(item)

    kernel_support = probe["summaries"].get("KRNL support", {})
    xam_support = probe["summaries"].get("XAM support", {})
    kernel_support_missing = set(probe["missing"].get("KRNL support", []))
    xam_support_missing = set(probe["missing"].get("XAM support", []))
    memory_protection_ready = (
        kernel_support.get("count", 0) > 0
        and kernel_support.get("resolver_mismatch", 0) == 0
        and 0x00C4 not in kernel_support_missing
        and 0x00C7 not in kernel_support_missing
        and kernel_support.get("present", 0) == 2
        and bool(probe["xam_page_protection"])
        and all(value in WRITABLE_PAGE_PROTECTIONS
                for value in probe["xam_page_protection"])
    )
    overlapped_ready = (
        xam_support.get("count", 0) > 0
        and xam_support.get("resolver_mismatch", 0) == 0
        and 0x01F5 not in xam_support_missing
        and 0x03EF not in xam_support_missing
        and xam_support.get("present", 0) == 2
    )

    no_mismatches = all(
        summary["resolver_mismatch"] == 0
        for summary in probe["summaries"].values()
    )
    covered = not uncovered and no_mismatches
    ready = (
        covered
        and memory_protection_ready
        and overlapped_ready
        and probe["shim_selftest_pass"]
        and probe["overlay_selftest_pass"]
    )

    if uncovered:
        recommendation = (
            "Do not build an enabled installer yet: at least one imported ordinal "
            "is empty, outside the table range, or unresolved without a verified shim."
        )
    elif not memory_protection_ready or not overlapped_ready:
        recommendation = (
            "No compatibility installer can be enabled: slot presence does not verify "
            "historical export identity, function signature, or behavior."
        )
    else:
        recommendation = (
            "The import/export preflight is covered by existing exports and the "
            "documented shim set. This is not proof of title launch or gameplay."
        )

    return {
        "format": "fh1-9199-compat-plan-v1",
        "source_modules": modules,
        "exact_manifest": probe["exact_manifest"],
        "probe_complete": probe["complete"],
        "all_imports_resolved_and_verified": covered,
        "installer_prerequisites_ready": memory_protection_ready and overlapped_ready,
        "ready_for_enabled_installer_build": ready,
        "shim_actions": shim_actions,
        "uncovered_imports": uncovered,
        "imports": imports,
        "probe": probe,
        "recommendation": recommendation,
        "limitations": [
            "Candidate API names still depend on the public ordinal map; the probe verifies slots, not retail-9199 export names.",
            "A covered import table does not prove correct API semantics or successful FH1 gameplay.",
            "No live module was patched by this planner.",
        ],
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("import_report", type=Path, help="local FH1 XEX import-audit JSON")
    parser.add_argument("probe_output", type=Path, help="captured text from the runtime probe notifications/debug output")
    parser.add_argument("-o", "--output", type=Path, help="write JSON plan to this path")
    args = parser.parse_args()

    report = json.loads(args.import_report.read_text(encoding="utf-8"))
    plan = build_plan(report, args.probe_output.read_text(encoding="utf-8"))
    rendered = json.dumps(plan, indent=2) + "\n"
    if args.output:
        args.output.parent.mkdir(paristents=True, exist_ok=True)
        args.output.write_text(rendered, encoding="utf-8")
    else:
        print(rendered, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
