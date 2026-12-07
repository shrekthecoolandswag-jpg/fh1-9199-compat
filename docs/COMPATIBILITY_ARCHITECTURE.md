# Compatibility architecture decision

## Decision: do not globally spoof the kernel build number

A reported build of 17559 is not a 17559 kernel. The version structure only
changes what software *believes* the build number is; it does not add exports,
implement newer functions, or change the actual kernel/XAM code.

A 9199-targeted public plugin demonstrates the practical risk: it selects
different hard-coded kernel addresses for 9199 and 17559. A global version
spoof can therefore make unrelated plugins select offsets for the wrong
kernel image. The source is:
https://github.com/InvoxiPlayGames/UsbdSecPatch/blob/a9c7b9b303655120c0ff970c2b727dac1abf931a/UsbdSecPatchPlugin.cpp

The FH1 project will preserve the real 9199 version. Publicly documented loader-check addresses remain research context only; the project does not currently have an approved loader patch.

## Layer 1: loader gates — research only

Public 9199 patch sources identify these loader gates:

| Address | Gate | Effect of the documented patch |
|---|---|---|
| `0x800785E4` | Media flags | Skips the media-flags check; not needed for an original retail disc |
| `0x800785E8` | Minimum kernel version | Removes the XEX minimum-version comparison |
| `0x800791C8` | Import-library version mismatch | Treats the revision-mismatch path as success |

These documented locations are not a validated FH1 patch. The executable
assembly fragment and fixed-address patch-record generator have been removed
from this repository. Do not apply or reconstruct a patch from this table.
Even if independently validated, these checks would not create missing kernel
or XAM exports or implement any API.

## Layer 2: import binding

The loader must resolve each imported ordinal against the matching module's
export table. If a required ordinal is absent, bypassing a library-version
mismatch does not supply the missing function.

A runtime detour on the public `XexGetProcedureAddress` export is not assumed to
intercept the loader's internal import-binding path. That must be established
from the exact 9199 loader implementation before relying on such a hook.

The current research paths are:

1. Prove the required exports already exist on 9199; no compatibility shim is
   needed for those imports.
2. Reproduce the XAM 9199 export inventory before deciding which XAM imports
   are actually missing. The current 32 XAM candidates come from an
   unverified reconstruction and must not be treated as confirmed absences.
   For any later-confirmed missing imports, a pre-title XAM overlay is a
   possible route; live table permissions and plugin residency still need proof.
3. Six missing kernel imports are empty slots within the 9199 kernel table
   and could potentially be supplied by a verified kernel export overlay.
   Sixteen more kernel imports are outside the table range; the current slot
   writer cannot service them. A table-extension, importing-XEX ordinal remap, or verified loader-resolver
   integration is required; none has been validated.
4. Use a loader callback only if startup overlays prove unavailable. Do not
   add a second detour to DashLaunch's private XexpLoadImage hook.
5. Implement a shim only after the exact signature, calling convention,
   structure layout, lifetime, and expected return semantics are known.

A post-load IAT patch cannot solve an import failure that prevents the title
from reaching its entry point.

The repository now has XEX2 export-table inspection helpers, a bounded slot
writer, a host-tested extended-table builder, and a guarded XEX export-pointer
redirect helper. Given a loaded XEX header base, they locate the export-table
pointer in security info, validate the table signature and ordinal bounds, can
fill an existing zero slot, and can copy/extend a table into caller-owned
resident storage. They do not install themselves: the caller must locate the XEX header base, provide a writable
table, handle memory protection, ensure wrapper code remains resident, and run
before the importing title is loaded. A read-only DashLaunch startup plugin
now inspects both live kernel/XAM tables and reports 22 kernel candidates
plus 32 XAM candidates flagged by the offline inventories; the XAM comparison
is provisional. The pre-title overlay remains unimplemented; live table
permissions, wrapper residency, retail acceptance of an external table pointer,
and a resolution for the 16 out-of-range kernel ordinals remain open. The new
copy-and-redirect helper is only a host-tested prototype; it is not called by
the startup plugin or installer. The helpers cannot extend the table. See
[EXPORT_OVERLAY.md](EXPORT_OVERLAY.md).

## Layer 3: title behaviour

A resolved function can still behave incorrectly. NUI/Kinect, speech, XAM
message processing, audio, storage, and other paths need defined behaviour.
Optional-device APIs must report a coherent absent-device state rather than
pretending hardware exists.

## Current implementation boundary

The repository currently contains:
- research notes on public 9199 loader-check locations; no executable patch source or generator;
- a local XEX import-audit tool with synthetic tests and a generated-XEX self-test;
- a read-only runtime export probe driven by the exact 421-ordinal FH1 manifest;
- a bounded export-table slot writer with host tests and a synthetic in-title self-test;
- candidate C shims for no-device NUI, XStudio polling, four Xenia-matched voice stubs, and FH1's XAM app message,
  with host-side unit tests and cross-compilation checks in CI;
- evidence and test documentation.

The candidate shim functions are **not yet installed into the 9199 XAM or
kernel export tables**. The DashLaunch startup plugin is implemented only as a
read-only diagnostic; it does not install an overlay. A future overlay remains
dependent on proving live table access/protection, plugin residency, verified
API identities/ABIs, a solution for the 16 out-of-range kernel imports, and a reproduced XAM
availability inventory. A
second loader detour is not planned.


## Import-library metadata: evidence boundary

XEX import-library records carry an ID, version, minimum version, and
ordinal-import list. These fields must be retained in the audit. However, the
public references reviewed so far do **not** establish that retail kernel 9199
rejects an import based on a particular ID/version comparison.

The Xenon Forge project documents XEX construction and export-by-ordinal
linking; its toolchain documentation is not a disassembly or specification of
the retail 9199 loader's import-binding checks:
https://github.com/landaire/xenon-forge#xex-link

A useful contrast is Xenia's public XEX loader implementation. Its
`SetupLibraryImports` records the import-library ID, requested version, and
minimum version in an `ImportLibrary` structure, then resolves each thunk by
module name and ordinal. That code path does not visibly compare those
metadata fields before resolving the individual imports:
https://github.com/xenia-project/xenia/blob/master/src/xenia/cpu/xex_module.cc

This is evidence about Xenia, **not** retail 9199. It means the earlier
assumption that a module-ID/version gate is definitely part of retail import
binding is unproven and must not drive a patch.

Required next evidence:
1. Preserve and report each FH1 import-library ID/version/minimum-version.
2. Recover the corresponding 9199 loader code path and determine whether,
   where, and how those fields are validated.
3. Only then decide whether the existing version-mismatch loader patch is
   relevant to FH1. It must not be enabled based on XEX format assumptions.

The export overlay continues to modify only ordinal address slots. It does
not alter module identity or version metadata. No conclusion about retail
9199's metadata checks is currently approved.
