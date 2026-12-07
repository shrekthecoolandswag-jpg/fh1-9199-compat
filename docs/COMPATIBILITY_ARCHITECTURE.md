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

The FH1 project will preserve the real 9199 version and use title-loader
compatibility patches instead.

## Layer 1: loader gates

The public 9199 patch sources identify these loader gates:

| Address | Gate | Effect of the documented patch |
|---|---|---|
| `0x800785E4` | Media flags | Skips the media-flags check; not needed for an original retail disc |
| `0x800785E8` | Minimum kernel version | Removes the XEX minimum-version comparison |
| `0x800791C8` | Import-library version mismatch | Treats the revision-mismatch path as success |

These patches only get past the checks they target. They do not create missing
kernel or XAM exports and do not implement any API.

## Layer 2: import binding

The loader must resolve each imported ordinal against the matching module's
export table. If a required ordinal is absent, bypassing a library-version
mismatch does not supply the missing function.

A runtime detour on the public `XexGetProcedureAddress` export is not assumed to
intercept the loader's internal import-binding path. That must be established
from the exact 9199 loader implementation before relying on such a hook.

The viable compatibility options, in order, are:

1. Prove the required exports already exist on 9199; then the loader-gate
   patches may be sufficient.
2. If a required export is absent, identify a safe pre-load point to expose a
   compatible implementation to the loader.
3. Implement a shim only after the exact signature, calling convention,
   structure layout, lifetime, and expected return semantics are known.

A post-load IAT patch cannot solve an import failure that prevents the title
from reaching its entry point.

The repository now has XEX2 export-table inspection helpers and a bounded slot
writer. Given a loaded XEX header base, they locate the export-table pointer in
security info, validate the table signature and ordinal bounds, and can fill an
existing zero slot with a relative target offset. They do not install themselves: the caller must locate the XEX header base,
provide a writable table, handle memory protection, preserve wrapper chains,
and run before the importing title is loaded. They cannot extend the table or
install a pre-import loader hook. See [EXPORT_OVERLAY.md](EXPORT_OVERLAY.md).

## Layer 3: title behaviour

A resolved function can still behave incorrectly. NUI/Kinect, speech, XAM
message processing, audio, storage, and other paths need defined behaviour.
Optional-device APIs must report a coherent absent-device state rather than
pretending hardware exists.

## Current implementation boundary

The repository currently contains:
- source for the three documented 9199 loader-check patch sites and a generator
  for the matching XeBuild patch-table fragment;
- a local XEX import-audit tool with synthetic tests and a generated-XEX self-test;
- a read-only runtime export probe, with FH1-related and broader candidate ordinals;
- a bounded export-table slot writer with host tests and a synthetic in-title self-test;
- candidate C shims for no-device NUI, XStudio polling, four Xenia-matched voice stubs, and FH1's XAM app message,
  with host-side unit tests and cross-compilation checks in CI;
- evidence and test documentation.

The candidate shim functions are **not yet installed into the 9199 XAM export
 table**, and the loader import-binding hook is not implemented. Those steps
remain dependent on the exact 9199 loader path and verified missing-import list.


## Additional import-binding requirement: module identity and version

A newer cross-check against the Xenon Forge XEX toolchain documentation
clarifies that export-slot presence is only one part of import binding.
`XexGetProcedureAddress` resolves by ordinal from the export table's base,
count, and address array; the module ID and version are checked separately
when a XEX imports a module by name. The importer library ID must match the
export table's module ID, and the versions must satisfy the loader's
compatibility rule. See the toolchain's XEX manifest and loader notes:
https://github.com/landaire/xenon-forge#xex-link

Consequences for this project:

1. Filling an empty XAM ordinal does not, by itself, prove FH1 can import it.
2. A successful `XexGetProcedureAddress` lookup is not proof that the
   title's import-library binding will succeed.
3. The 9199 import-library version-mismatch patch only addresses the version
   rejection path; it does not repair a module-ID mismatch or create a missing
   export.
4. The overlay must preserve the real XAM module identity and version fields.
   We must record and compare the actual FH1 import-library ID/version/minimum
   version against the reconstructed 9199 XAM export header before claiming
   import compatibility.

The existing export-overlay helper changes only ordinal address slots and
does not edit module identity/version metadata. This is intentional. The exact
9199 loader's implementation still has not been independently recovered, so
the Xenon Forge description is a format/toolchain cross-check, not proof of
every retail 9199 internal branch or comparison detail.
