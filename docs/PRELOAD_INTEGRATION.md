# Pre-import installer integration contract

## Current boundary

The repository exposes `FH1InstallBeforeImportResolution`, a single-call
orchestration function that builds and applies the export patch plan. It is
intended to be called by a resident system-range plugin after XAM is loaded
but before the title loader resolves FH1's imports.

This is **not yet a complete pre-load integration**. The repository does not
contain the resident plugin host, dashboard startup registration, XAM module
discovery implementation, or title-launch interception that invokes this
function at the required time.

## Required host responsibilities

A real host must establish all of the following from matching retail-9199
evidence before enabling the installer:

1. It is loaded before FH1's import-binding phase and remains loaded until
   every title using the patched export table has exited.
2. It locates the actual loaded `xboxkrnl.exe` and `xam.xex` export tables
   using a verified 9199-compatible module-discovery method. A detour on the
   public `XexGetProcedureAddress` export is not presumed to intercept
   internal loader binding.
3. It supplies the exact, revision-matched import ordinal arrays for the
   FH1 modules. Provisional candidate ordinals must be rejected.
4. It obtains wrapper addresses using `FH1GetDefaultShimTargets` or a
   separately verified resident trampoline set. Each target must be aligned,
   above the XAM image base so its relative export offset is representable,
   executable, and resident for the full lifetime of the patched export.
5. It supplies memory-protection query/set callbacks whose behaviour is
   verified against the actual 9199 kernel. The installer expects the
   `MmQueryAddressProtect` and `MmSetAddressProtect` support exports to
   exist before it proceeds.
6. It invokes `FH1InstallBeforeImportResolution` before any FH1 import is
   bound, then refuses the title launch if installation fails.

## Orchestration API

The host calls `FH1InstallBeforeImportResolution` with the loaded export-table
pointers and sizes, exact import arrays, wrapper target addresses, and verified
protection callbacks. The function returns an `FH1_INSTALL_STATUS` and fills
an optional `FH1_INSTALL_RESULT`. It performs plan validation before changing
page protections, applies the slot changes, restores protections, and reports
patch/rollback/protection failures.

The API does not discover modules, register itself with the dashboard, stop
the title loader, or arrange to run before import resolution. Those are host
responsibilities and remain unimplemented here.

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
