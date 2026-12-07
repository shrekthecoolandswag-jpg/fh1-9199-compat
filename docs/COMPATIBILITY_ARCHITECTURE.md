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
2. If an imported export is absent, prepare the XAM export table before FH1
   loads. Public DashLaunch source indicates its configured plugins load
   during startup while XAM is already available, making a process-attach
   export overlay a plausible route. The installed DashLaunch build, live
   table permissions, and plugin residency still need verification.
3. Use a loader callback only if the startup overlay proves unavailable. Do
   not add a second detour to DashLaunch's private XexpLoadImage hook.
4. Implement a shim only after the exact signature, calling convention,
   structure layout, lifetime, and expected return semantics are known.

A post-load IAT patch cannot solve an import failure that prevents the title
from reaching its entry point.

The repository now has XEX2 export-table inspection helpers and a bounded slot
writer. Given a loaded XEX header base, they locate the export-table pointer in
security info, validate the table signature and ordinal bounds, and can fill an
existing zero slot with a relative target offset. They do not install themselves: the caller must locate the XEX header base,
provide a writable table, handle memory protection, ensure wrapper code remains
resident, and run before the importing title is loaded. A DashLaunch plugin
process-attach overlay may provide that timing without hooking the loader, but
its live-table access and page-protection prerequisites remain unverified.
The helpers cannot extend the table. See [EXPORT_OVERLAY.md](EXPORT_OVERLAY.md).

## Layer 3: title behaviour

A resolved function can still behave incorrectly. NUI/Kinect, speech, XAM
message processing, audio, storage, and other paths need defined behaviour.
Optional-device APIs must report a coherent absent-device state rather than
pretending hardware exists.

## Current implementation boundary

The repository currently contains:
- research notes on public 9199 loader-check locations; no executable patch source or generator;
- a local XEX import-audit tool with synthetic tests and a generated-XEX self-test;
- a read-only runtime export probe, with FH1-related and broader candidate ordinals;
- a bounded export-table slot writer with host tests and a synthetic in-title self-test;
- candidate C shims for no-device NUI, XStudio polling, four Xenia-matched voice stubs, and FH1's XAM app message,
  with host-side unit tests and cross-compilation checks in CI;
- evidence and test documentation.

The candidate shim functions are **not yet installed into the 9199 XAM export
table**. The preferred startup-overlay plugin is not implemented; it remains
dependent on proving live XAM table access/protection, plugin residency, and
the verified missing-import list. A second loader detour is not planned.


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
