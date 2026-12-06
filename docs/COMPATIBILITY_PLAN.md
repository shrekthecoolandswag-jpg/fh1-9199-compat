# Compatibility preflight planner

```sh
python3 tools/plan_compatibility.py fh1-imports.json probe-output.txt \
  --output compat-plan.json
```

The planner combines:
- an exact local import audit for all three FH1 modules;
- a completed runtime probe output captured from the target retail-9199 console;
- the repository's documented shim set;
- the probe's kernel/XAM page-protection and overlapped-completion support checks.

It checks that the probe's requested-ordinal count matches the exact manifest
for both libraries and that every reported empty/out-of-range ordinal appears
in the captured output. This catches truncated notification logs instead of
silently treating an unreported missing slot as present. It then classifies
each imported ordinal as present, an empty in-range slot, outside the
export-table range, unresolved by the system resolver, or unknown. Empty
slots are considered coverable only when a source-backed shim exists. XMsg
exports are marked for forwarding-wrapper interception when already present.
Missing XMsg exports are not treated as covered because the wrapper cannot
forward unrelated app messages without the original implementation.

```compat-plan.json``` reports:
- `all_import_slots_present_or_shimmable`: whether every import has an existing
  export or a supported in-range shim candidate;
- `installer_prerequisites_ready`: whether page-protection APIs, current XAM
  page-protection information, XMsg completion, and last-error support exist;
- `ready_for_enabled_installer_build`: both conditions plus successful local
  shim and overlay self-tests;
- exact per-ordinal actions and uncovered imports.

This is deliberately a preflight decision, not a claim that FH1 launches. The
planner never patches live memory or modifies XEX/NAND files. It also cannot
prove that a later-build public ordinal/name mapping is identical to retail
9199; the console probe verifies slot occupancy and resolver consistency, not
export names or function semantics.
