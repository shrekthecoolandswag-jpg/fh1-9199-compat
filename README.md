# Forza Horizon — Xbox 360 retail kernel 9199 compatibility

An independent research and build project investigating whether **Forza Horizon (title ID 4D5309C9)** can run on an Xbox 360 retail system using kernel 2.0.9199.0.

This repository is intentionally separate from the `xa-9199` wireless-adapter driver. It has its own source, build workflows, versioning, and artifacts.

## Current status

**Research prototype — not a working compatibility patch.**

### Established

- Public XeBuild 9199 patch sources contain three relevant loader patch points:
  - `0x800785E4`: media-flags check path.
  - `0x800785E8`: XEX minimum-version check.
  - `0x800791C8`: import-library version mismatch path.
- These checks can be bypassed, but that does **not** add missing kernel or XAM exports.
- The documented FH1 executable set includes `default.xex`, `XMediaFacade_default.xex`, and `SpeechFacade_default.xex`.
- Public Forza reverse-engineering work documents Kinect/NUI, speech, XAM messaging, audio, and facade-loading paths. Their actual requirements on retail 9199 still need ordinal-by-ordinal verification.
- Candidate shims are implemented and host-tested for no-Kinect status, XStudio polling, FH1's `0xFE / 0x2B003` XAM message, and four Xenia-matched no-voice stubs. They are not yet installed into XAM.
- The probe inspects actual loaded XEX2 export tables and distinguishes occupied slots, zero slots, and out-of-range candidates. Its latest Xbox 360 XEX build and import-audit self-test both pass.
- `docs/FH1_IMPORT_CANDIDATES.md` records FH1-related API candidates, the source of each name/ordinal mapping, and an important disc-revision mismatch.
- `tools/xex_import_audit.py` now extracts import ordinals from local XEX modules using `xex2ool`, with synthetic tests in CI.
- `probe/retail9199_export_probe.c` builds successfully as a standalone Xbox 360 XEX using the pinned Xenon Forge toolchain. Latest pretest bundle: [download probe, import-audit report, and loader patch records](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47699612960/artifacts/16008427036). Probe XEX SHA-256 `143d9cd0791502b3040cbc016701aca587c1e66fb2e5864b6bacd50b73585dc1`; loader patch fragment SHA-256 `1d18b6bcaba06daaf3f59b13ae6f5ce7ce89f6cf2879b6ac876498a315ebfcdf`. The parser self-test decoded four imports and verified all record types and IAT/thunk ordinal pairs.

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

## Latest probe build

The standalone diagnostic XEX now builds and passes its import-audit self-test: [workflow run 47698952224](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47698952224). The artifact is `fh1-9199-compat-pretest` (ID `16008486104`); the probe XEX SHA-256 is `c01319d9a0c1ae761447db4b8aadbd2aece1c6f295c2a6e6821d92521e41d69c`. This is a diagnostic title, not the FH1 compatibility patch.

## Runtime export probe

The [probe build workflow](.github/workflows/build-probe.yml) now produces a standalone title XEX successfully. Its candidate ordinal list is explicitly provisional and must not be mistaken for the game's verified import manifest. See [runtime probe notes](docs/RUNTIME_PROBE.md).

## Safety and scope

The analysis tools are read-only and operate on files locally. They do not upload game files, modify a disc image, or write console flash. Do not distribute copyrighted game executables or title-update files in this repository.

No game binary is included. No title update is required for the initial research path.

A passing CI job means static or synthetic tests passed; it does not mean the game is compatible.
