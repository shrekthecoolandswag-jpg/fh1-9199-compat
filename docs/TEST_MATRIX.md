# Test matrix

No row is marked passed until observed on physical retail kernel 9199.

| Stage | Expected evidence | Status |
|---|---|---|
| XEX metadata extraction | Three module reports, hashes and versions | Tool ready; exact disc modules not available in this environment |
| Import ordinal extraction | Complete per-module ordinal manifest | Tool + synthetic CI tests ready; exact disc revision not audited |
| 9199 kernel export inventory | Exact-build evidence for each imported ordinal | Probe source added; build and console run pending |
| 9199 XAM export inventory | Exact-build evidence for each imported ordinal | Probe source added; build and console run pending |
| Loader patch build | XeBuild toolchain output and patch record validation | Source fragment only |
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
