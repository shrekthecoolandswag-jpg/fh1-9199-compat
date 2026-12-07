# Forza Horizon — Xbox 360 retail kernel 9199 compatibility

An independent research and build project investigating whether **Forza Horizon (title ID 4D5309C9)** can run on an Xbox 360 retail system using kernel 2.0.9199.0.

This repository is intentionally separate from the `xa-9199` wireless-adapter driver. It has its own source, build workflows, versioning, and artifacts.

## Current status

**Research prototype — not a working compatibility patch.**

### Established

- The three supplied FH1 modules have a structurally validated import audit: 421 records, comprising 239 unique kernel ordinals and 182 unique XAM ordinals.
- Reconstructed 9199 kernel and XAM export inventories have been compared against those imports. Slot occupancy does not establish export identity or ABI.
- Public Forza reverse-engineering work documents NUI/Kinect, speech, XAM messaging, audio, and facade-loading paths. Their exact retail-9199 requirements remain unverified.
- Candidate shim helpers and export-table utilities have host-side tests, but no shim is approved for retail 9199.
- The exact-import planner is fail-closed and approves no actions without independent identity and ABI evidence.

### Not established

- A complete import manifest from the exact game files on the user's disc.
- Complete retail-9199 kernel and XAM export inventories.
- A successful run of the built runtime probe on physical retail 9199.
- Correct implementations for any missing APIs.
- A successful FH1 launch or gameplay test on retail 9199.

## Repository layout

- `patches/9199/`: source fragment for known loader-check patch points; `tools/build_loader_patch_records.py` generates the matching 48-byte XeBuild patch-table fragment.
- `docs/LOADER_PATCH.md`: record layout, generation instructions, and limits.
- `tools/`: local-only XEX metadata and import analysis tools.
- `probe/`: read-only runtime export-presence probe.
- `docs/`: evidence ledger, compatibility architecture, bounded export-overlay notes, candidate XAM shim behavior, FH1 import candidates, import-audit method, runtime-probe notes, implementation plan, and test matrix.
- `.github/workflows/`: independent CI and probe-build workflows.

## Local import audit

Install `xex2ool` (from the acceleration project), then run:

```sh
python3 tools/xex_import_audit.py \
  default.xex XMediaFacade_default.xex SpeechFacade_default.xex \
  --output fh1-imports.json
```

The audit and header generator read local files only; they do not upload or modify the game files. The generated header replaces the provisional ordinal candidates with the exact imports from the audited modules. Commit that header and run the independent probe-build workflow to produce an exact-import probe. Unknown import libraries or malformed IAT/thunk records cause generation to fail rather than being silently omitted. See [the audit method](docs/IMPORT_AUDIT.md) and [runtime probe notes](docs/RUNTIME_PROBE.md).

## Compatibility design

The project intentionally does not globally spoof the kernel version. See [the compatibility architecture](docs/COMPATIBILITY_ARCHITECTURE.md) for why loader-gate bypasses and missing-export shims are separate problems.

## Diagnostic status

The diagnostic source now writes to the USB mass-storage root through the native kernel file APIs. The pinned-toolchain cross-build and import audit passed, including checks for the `NtCreateFile`, `NtWriteFile`, and `NtClose` imports. No downloadable artifact is published, and no console run is requested. The `Mass0` device-to-`Usb:` alias mapping remains unverified. See [runtime-probe status](docs/RUNTIME_PROBE.md).

## Safety and scope

The analysis tools are read-only and operate on files locally. They do not upload game files, modify a disc image, or write console flash. Do not distribute copyrighted game executables or title-update files in this repository.

No game binary is included. No title update is required for the initial research path.

A passing CI job means static or synthetic tests passed; it does not mean the game is compatible.
