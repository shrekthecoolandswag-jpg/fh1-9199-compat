import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from plan_compatibility import build_plan

TITLE_ID = 0x4D5309C9


def library(name, ordinals):
    return {
        "name": name,
        "all_record_types_valid": True,
        "all_iat_thunk_ordinals_match": True,
        "imports": [
            {"ordinal": value, "iat_address": f"0x820010{index:02X}"}
            for index, value in enumerate(ordinals)
        ],
    }


def import_report(kernel=(0x100,), xam=(0x885, 0x01F4, 0x01F5, 0x01F6, 0x01F7, 0x01FC)):
    return {
        "format": "fh1-9199-import-audit-v1",
        "modules": [
            {"module": "default.xex", "title_id": TITLE_ID, "libraries": [
                library("xboxkrnl.exe", list(kernel)),
                library("xam.xex", list(xam)),
            ]},
            {"module": "XMediaFacade_default.xex", "title_id": None, "libraries": []},
            {"module": "SpeechFacade_default.xex", "title_id": 0, "libraries": []},
        ],
    }


def probe_output(kernel_summary=None, xam_summary=None, kernel_support=None,
                 xam_support=None, missing_lines="", protection="0x00000004/0x00000004",
                 complete=True, exact=True, shim_pass=True, overlay_pass=True):
    kernel_summary = kernel_summary or (
        "KRNL b=0x00000000 n=0x00000200 q=0x00000001 p=0x00000001 z=0x00000000 "
        "range=0x00000000 mismatch=0x00000000"
    )
    xam_summary = xam_summary or (
        "XAM b=0x00000000 n=0x00000900 q=0x00000006 p=0x00000006 z=0x00000000 "
        "range=0x00000000 mismatch=0x00000000"
    )
    kernel_support = kernel_support or (
        "KRNL support b=0x00000000 n=0x00000100 q=0x00000002 p=0x00000002 z=0x00000000 "
        "range=0x00000000 mismatch=0x00000000"
    )
    xam_support = xam_support or (
        "XAM support b=0x00000000 n=0x00001000 q=0x00000002 p=0x00000002 z=0x00000000 "
        "range=0x00000000 mismatch=0x00000000"
    )
    lines = [
        "FH1 manifest: exact local XEX audit" if exact else "FH1 manifest: provisional candidates",
        "FH1 shim self-test: PASS" if shim_pass else "FH1 shim self-test: FAIL",
        "Export overlay self-test: PASS" if overlay_pass else "Export overlay self-test: FAIL",
        kernel_summary,
        xam_summary,
        kernel_support,
        xam_support,
        f"XAM prot={protection}",
    ]
    if missing_lines:
        lines.extend(missing_lines.splitlines())
    if complete:
        lines.append("FH1 probe complete; exact imports" if exact else "FH1 probe complete; candidate-only results")
    return "\n".join(lines)


class CompatibilityPlannerTests(unittest.TestCase):
    def test_complete_present_imports_are_preflight_covered(self):
        plan = build_plan(import_report(), probe_output())
        self.assertTrue(plan["all_import_slots_present_or_shimmable"])
        self.assertTrue(plan["installer_prerequisites_ready"])
        self.assertTrue(plan["ready_for_enabled_installer_build"])
        self.assertEqual(len(plan["uncovered_imports"]), 0)
        self.assertEqual(
            {item["shim"] for item in plan["shim_actions"]},
            {"XMsgInProcessCall", "XMsgSystemProcessCall",
             "XMsgStartIORequest", "XMsgStartIORequestEx"},
        )

    def test_empty_nui_slot_is_classified_as_supported_shim(self):
        output = probe_output(
            xam_summary=(
                "XAM b=0x00000000 n=0x00000900 q=0x00000006 p=0x00000005 z=0x00000001 "
                "range=0x00000000 mismatch=0x00000000"
            ),
            missing_lines="XAM miss: 0x0885",
        )
        plan = build_plan(import_report(), output)
        self.assertTrue(plan["all_import_slots_present_or_shimmable"])
        self.assertIn(
            "XamNuiGetDeviceStatus",
            {item["shim"] for item in plan["shim_actions"]},
        )

    def test_out_of_range_import_is_not_claimed_as_shimmable(self):
        report = import_report(kernel=(0x1000,), xam=(0x01F4,))
        output = probe_output(
            kernel_summary=(
                "KRNL b=0x00000100 n=0x00000010 q=0x00000001 p=0x00000000 z=0x00000000 "
                "range=0x00000001 mismatch=0x00000000"
            ),
            xam_summary=(
                "XAM b=0x00000000 n=0x00000900 q=0x00000001 p=0x00000001 z=0x00000000 "
                "range=0x00000000 mismatch=0x00000000"
            ),
            missing_lines="KRNL miss: 0x1000",
        )
        plan = build_plan(report, output)
        self.assertFalse(plan["all_import_slots_present_or_shimmable"])
        self.assertEqual(plan["uncovered_imports"][0]["status"], "out_of_range")

    def test_unimplemented_missing_voice_api_is_uncovered(self):
        report = import_report(kernel=(), xam=(0x030E,))
        output = probe_output(
            kernel_summary=(
                "KRNL b=0x00000000 n=0x00000200 q=0x00000000 p=0x00000000 z=0x00000000 "
                "range=0x00000000 mismatch=0x00000000"
            ),
            xam_summary=(
                "XAM b=0x00000000 n=0x00000900 q=0x00000001 p=0x00000000 z=0x00000001 "
                "range=0x00000000 mismatch=0x00000000"
            ),
            missing_lines="XAM miss: 0x030E",
        )
        plan = build_plan(report, output)
        self.assertFalse(plan["all_import_slots_present_or_shimmable"])
        self.assertEqual(plan["uncovered_imports"][0]["ordinal"], 0x030E)

    def test_refuses_provisional_or_incomplete_probe_output(self):
        with self.assertRaisesRegex(ValueError, "exact FH1 import manifest"):
            build_plan(import_report(), probe_output(exact=False))
        with self.assertRaisesRegex(ValueError, "exact FH1 import manifest"):
            build_plan(import_report(), probe_output(complete=False))


    def test_rejects_truncated_missing_ordinal_notifications(self):
        output = probe_output(
            xam_summary=(
                "XAM b=0x00000000 n=0x00000900 q=0x00000006 p=0x00000005 z=0x00000001 "
                "range=0x00000000 mismatch=0x00000000"
            ),
        )
        with self.assertRaisesRegex(ValueError, "missing-ordinal output is incomplete"):
            build_plan(import_report(), output)

    def test_rejects_probe_that_checked_fewer_ordinals_than_manifest(self):
        output = probe_output(
            xam_summary=(
                "XAM b=0x00000000 n=0x00000900 q=0x00000005 p=0x00000005 z=0x00000000 "
                "range=0x00000000 mismatch=0x00000000"
            ),
        )
        with self.assertRaisesRegex(ValueError, "does not cover the exact import manifest"):
            build_plan(import_report(), output)

    def test_resolver_mismatch_blocks_installer_readiness(self):
        output = probe_output(
            xam_summary=(
                "XAM b=0x00000000 n=0x00000900 q=0x00000006 p=0x00000006 z=0x00000000 "
                "range=0x00000000 mismatch=0x00000001"
            )
        )
        plan = build_plan(import_report(), output)
        self.assertFalse(plan["all_import_slots_present_or_shimmable"])
        self.assertFalse(plan["ready_for_enabled_installer_build"])


    def test_read_only_xam_pages_block_installer_readiness(self):
        output = probe_output(protection="0x00000002/0x00000002")
        plan = build_plan(import_report(), output)
        self.assertTrue(plan["all_import_slots_present_or_shimmable"])
        self.assertFalse(plan["installer_prerequisites_ready"])
        self.assertFalse(plan["ready_for_enabled_installer_build"])

    def test_execute_readwrite_xam_pages_allow_protection_preflight(self):
        output = probe_output(protection="0x00000040/0x00000040")
        plan = build_plan(import_report(), output)
        self.assertTrue(plan["installer_prerequisites_ready"])

    def test_missing_page_protection_support_blocks_installer(self):
        output = probe_output(
            kernel_support=(
                "KRNL support b=0x00000000 n=0x00000100 q=0x00000002 p=0x00000001 z=0x00000001 "
                "range=0x00000000 mismatch=0x00000000"
            ),
            missing_lines="KRNL support miss: 0x00C7",
        )
        plan = build_plan(import_report(), output)
        self.assertTrue(plan["all_import_slots_present_or_shimmable"])
        self.assertFalse(plan["installer_prerequisites_ready"])
        self.assertFalse(plan["ready_for_enabled_installer_build"])


if __name__ == "__main__":
    unittest.main()
