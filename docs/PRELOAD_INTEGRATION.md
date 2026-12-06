# Pre-import installer integration contract

## Current boundary

The repository exposes `FH1InstallBeforeImportResolution`, a single-call
orchestration function that builds and applies the export patch plan. It also
now contains `plugin/fh1_compat_plugin.c`, a system-module XEX entrypoint. Its
`DllMain` starts a system worker; the worker locates the loaded kernel and XAM
modules, validates their export tables, resolves the page-protection support
functions, and calls the orchestration API. The build workflow compiles this
as a system module at `0x91c00000` with `SMALL_PAGES` and `DLL` module flags.
The latest CI run [47704090200](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47704090200)
builds both XEX files, parses the plugin's import records, and verifies the
plugin's `0x91C00000` load address. Artifact `16010651178` includes the plugin
XEX and its import-audit report.

The plugin intentionally stays disarmed while `FH1_IMPORT_MANIFEST_EXACT` is
false. It is a real resident-module entrypoint, but this is **not yet a
console-verified pre-load integration**: the project does not configure a
boot-time plugin loader, and there is no physical-console proof that the module
loads before FH1 or that the worker completes before title import binding.

## Required deployment and validation

Before enabling the installer, the system module must be configured in a
boot-time system-plugin loader and shown to load before FH1's import-binding
phase. It must remain resident until every title using the patched XAM export
table has exited.

The plugin worker already performs the module lookup, export-table validation,
protection-export resolution, wrapper-target collection, and exact-manifest
gating. The following still require matching retail-9199 evidence and console
validation:

1. Confirm the configured loader starts this system module before any FH1
   import binding. A detour on public `XexGetProcedureAddress` is not presumed
to intercept internal loader binding.
2. Generate exact, revision-matched import ordinal arrays for all FH1 modules.
   Provisional candidate ordinals must remain rejected.
3. Confirm wrapper addresses are aligned, above the XAM image base, executable,
   and resident for the full lifetime of the patched exports.
4. Verify the memory-protection callbacks against the actual 9199 kernel and
   confirm `MmQueryAddressProtect` and `MmSetAddressProtect` are present.
5. Prove the worker completes before the loader resolves FH1 imports; if
   installation fails, the title must not be launched.

## Orchestration API

The host calls `FH1InstallBeforeImportResolution` with the loaded export-table
pointers and sizes, exact import arrays, wrapper target addresses, and verified
protection callbacks. The function returns an `FH1_INSTALL_STATUS` and fills
an optional `FH1_INSTALL_RESULT`. It performs plan validation before changing
page protections, applies the slot changes, restores protections, and reports
patch/rollback/protection failures.

The API itself does not register with the dashboard, stop the title loader, or
arrange to run before import resolution. The system module provides module
discovery and invokes the API, but the boot-time loader configuration and
console timing proof remain outstanding.

## Acceptance criteria for marking pre-load integration ready

- A concrete plugin entrypoint and load/registration path are present in the
  repository.
- Retail-9199 module discovery and export-table pointers are validated on a
  physical console.
- A trace or controlled test proves the installer runs before FH1 import
  binding, not merely before the game's entry point.
- The plugin's code and data remain resident while patched exports can be used.
- Exact imports and export presence are captured for the tested disc revision.
- Failure paths prevent launch and leave export slots and page protections in
  their original state.
- Cold launch and dashboard return are tested on the target console.

Until these conditions are met, classify the work as a tested installer
library with an unimplemented host integration—not as a ready-to-use
compatibility patch.
