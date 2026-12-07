# Test matrix

Build and tooling rows may pass in CI. Console-behaviour rows are not marked passed until observed on physical retail kernel 9199.

| Stage | Expected evidence | Status |
|---|---|---|
| XEX metadata extraction | Three module reports, hashes and versions | Tool ready; supplied local module hashes recorded, physical disc revision not independently matched |
| Import ordinal extraction | Complete per-module ordinal manifest | Manifest generated from supplied local modules; physical disc revision not independently matched |
| Exact probe-header generation | Validate FH1 title ID, all three modules, and produce kernel/XAM ordinal arrays | Generator tests pass in CI; committed manifest is exact for the three supplied files only |
| Probe XEX build | Reproducible standalone title XEX | Passed in CI; SHA-256 `143d9cd0791502b3040cbc016701aca587c1e66fb2e5864b6bacd50b73585dc1` |
| Import-audit parser self-test | Decode a real generated XEX record stream | Passed against probe XEX; 4 imports decoded |
| FH1 shim host tests | NUI/XStudio no-device, XAM message dispatch, and source-matched voice no-device semantics | Passed in CI |
| Candidate kernel SHA-2 host tests | SHA-256, SHA-384, and SHA-512 vectors, segmented updates, and bounded output sizes | Passed in CI; ABI and retail export identity remain unverified |
| XEX export overlay tests | Validate export-table headers, fill empty slots, replace occupied slots, and reject invalid ranges | Passed in CI |
| Compatibility preflight planner | Compare exact imports with runtime export slots and classify shim coverage | Synthetic tests pass in CI; real 9199 output not available yet |
| FH1 shim Xbox cross-compile | Compile shim C for Xbox 360 PowerPC | Passed in CI |
| Probe shim self-test | Run candidate shim logic in the Xbox title | Included in probe; physical-console run pending |
| 9199 kernel export inventory | Exact-build evidence for each imported ordinal | Probe built; physical-console run pending |
| 9199 XAM export inventory | Exact-build evidence for each imported ordinal | Probe built; physical-console run pending |
| Loader patch records | Reproducible XeBuild-format patch-table fragment | Generator and synthetic record tests pass in CI; full XeBuild kernel build not performed |
| Compatibility layer build | Reproducible CI artifact | Not started |
| Loader acceptance | Console boots title past import binding | Not tested |
| Main menu | Stable menu and controller input | Not tested |
| Offline gameplay | Stable race/free-roam session | Not tested |
| Save/load | Save persists across restart | Not tested |
| Audio | Music, effects, voice paths handled | Not tested |
| Dashboard return | Clean exit without hang | Not tested |

## Required test record

- Repository commit:
- Artifact SHA-256:
- Console model:
- Kernel/dashboard version:
- NAND build/source:
- Disc region/revision:
- Title update: (none / exact version)
- Test stage:
- Result:
- Relevant log:
