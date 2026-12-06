# Retail 9199 runtime export probe

## Purpose

`probe/retail9199_export_probe.c` builds as a standalone Xbox 360 title. It looks up the loaded `xboxkrnl.exe` and `xam.xex` modules and asks `XexGetProcedureAddress` whether a curated list of candidate ordinals resolves on the running console.

It reports:
- number of candidates found per module;
- missing candidate ordinals, grouped into short on-screen notifications;
- a final completion notification.

It also emits `DbgPrint` lines for environments that capture kernel debug output.

## Critical limitation

The candidate list now contains two groups:

1. FH1-related API candidates (facade loading, XAM/Live message calls, NUI/speech, audio, and fiber/kernel-stack calls) whose names are documented in public FH1 reverse-engineering sources. Their ordinal numbers are cross-referenced against public Xenia export-name tables.
2. Broader later-build candidates (NUI UI, biometrics, SHA-2, ETX, XAudio ducker, and related families).

Neither group is a verified import list from the user's disc, and the Xenia ordinal maps are not asserted to be the exact retail-9199 export tables. The probe reports whether those *candidate ordinal slots* resolve on the running console; a resolved slot is not proof that 9199 exports the same named API. See [FH1 import candidates](FH1_IMPORT_CANDIDATES.md) for provenance and the disc-revision caveat.

Once a local `xex_import_audit.py` report exists, the probe's candidate arrays should be replaced or extended with the exact imported ordinals from the three FH1 modules.

## Build

GitHub Actions workflow: [Build retail 9199 export probe](../.github/workflows/build-probe.yml).

The workflow uses the pinned Xenon Forge Xbox 360 toolchain and emits `fh1_9199_export_probe.xex`.

Latest successful pretest bundle:
- Workflow run: https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47695516798
- Artifact: [download pretest bundle](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47695516798/artifacts/16006668681) (`fh1-9199-compat-pretest`, 5,070-byte ZIP)
- Artifact ID: `16006856490`
- Probe XEX SHA-256: `2a35911bc6b0329eca142996363be81541e0d2a93fbcd8220b01bac671fbc2d5`
- Loader patch-table fragment SHA-256: `1d18b6bcaba06daaf3f59b13ae6f5ce7ce89f6cf2879b6ac876498a315ebfcdf`
- Parser self-test: passed against the generated probe XEX; decoded 4 imports and validated the ordered record types/ordinals.

This confirms the probe source compiles and packages as an Xbox 360 XEX, the audit parser decodes a real generated XEX, and the loader-record generator emits the expected 48-byte patch-table fragment. It is not evidence that the probe runs correctly on a physical console or that FH1 imports are compatible.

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
- The public XEX parser exposes the ordered import-record address list; type-0 variable records may not have a type-1 thunk partner.
  https://github.com/landaire/acceleration/blob/main/crates/xex2/src/imports.rs
- The probe uses the documented XAM notification export ordinal 656 as found in public Xbox 360 export maps and existing 9199 plugin code. It is only an output channel; it is not part of FH1's import requirements.
