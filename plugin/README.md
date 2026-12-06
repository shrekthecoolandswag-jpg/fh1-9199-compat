# FH1 compatibility system plugin

`fh1_compat_plugin.c` builds as a system-module XEX, not a title DLL. The
pinned Xenon Forge build places it at `0x91C00000`, uses `SMALL_PAGES`, and
sets the XEX module flag to `DLL`. Its `DllMain` starts a system worker; the
worker discovers the already-loaded kernel and XAM modules and invokes the
pre-import installer only when the generated import manifest is exact.

## Important current state

The committed `probe/fh1_import_candidates.h` sets
`FH1_IMPORT_MANIFEST_EXACT` to `0`. Therefore the worker logs that the exact
manifest is missing and exits without modifying XAM. The current XEX is a
build-tested, intentionally disarmed integration shell—not a usable FH1
compatibility patch.

## Deployment requirements

- Load the system module from a boot-time system-plugin loader before starting
  FH1. Do not load it as a title-local DLL.
- Keep the module loaded across title changes. Its forwarding wrappers are
  stored in this module and patched XAM exports refer to those addresses.
- Do not enable patching until the import header has been generated from the
  exact three FH1 XEX modules for the target disc revision.
- Verify on the physical retail-9199 console that the worker completes before
  FH1 import binding and that all required exports, protection callbacks, and
  wrapper addresses match the running system.
- If the installer reports failure, do not proceed as though compatibility
  were active.

See [the pre-import integration contract](../docs/PRELOAD_INTEGRATION.md) and
[the evidence ledger](../docs/STATUS.md).
