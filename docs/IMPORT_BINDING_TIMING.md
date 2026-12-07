# Import-binding timing evidence

## What the public reference loader does

The current Xenia XEX loader provides a concrete reference sequence in
`src/xenia/cpu/xex_module.cc`, but its stages must be kept distinct:

1. `XexModule::Load` reads the XEX header/security data and loads the image.
   It then returns with an explicit comment that the caller must invoke
   `LoadContinue` once any patch file has been considered.
2. `XexModule::LoadContinue` performs the second stage, parses PE headers,
   scans executable sections, and then walks the XEX import-library records.
3. For each import library, `LoadContinue` calls
   `SetupLibraryImports`. That function resolves each import by library name
   and ordinal: kernel imports use the kernel export resolver, while user
   module imports use `GetProcAddressByOrdinal`.
4. Function imports have their thunk rewritten; variable imports have their
   import slot populated. An unresolved import follows Xenia's unresolved
   import handling rather than making an absent export appear.

Source:
https://github.com/xenia-project/xenia/blob/master/src/xenia/cpu/xex_module.cc

This gives a clear constraint for a table-overlay design: if retail 9199 uses
a comparable eager binding step, the export slot must be made available before
the importing XEX's import records are resolved. Editing XAM after FH1 has
loaded would not repair an import that failed during initial binding.

## What is not established for retail 9199

Xenia is an emulator, not the Xbox 360 9199 kernel. The source above does
**not** prove:

- the exact retail 9199 loader routine or its address;
- whether 9199 resolves all XAM imports eagerly or lazily;
- whether retail 9199 has a comparable split load/continue sequence;
- whether DashLaunch plugins initialize before or after the relevant import
  binding point;
- whether the 9199 loader has additional version, ID, or policy checks;
- whether a safe supported hook exists before FH1's imports are bound.

DashLaunch source establishes that its own `XexpLoadImage` detour is installed
before its configured plugins load. It does not expose a general plugin
callback list, and its later non-dashboard path calls a private saved-original
trampoline. This is not proof that a third-party plugin can safely join that
hook or run before retail import binding. See
[`PREIMPORT_LOADER_HOOK_RESEARCH.md`](PREIMPORT_LOADER_HOOK_RESEARCH.md).

No fixed-address patch or hook can be justified from the Xenia source alone.
The repository's earlier hardcoded loader patch-record generator is not
evidence of a recovered retail routine and must not be used as an installation
recipe.

## Required target-build evidence

Before implementing the resident plugin's import overlay, the project needs
an independently verified 9199 loader call path and an ordering proof that
places the overlay before FH1's import binding. That proof must identify the
relevant loader routine from the actual 9199 image and trace the call sequence
for:
- initial title executable loading;
- the main FH1 executable;
- each separately loaded FH1 facade module.

It must also locate the retail import-binding operation relative to image
mapping, module registration, and any callback position, including nested
loads and reentrancy. A call to a public loader export is not enough unless the
internal call graph proves it covers the actual title paths.

The existing read-only probe and host-side tests do not provide that proof.
The original FH1 binaries are copyrighted user-supplied inputs and are not
committed to the repository; the research notes preserve their hashes and
import summaries, not the images needed for fresh disassembly here.

Until then, keep the plugin inert, the installer activation gate disabled,
and the per-ordinal identity allowlist empty. No console test is requested by
this research task.
