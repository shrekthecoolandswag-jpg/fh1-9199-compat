# Legacy retail 9199 export-probe design (not for console use)

## Status and safety boundary

This document describes a legacy diagnostic implementation. Its current C
source reports through XAM notifications and DbgPrint; that is not the
requested USB-file logging design. It is not a user-ready probe and must not
be run on the console. Previous attempts ended in a DashLaunch fatal/black
screen and a console power-off; those attempts must not be repeated.

The requested log destination is Usb:\\fh1_9199_probe.log. No safe, verified
USB file-I/O implementation or target validation exists yet. The probe must
be redesigned around a verified file-I/O contract and host-tested before it
can be considered as a candidate artifact. This documentation does not ask
for a console run.

## Legacy implementation scope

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

Results are displayed through XAM notifications and emitted through
`DbgPrint` for environments that capture kernel debug output.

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

The GitHub Actions workflow builds this legacy diagnostic XEX and runs a
parser self-audit on the generated file. This proves only that the current
source compiles and its own import records parse. It does not validate USB
logging, safe console execution, retail import resolution, or FH1 compatibility.
The artifact is not a user deliverable and must not be run on the console.

The local import-audit and candidate-header generator remain research tools;
their output is not an instruction to run this legacy probe.

## Historical build record

- [Successful GitHub Actions run](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47698952224)
- Artifact ID: `16008486104` (`fh1-9199-compat-pretest`, expires 2027-03-06)
- Probe XEX: 98,304 bytes; SHA-256 `c01319d9a0c1ae761447db4b8aadbd2aece1c6f295c2a6e6821d92521e41d69c`
- Artifact ZIP SHA-256: `12fbe57772ee342a8a39f24610a3db09f3d26086b09a359bf43f2ab93540bcfe`

The artifact contains the probe XEX and the audit JSON for that diagnostic probe title. The audit JSON is a build self-test; it is **not** FH1's import manifest. The committed probe header remains provisional until generated from the three local FH1 modules.

## Console use

Do not run this legacy probe. Prior attempts did not produce a usable capture,
and further console runs are not part of the current validation plan.

The legacy implementation uses XAM notification ordinal 656 (`XNotifyQueueUI`)
and DbgPrint. These output mechanisms do not meet the requested USB-log
requirement.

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
