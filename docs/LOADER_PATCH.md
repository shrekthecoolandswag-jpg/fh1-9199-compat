# Retail 9199 loader-check patch records

## What this contains

`patches/9199/fh1_loader_checks.S` is a XeBuild-compatible source fragment for
three documented retail-9199 loader checks. The record generator
`tools/build_loader_patch_records.py` emits the same three records in the
big-endian patch-table format used by XeBuild's `KMAKEPATCH` macro.

The generated file is only a patch-table fragment. It is not a full kernel
patch table, NAND image, or flashable file.

## Patch sites

| Kernel address | Patch-table offset | Instruction words | Purpose |
|---|---:|---|---|
| `0x800785E4` | `0x000785E4` | `0x48000010` | Branch over the media-flags check |
| `0x800785E8` | `0x000785E8` | three `0x60000000` | NOP the minimum-kernel-version comparison |
| `0x800791C8` | `0x000791C8` | `0x38600000` | Return success from the import-library version-mismatch path |

The media-flags patch is not needed when launching from the original retail
disc. Do not apply a patch twice; first inspect the target NAND's existing
XeBuild patch set.

## Generate the record fragment

```sh
python3 tools/build_loader_patch_records.py -o fh1_9199_patch_records.bin
```

The generator emits:
- three address/length/data records;
- a final `0xFFFFFFFF` patch-table sentinel;
- big-endian 32-bit words.

Expected size: 48 bytes. The generator prints the SHA-256 for the exact output.

The CI pretest bundle contains the generated fragment. Its SHA-256 is
`1d18b6bcaba06daaf3f59b13ae6f5ce7ce89f6cf2879b6ac876498a315ebfcdf`.

## What this does not do

These records bypass only the documented loader gates. They do not add missing
kernel or XAM exports, implement newer APIs, or prove that FH1 can run. The
import-binding path and any missing API shims remain separate work; see
[compatibility architecture](COMPATIBILITY_ARCHITECTURE.md).

## Source references

- XeBuild 9199 patch source:
  https://github.com/cOzInABox/XeBuild/blob/main/patches/9199/patches_kernel_9199.S
- XeBuild `KMAKEPATCH` macro:
  https://github.com/cOzInABox/XeBuild/blob/main/patches/macros.S
- Independent 9199 patch cross-check:
  https://github.com/mitchellwaite/xbox360_xebuild_patches/blob/main/src/KHV/9199/inc/khv_9199.S
