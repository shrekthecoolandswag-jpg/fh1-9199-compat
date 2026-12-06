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

### Export resolution

XEX import binding depends on module export tables and ordinal resolution. A generic later-build ordinal list is not proof of what retail 9199 exports. A runtime query/probe or exact matching 9199 module is needed.

A documented 9199 example: a 9199-target plugin reports that kernel ordinal 745 (`UsbdIsDeviceAuthenticated`) is not publicly exported on 9199; it uses a private 9199 address instead. This illustrates why export presence must be checked per build.

## Unverified / open questions

- Exact import ordinals for all three XEX files from the user's disc revision.
- Exact retail 9199 `xboxkrnl.exe` export range and occupied ordinals.
- Exact retail 9199 `xam.xex` export range and occupied ordinals.
- Whether the loader permits a safe pre-resolution compatibility export layer on retail 9199.
- Signatures and semantic contracts for each missing API.
- Runtime behaviour of any proposed shim.
- Cold launch, gameplay, save/load, audio, input, and dashboard-return behaviour.

## Important non-conclusions

- Bypassing XEX version checks does not implement newer APIs.
- A successful compilation does not establish compatibility.
- The 17489 XDK recovery and 17559 version spoof are not substitutes for a retail 9199 export inventory.
- Kinect dashboard chronology is useful context, not proof that each individual XAM ordinal is absent.
