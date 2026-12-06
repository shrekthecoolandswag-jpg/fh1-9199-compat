# Retail 9199 runtime export probe

## Purpose

`probe/retail9199_export_probe.c` builds as a standalone Xbox 360 title. It looks up the loaded `xboxkrnl.exe` and `xam.xex` modules and asks `XexGetProcedureAddress` whether a curated list of candidate ordinals resolves on the running console.

It reports:
- number of candidates found per module;
- missing candidate ordinals, grouped into short on-screen notifications;
- a final completion notification.

It also emits `DbgPrint` lines for environments that capture kernel debug output.

## Critical limitation

The candidate list is a set of later-build ordinal examples found during public-source research. It is **not** a verified import list from the Forza Horizon disc. The probe is intended to establish what the console's loaded 9199 modules expose for those candidates, not to decide FH1 compatibility by itself.

Once a local `xex_import_audit.py` report exists, the probe's candidate arrays should be replaced or extended with the exact imported ordinals from the three FH1 modules.

## Build

GitHub Actions workflow: [Build retail 9199 export probe](../.github/workflows/build-probe.yml).

The workflow uses the OpenXeChain Xbox 360 toolchain and emits:
`fh1_9199_export_probe.xex`

## Run and interpret

Launch the generated XEX as a normal title on the retail 9199 console. It does not write NAND, patch kernel memory, modify game files, or change system modules.

Notifications use XAM ordinal 656 (`XNotifyQueueUI`). If that resolver lookup fails, the title exits with a debug message instead of presenting the report.

Example output format:

```text
FH1 9199 export probe starting
KRNL pres 10/22 miss: 0x030D 0x0310 ...
XAM miss: 0x046B 0x0470 ...
FH1 probe complete; candidate-only results
```

The example is illustrative, not a result from a real console. Record the exact kernel/dashboard version with any observed output.

## Evidence references

- Xenia's XEX loader documents the import descriptor layout: the first big-endian word at each import record contains a record type in the top byte and ordinal in the low 16 bits.
  https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/cpu/xex_module.cc
- The public XEX parser exposes the paired IAT/thunk record addresses.
  https://github.com/landaire/acceleration/blob/main/crates/xex2/src/imports.rs
- The probe uses the documented XAM notification export ordinal 656 as found in public Xbox 360 export maps and existing 9199 plugin code. It is only an output channel; it is not part of FH1's import requirements.
