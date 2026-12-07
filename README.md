# Forza Horizon — Xbox 360 retail kernel 9199 compatibility

An independent research and build project investigating whether **Forza Horizon (title ID 4D5309C9)** can run on an Xbox 360 retail system using kernel 2.0.9199.0.

This repository is intentionally separate from the `xa-9199` wireless-adapter driver. It has its own source, build workflows, versioning, and artifacts.

## Current status

**Research prototype — not a working compatibility patch.**

### Established

- The three supplied FH1 modules have a structurally validated import audit: 421 records, comprising 239 unique kernel ordinals and 182 unique XAM ordinals.
- The 9199 kernel export-slot inventory has been compared against those imports. The XAM comparison is provisional: its source image/decode has not been reproduced from the supplied base XAM XEX. Neither inventory proves export names, ABIs, or behavior.
- Public Forza reverse-engineering work documents NUI/Kinect, speech, XAM messaging, audio, and facade-loading paths. Their exact retail-9199 requirements remain unverified.
- Candidate shim helpers and export-table utilities have host-side tests, including a copy-and-extend table builder and guarded XEX pointer-redirect prototype. Retail acceptance of an external resident table is unproven, and no shim is approved for 9199.
- The exact-import planner is fail-closed and approves no actions without independent identity and ABI evidence.

### Not established

- A complete import manifest from the exact game files on the user's disc.
- A complete named retail-9199 kernel/XAM export map with verified identities and ABIs.
- A successful run of the built runtime probe on physical retail 9199.
- Correct implementations for any missing APIs.
- A successful FH1 launch or gameplay test on retail 9199.

## Repository layout

- `docs/LOADER_PATCH.md`: historical research notes on public loader-check locations; executable fixed-address patch source and generator have been removed.
- `tools/`: local-only XEX metadata and import analysis tools.
- `data/fh1_import_manifest.json`: exact ordinal union from the three supplied FH1 modules (no game code).
- `data/9199_import_availability.json`: ordinal-only comparison; the XAM inventory is explicitly provisional pending reproducible source-image/decode evidence.
- `probe/`: standalone read-only export-presence diagnostic with USB file logging.
- `plugin/`: read-only DashLaunch startup diagnostic that inspects live kernel/XAM export tables and the kernel candidates and provisional XAM candidates flagged by the offline inventories; it does not patch.
- `docs/`: evidence ledger, compatibility architecture, bounded export-overlay notes, candidate XAM shim behavior, FH1 import candidates, import-audit method, runtime-probe notes, implementation plan, and test matrix.
- `.github/workflows/`: independent CI and probe-build workflows.

## Local import audit

Install `xex2ool` (from the acceleration project), then run:

```sh
python3 tools/xex_import_audit.py \
  default.xex XMediaFacade_default.xex SpeechFacade_default.xex \
  --output fh1-imports.json
```

The audit and header generator read local files only; they do not upload or modify the game files. The committed header is generated from data/fh1_import_manifest.json and checks all exact imported ordinals from the three supplied modules. If the user's disc files differ, regenerate the manifest/header from those local files, then run the independent probe-build workflow. The workflow no longer publishes a downloadable XEX and does not request a console run. Unknown import libraries or malformed IAT/thunk records cause generation to fail rather than being silently omitted. See [the audit method](docs/IMPORT_AUDIT.md) and [runtime probe notes](docs/RUNTIME_PROBE.md).

## Compatibility design

The project intentionally does not globally spoof the kernel version. See [the compatibility architecture](docs/COMPATIBILITY_ARCHITECTURE.md) for why loader-gate bypasses and missing-export shims are separate problems.

## Diagnostic status

The standalone diagnostic writes to the USB mass-storage root through native kernel file APIs. A separate DashLaunch startup diagnostic now cross-compiles successfully; it reads both kernel and XAM loader entries/export tables before title launch, checks the 22 kernel candidates and 32 provisional XAM candidates flagged by the offline inventories, logs read-only page-protection flags for the live tables and XEX pointer fields, and writes the results to the same log. Neither diagnostic patches kernel or XAM exports, and neither is approved for console use. The `Mass0` device-to-`Usb:` alias mapping remains unverified. See [runtime-probe status](docs/RUNTIME_PROBE.md) and [plugin scaffold](docs/PLUGIN_SCAFFOLD.md).

## Safety and scope

The analysis tools are read-only and operate on files locally. They do not upload game files, modify a disc image, or write console flash. Do not distribute copyrighted game executables or title-update files in this repository.

No game binary is included. No title update is required for the initial research path.

A passing CI job means static or synthetic tests passed; it does not mean the game is compatible.
