# Import-binding timing evidence

## What the public reference loader does

The current Xenia XEX loader provides a concrete reference sequence in
`src/xenia/cpu/xex_module.cc`:

1. It reads the import-library records and calls
   `XexModule::SetupLibraryImports`.
2. That function resolves each import by the library/module name and ordinal.
   For a user module it calls `GetProcAddressByOrdinal`; for a kernel module
   it queries the kernel export resolver.
3. For function imports it rewrites the importing module's thunk. For an
   unresolved import it installs an unresolved-import path rather than making
   an absent export appear.

Source:
https://github.com/xenia-project/xenia/blob/master/src/xenia/cpu/xex_module.cc

This gives a clear constraint for a table-overlay design: if retail 9199 uses
a comparable eager binding step, the export slot must be made available before
the importing XEX's import records are resolved. Editing XAM after FH1 has
loaded would not repair an import that failed during initial binding.

## What is not established for retail 9199

Xenia is an emulator, not the Xbox 360 9199 kernel. The source above does not
prove:

- the exact retail 9199 loader routine or its address;
- whether 9199 resolves all XAM imports eagerly or lazily;
- whether DashLaunch plugins initialize before or after the relevant import
  binding point;
- whether the 9199 loader has additional version, ID, or policy checks;
- whether a safe supported hook exists before FH1's imports are bound.

No fixed-address patch or hook can be justified from the Xenia source alone.
The repository's earlier hardcoded loader patch-record generator is not
evidence of a recovered retail routine and must not be used as an installation
recipe.

## Required target-build evidence

Before implementing the resident plugin's import overlay, the project needs
an independently verified 9199 loader call path and an ordering proof that
places the overlay before FH1's import binding. That proof must identify the
relevant loader routine from the actual 9199 image and trace the call sequence
for title loading. The existing read-only probe and host-side tests do not
provide that proof.

Until then, keep the plugin inert, the installer activation gate disabled,
and the per-ordinal identity allowlist empty. No console test is requested by
this research task.
