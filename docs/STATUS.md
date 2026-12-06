# Evidence and status ledger

Last updated: 2026-12-06

## Confirmed source findings

### Retail 9199 loader patch locations

The public XeBuild 9199 assembly source contains the following patch sites:

| Address | Purpose | Proposed replacement |
|---|---|---|
| `0x800785E4` | Media flags check path | Branch over the check |
| `0x800785E8` | XEX minimum-version check | Three PPC NOPs |
| `0x800791C8` | Import-library version mismatch path | `li r3, 0` |

Cross-reference sources:
- https://github.com/cOzInABox/XeBuild/blob/main/patches/9199/patches_kernel_9199.S
- https://github.com/mitchellwaite/xbox360_xebuild_patches/blob/main/src/KHV/9199/inc/khv_9199.S
- https://github.com/dotprofile/zero-fuse-xebuild-patches/blob/main/9199-devgl.asm

These are boot-time kernel patch records in XeBuild's patch workflow, not a ready-made retail plugin. Applying them to a system that already has the same patches is redundant. The media-flags patch is not needed for a launch from the original retail disc.

### Game modules

The documented FH1 executable set includes:
- `default.xex`
- `XMediaFacade_default.xex`
- `SpeechFacade_default.xex`

Title ID: `4D5309C9`.

Public reverse-engineering projects describe NUI/Kinect and voice code paths. That is a warning not to assume all such imports are unused during single-player.

### Import ordinal decoding

The repo now includes `tools/xex_import_audit.py`. It uses `xex2ool` to obtain the ordered XEX import-record addresses and extract the decompressed PE image. It then reads the big-endian import descriptors at the corresponding virtual addresses.

The descriptor interpretation is cross-checked against Xenia's XEX loader source: top byte = record type; low 16 bits = ordinal. Type 0 records create IAT imports; a following type 1 record with the same ordinal supplies a function thunk. Variable imports may have only type 0, so record counts need not be even. CI validates this parser against a generated XEX as well as synthetic variable/function cases.

This tool has synthetic unit tests in CI. It has not yet been run against the exact FH1 disc modules in this environment.

### Export resolution

XEX import binding depends on module export tables and ordinal resolution. A generic later-build ordinal list is not proof of what retail 9199 exports. A runtime query/probe or exact matching 9199 module is needed.

A documented 9199 example: a 9199-target plugin reports that kernel ordinal 745 (`UsbdIsDeviceAuthenticated`) is not publicly exported on 9199; it uses a private 9199 address instead. This illustrates why export presence must be checked per build.

A standalone runtime probe has been built successfully as an Xbox 360 XEX in CI using the pinned Xenon Forge toolchain. Latest successful build: [workflow run 47703564336](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47703564336), commit `2a3c8e1103e26fe98ee758fa55599abf1f6c5de2`. Artifact `fh1-9199-compat-pretest` (ID `16010036742`, expires 2027-03-06) contains the diagnostic probe XEX, resident compatibility system-module XEX, parser audit JSON, and 48-byte loader-patch records. Probe SHA-256: `143d9cd0791502b3040cbc016701aca587c1e66fb2e5864b6bacd50b73585dc1`. The audit JSON describes the diagnostic probe title, not FH1. It reads each loaded module's XEX2 security-info export-table pointer, validates the export-table bounds against the module image, and distinguishes occupied slots from zero slots and ordinals outside the table range. For occupied slots it cross-checks the reconstructed address against `XexGetProcedureAddress`. It reports results through XAM notifications. It separately checks the two
kernel page-protection support candidates (`MmQueryAddressProtect` and
`MmSetAddressProtect`), XAM `RtlSetLastError`, and the current protection flags
on the XAM export-table pages. These are prerequisites for a possible resident
export-overlay installer.
The candidate list is provisional and is not the game's import list. The system-module plugin currently compiles with `FH1_IMPORT_MANIFEST_EXACT=0`, so its worker intentionally exits without patching until an exact import report is generated.

Build and parser evidence:
- Workflow: https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47699612960
- Artifact: `fh1-9199-compat-pretest`, ID `16008427036`; ZIP size 8,641 bytes (probe XEX, JSON audit report, and loader patch records)
- Probe XEX size: 98,304 bytes
- Probe XEX SHA-256: `143d9cd0791502b3040cbc016701aca587c1e66fb2e5864b6bacd50b73585dc1`
- Loader patch fragment SHA-256: `1d18b6bcaba06daaf3f59b13ae6f5ce7ce89f6cf2879b6ac876498a315ebfcdf`
- The parser self-test passed against the generated probe XEX and decoded 4 imports; all record types and IAT/thunk ordinal pairs validated.
- The exact-import/export compatibility planner is implemented and its synthetic tests pass in CI. It consumes a local exact FH1 import report plus captured probe output, then classifies each import and lists supported shim actions; it does not apply patches.
- No physical-console execution has occurred.

## Installer and pre-load plugin hardening (2026-12-06)

The `work/installer-hardening` branch adds dedicated host tests for provisional-manifest rejection, resident external wrapper targets, below-base rejection, duplicate import rejection, empty-slot planning, successful slot replacement, protection restoration, invalid patch-kind rejection, tampered-plan rejection, and the pre-import orchestration API. The installer preflights the entire plan before changing page protections and reports rollback failures explicitly. Latest static checks passed: [run 47704090238](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47704090238). The latest Xbox 360 build passed: [run 47704090200](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47704090200). It builds both the diagnostic probe and `fh1_9199_compat_plugin.xex` as a system module at `0x91c00000`; plugin SHA-256 `ff08db68caf1e70572bd417c9d52fac5676125d6473b1d90624ca7089ca1d773`. Artifact `fh1-9199-compat-pretest`, ID `16010651178`, contains both XEX files, the probe and plugin import-audit JSON reports, and loader patch records. CI validates the plugin's import records and confirms its load address is `0x91C00000`.

A resident system-module entrypoint now exists in `plugin/fh1_compat_plugin.c`. Its DllMain starts a system worker; the worker locates kernel/XAM, validates their export tables, resolves page-protection support, collects wrapper targets, and calls `FH1InstallBeforeImportResolution`. The plugin is deliberately disarmed while the committed import manifest is provisional. The required boot-time loading and console timing proof remain outstanding. See [PRELOAD_INTEGRATION.md](PRELOAD_INTEGRATION.md). No exact FH1 import manifest or physical-console export capture is available yet.

## Candidate shim implementation

The repository includes candidate shims for the source-verified FH1 paths:
- `XamNuiGetDeviceStatus`: zero the 24-byte status structure and return
  `0xC0050006` (no Kinect);
- `XamXStudioRequest`: leave the output untouched and preserve the request value
  in the return register;
- XAM app `0xFE`, message `0x2B003`: return success through
  `XMsgSystemProcessCall`, `XMsgInProcessCall`, and immediate overlapped
  `XMsgStartIORequest[Ex]`, while forwarding unrelated messages.

The voice stubs now match the public Xenia contracts: `XamVoiceIsActiveProcess`
returns 0, `XamVoiceCreate` clears its output and returns access denied, and
`XamVoiceClose` / `XamVoiceHeadsetPresent` return 0. `XamVoiceSubmitPacket` and
`XamVoiceGetMicArrayStatus` remain probe-only because their no-device contracts
are not established. Host unit tests pass in CI, and the Xbox 360 probe includes
an in-title self-test of the implemented helpers. The helpers are not yet
installed into the 9199 XAM export table.

## Version-spoof decision

The project will not globally report 17559 on a real 9199 kernel. A reported version does not add exports, and public 9199-target plugin code demonstrates that plugins may select different hard-coded addresses for 9199 versus 17559. The chosen design preserves the actual kernel version and targets the XEX loader gates plus only verified missing APIs. See [COMPATIBILITY_ARCHITECTURE.md](COMPATIBILITY_ARCHITECTURE.md).

## Unverified / open questions

- Exact import ordinals for all three XEX files from the user's disc revision.
- Physical-console execution of the runtime probe to capture the actual 9199
  `xboxkrnl.exe` and `xam.xex` export ranges, occupied slots, and empty slots.
- A verified resident plugin/launcher entrypoint that locates XAM, supplies the export-table and protection callbacks, and invokes the installer before FH1's imports are bound. The library-level plan/apply helpers exist, but no such launcher/plugin integration is implemented.
- Signatures and semantic contracts for each missing API.
- Runtime behaviour of any proposed shim.
- Cold launch, gameplay, save/load, audio, input, and dashboard-return behaviour.

## Important non-conclusions

- Bypassing XEX version checks does not implement newer APIs.
- A successful compilation does not establish compatibility.
- The 17489 XDK recovery and 17559 version spoof are not substitutes for a retail 9199 export inventory.
- Kinect dashboard chronology is useful context, not proof that each individual XAM ordinal is absent.
- The runtime probe's candidate ordinals are not confirmed FH1 imports.
