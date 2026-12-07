# Historical retail 9199 loader research — no patch supplied

This file preserves a research record of public XeBuild 9199 loader-check
locations. It is not an implementation guide, and this repository no longer
contains executable assembly or a generator for these fixed-address records.

**Do not apply, recreate, or test a patch from the addresses below.** They have
not been validated as a complete FH1 compatibility solution, and no console
testing is requested.

## Historical source observations

Public XeBuild source identifies code paths associated with:

| Historical address | Described check |
|---|---|
| `0x800785E4` | Media flags |
| `0x800785E8` | Minimum kernel version |
| `0x800791C8` | Import-library version mismatch |

These are source-research observations only. They do not prove that the
corresponding paths are the cause of FH1's 9199 incompatibility, that the
installed kernel binary matches the researched source, or that changing them
would allow the game to load.

Even a proven bypass of a version check would not supply missing kernel/XAM
exports, verify API identities, or establish a safe pre-import hook. The
retail-9199 import-binding path remains unresolved.

## References

- XeBuild 9199 source:
  https://github.com/cOzInABox/XeBuild/blob/main/patches/9199/patches_kernel_9199.S
- XeBuild patch macro source:
  https://github.com/cOzInABox/XeBuild/blob/main/patches/macros.S
- Independent 9199 patch-source comparison:
  https://github.com/mitchellwaite/xbox360_xebuild_patches/blob/main/src/KHV/9199/inc/khv_9199.S

See [compatibility architecture](COMPATIBILITY_ARCHITECTURE.md) and
[status ledger](STATUS.md) for the current evidence boundary.
