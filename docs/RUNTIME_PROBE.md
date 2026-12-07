# Retail 9199 diagnostic probe (host-validated only; not for console use)

## Status and safety boundary

This source has now been changed to use synchronous kernel file I/O rather
than XAM notifications or DbgPrint. It opens
`\\Device\\Mass0\\fh1_9199_probe.log` with `NtCreateFile`, writes CRLF-terminated
records with `NtWriteFile`, and closes the handle with `NtClose`. This is the
native first USB mass-storage device path used by other Xbox 360 plugin source;
it is intended to place the file at the USB root (the user's `Usb:\\` view),
but the exact device-to-drive alias mapping on the user's console has not been
verified. The logger overwrites the existing log each time it opens.

The pinned Xenon Forge SDK declares these kernel interfaces and structures:
- [`NtCreateFile`, `NtWriteFile`](https://github.com/landaire/xenon-forge/blob/baef1fb7b33dfd69787f92d5070c7ad3eb6578d7/src/sdk/include/xbox360/xboxkrnl/io.h)
- [`ANSI_STRING`, `OBJECT_ATTRIBUTES`, `IO_STATUS_BLOCK`](https://github.com/landaire/xenon-forge/blob/baef1fb7b33dfd69787f92d5070c7ad3eb6578d7/src/sdk/include/xbox360/xboxkrnl/ntdef.h)
- [`NtClose`](https://github.com/landaire/xenon-forge/blob/baef1fb7b33dfd69787f92d5070c7ad3eb6578d7/src/sdk/include/xbox360/xboxkrnl/ex.h)

An independent Xbox 360 plugin uses `\\Device\\Mass0\\` as its USB root path:
[rtl_boot.c](https://github.com/JoaoCarlosPereira/xbox360-bluetooth/blob/2438fd9fc3551fc5f174d134e06fda726f23f7fc/src/plugin/rtl_boot.c).
This is source-level precedent, not target-console validation.

The old probe must still not be run on the console. Previous attempts ended
in a DashLaunch fatal/black screen and a console power-off; those attempts must
not be repeated. CI can validate compilation and import parsing only; it
cannot prove that the path resolves on the user's device or that FH1 is
compatible.

## Diagnostic scope

`probe/retail9199_export_probe.c` builds as a standalone Xbox 360 title. It
looks up the loaded `xboxkrnl.exe` and `xam.xex` modules and inspects their
XEX2 export tables without changing them.

For each module it:
- reads the XEX header base from the loaded module entry;
- reads the export-table virtual address from XEX security info;
- validates the export table's signature and declared extent against the
  module image range;
- records the table's first ordinal and slot count;
- distinguishes occupied slots, zero-offset slots, and candidate ordinals
  outside the export-table range;
- cross-checks each occupied candidate against `XexGetProcedureAddress`.

It also checks kernel ordinals `0x00C4` and `0x00C7` as infrastructure
candidates for querying/changing page protection, checks XAM ordinal `0x03EF`
(`RtlSetLastError`) for overlapped-message completion, reports the XAM export
pages' current protection flags, and runs the candidate shim self-tests plus
the synthetic export-slot overlay self-test. All tests operate
on local data; the probe does not patch the live kernel or XAM modules, change
NAND, or modify game files.

Results are written as CRLF-terminated text records to the USB log file. The
probe no longer imports or calls XAM notification or debug-output APIs.

## Critical limitation

The candidate list contains two groups:

1. FH1-related API candidates (facade loading, XAM/Live message calls,
   NUI/speech, audio, and fiber/kernel-stack calls) whose names are documented
   in public FH1 reverse-engineering sources. Their ordinal numbers are
   cross-referenced against public Xenia export-name tables.
2. Broader later-build candidates (NUI UI, biometrics, SHA-2, ETX, XAudio
   ducker, and related families).

Neither group is a verified import list from the user's disc, and the Xenia
ordinal maps are not asserted to be the exact retail-9199 export names. The
probe's table-range/slot data is exact for the loaded modules it reads, but
the candidate API names remain provisional until matched to a correct-build
import manifest and export map. See [FH1 import candidates](FH1_IMPORT_CANDIDATES.md)
and [export-table implementation limits](EXPORT_OVERLAY.md).

## Host build status

The GitHub Actions workflow builds the diagnostic XEX with the USB logger and
runs a parser self-audit on the generated file. This proves only that the
source compiles and its own import records parse. It does not validate that the
USB device path resolves on the target, safe console execution, retail import
resolution, or FH1 compatibility. The artifact is not a user deliverable and
must not be run on the console.

The local import-audit and candidate-header generator remain research tools;
their output is not an instruction to run this diagnostic. The USB logger is
compiled into the title but has not been validated on a physical console.

## Latest host build (USB logger)

- [Successful pinned-toolchain build and import audit](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47733433982)
- Output type: Xbox 360 executable (FX-14641)
- SHA-256: `c66b037b4bd95c76dd139098e123a77b64b43ceda9b7d256f95d3ff68b114c6f`
- The parser validated six imports and explicitly confirmed kernel ordinals
  `0x00CF`, `0x00D2`, and `0x00FF` for `NtClose`, `NtCreateFile`, and
  `NtWriteFile`.

This is a CI build output only. No downloadable artifact is published, and
the USB device path and file-write behavior have not been tested on a console.

## Historical build record

- [Successful GitHub Actions run](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47698952224)
- Artifact ID: `16008486104` (`fh1-9199-compat-pretest`, expires 2027-03-06)
- Probe XEX: 98,304 bytes; SHA-256 `c01319d9a0c1ae761447db4b8aadbd2aece1c6f295c2a6e6821d92521e41d69c`
- Artifact ZIP SHA-256: `12fbe57772ee342a8a39f24610a3db09f3d26086b09a359bf43f2ab93540bcfe`

The artifact contains the probe XEX and the audit JSON for that diagnostic probe title. The audit JSON is a build self-test; it is **not** FH1's import manifest. The committed probe header remains provisional until generated from the three local FH1 modules.

## Console use

Do not run this diagnostic on the console. Prior attempts did not produce a
usable capture, and further console runs are not part of the current validation
plan.

The logger uses `NtCreateFile`/`NtWriteFile`/`NtClose` on the first USB mass-storage device path. It does not use XAM notifications or DbgPrint.

Example output format (illustrative only):

```text
FH1 9199 export probe starting
KRNL b=0x00000000 n=0x00000000 p=0x00000000 z=0x00000000 ...
KRNL miss: 0x.... 0x....
XAM b=0x00000000 n=0x00000000 p=0x00000000 z=0x00000000 ...
XAM miss: 0x.... 0x....
FH1 probe complete; candidate-only results
```

Record the exact kernel/dashboard version with any observed output. Do not
interpret a candidate slot as a confirmed missing FH1 import unless the exact
game module's import manifest requires that ordinal.

## Evidence references

- XEX2 security info and export-table layout:
  https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/kernel/util/xex2_info.h
- XEX export ordinal lookup formula:
  https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/cpu/xex_module.cc
- Public LDR module-entry layout:
  https://github.com/ClementDreptin/XexUtils/blob/main/src/Kernel.h
- Import audit parser and XEX record format:
  https://github.com/landaire/acceleration/blob/main/crates/xex2/src/imports.rs
