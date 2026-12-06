# Forza Horizon — Xbox 360 retail kernel 9199 compatibility

An independent research and build project investigating whether **Forza Horizon (title ID 4D5309C9)** can run on an Xbox 360 retail system using kernel 2.0.9199.0.

This repository is intentionally separate from the `xa-9199` wireless-adapter driver. It has its own source, build workflows, versioning, and artifacts.

## Current status

**Research prototype — not a working compatibility patch.**

What is established:

- Public XeBuild 9199 patch sources contain three relevant loader patch points:
  - `0x800785E4`: media-flags check path.
  - `0x800785E8`: XEX minimum-version check.
  - `0x800791C8`: import-library version mismatch path.
- These checks can be bypassed, but that does **not** add missing kernel or XAM exports.
- Forza uses three relevant XEX modules: `default.xex`, `XMediaFacade_default.xex`, and `SpeechFacade_default.xex`.
- Public Forza reverse-engineering work documents Kinect/NUI and voice-related paths. Their actual requirements on retail 9199 still need ordinal-by-ordinal verification.
- Generic later-build ordinal maps must not be mistaken for exact 9199 export tables.

Not established yet:

- A complete, verified import-ordinal manifest for the exact game files on the user's disc.
- Complete retail-9199 kernel and XAM export inventories.
- A runtime probe tested on retail 9199.
- Correct implementations for any missing APIs.
- A successful launch or gameplay test on retail 9199.

## Repository layout

- `patches/9199/`: source fragment for the known loader-check patch points.
- `tools/`: local-only XEX metadata/import analysis tools.
- `docs/`: evidence ledger, architecture, and test plan.
- `.github/workflows/`: independent CI/build checks.

## Safety and scope

The analysis tools are read-only and operate on files locally. They do not upload game files, modify a disc image, or write console flash. Do not distribute copyrighted game executables or title-update files in this repository.

No game binary is included. No title update is required for the initial research path.

## Build status

The initial repository commit contains research documentation and source fragments only. A passing CI job will mean the repository's static checks passed; it will not mean the game is compatible.

## Sources

- [XeBuild 9199 kernel patches](https://github.com/cOzInABox/XeBuild/blob/main/patches/9199/patches_kernel_9199.S)
- [Xbox 360 XeBuild patch collection — 9199](https://github.com/mitchellwaite/xbox360_xebuild_patches/tree/main/src/KHV/9199)
- [Forza Horizon 1 ReImagined](https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined)
- [Pinyon Shift Forza research](https://github.com/arcanite24/pinyon-shift)
- [xex2ool / acceleration](https://github.com/landaire/acceleration)
- [Xenon Forge XEX format documentation](https://github.com/landaire/xenon-forge)
