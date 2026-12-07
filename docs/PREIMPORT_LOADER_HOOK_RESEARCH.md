# Pre-title XAM export-overlay research

## Current finding

The strongest integration lead is now a **pre-title XAM export overlay installed
by an early resident plugin**. A separate detour on DashLaunch's internal
XexpLoadImage hook may be unnecessary.

The key observation is that DashLaunch loads its configured plugins during
startup, while XAM is already loaded and available. A plugin process-attach
routine could therefore prepare the XAM export table before FH1 is launched.
When FH1's main executable and facade modules are loaded later, the loader
would see the prepared exports during normal import resolution.

This is a plausible architecture, not a verified installation method. The
live XAM table's write permissions, target addresses, plugin residency, and
all shim identities/ABIs still need proof.

## DashLaunch startup evidence

The reviewed public DashLaunch source explicitly supports retail kernel 9199.
Its control flow establishes the following sequence:

1. DashLaunch DLL process attach calls launchStartup.
2. launchStartup calls XexHook and other startup routines. It also calls XAM
   APIs, including XamUpdateGetCurrentSystemVersion, before loading plugins.
   This establishes that XAM is already available to DashLaunch at this stage.
3. XexHook installs DashLaunch's own detour on the internal XexpLoadImage
   routine by following the kernel's XexLoadImage import (ordinal 409).
4. During the first dashboard image load, XexpLoadImageHook calls
   firstRunTasks before calling its saved original XexpLoadImage.
5. firstRunTasks reaches loadPlugins. loadPlugins loads configured plugin
   images with XexLoadImage.
6. Those plugin images receive process attach while XAM is already loaded and
   before the later launch of FH1.

Pinned public source:
- https://github.com/XeFreedom/DashLaunch/blob/f57eca9ba6dbba15dbdb226059fa94ad0dfaee98/dll/launch.c
- https://github.com/XeFreedom/DashLaunch/blob/f57eca9ba6dbba15dbdb226059fa94ad0dfaee98/dll/hooks/XexHook.c

This is stronger than merely knowing that a plugin runs early: DashLaunch's
own startup code is already using XAM before its configured plugins load.
Therefore, a resident plugin may be able to locate the existing xam.xex module
and prepare its export table before any FH1 image is loaded.

## Why this may avoid a loader hook

The proposed sequence is:

1. DashLaunch loads a compatibility plugin during startup.
2. On process attach, the plugin obtains the already-loaded xam.xex handle.
3. It validates the XAM loader entry, XEX header, export-table bounds, and
   relevant ordinal slots.
4. Only after each missing API's retail-9199 identity, ABI, and behavior have
   been independently proven, it may install approved resident wrappers into
   verified empty slots.
5. The plugin remains resident. Later FH1 loads resolve imports against the
   already-prepared XAM export table.

If all five conditions are established, this would cover default.xex and the
two facade modules without depending on their exact internal loader call paths.
The facade modules are independently documented as using XexLoadImage:
https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/e4623edbcbe3a245c1305a1afc55373295368aad/forza-recomp/src/kernel/module_resident.cpp

The main executable's initial launch path is separate from those explicit
facade loads, but a startup overlay would already be present before either
kind of image load.

## Remaining proof for the startup overlay

The following points are still open:

- **Installed DashLaunch match:** the user's installed DashLaunch binary has
  not been matched byte-for-byte to the reviewed public source. Its actual
  plugin-load order must be confirmed from the installed build.
- **Loader-entry validation:** the diagnostic now dereferences loader-entry
  fields, follows the XEX header pointer, validates the XEX security metadata,
  and bounds-checks the export table against the reported image range. These
  checks are source-level only; structure offsets and pointer assumptions have
  not been validated on the user's installed console build.
- **Live export table:** the diagnostic reads the table signature, bounds,
  ordinal base, and slots. This has not been compared against a live console
  capture. It deliberately avoids calling the candidate MmQueryAddressProtect
  export until its retail-9199 identity is independently verified.
- **Page protection:** the table's pages may be read-only. A verified 9199
  query/protection API and safe write/restore sequence remain unknown.
- **Relative target addresses:** export slots store image-relative offsets.
  The wrapper address must be representable from the XAM image base and remain
  valid for the full lifetime of the title.
- **Plugin residency:** the compatibility module must remain loaded for as
  long as FH1 can call its wrappers.
- **Existing configuration:** the user requires the existing adapter plugin
  and launch.ini to remain unchanged. The project has not yet established a
  way to load an additional resident compatibility module under that
  constraint.

The current plugin dereferences the XexGetModuleHandle result as a loader
entry and reads the XEX header and export table. This is diagnostic only:
the assumed loader-entry offsets and pointer relationships are not validated
against the user's installed retail build. The parser is source-reviewed and
host-side checked, but no live console capture is available. The plugin does
not write any XAM export slots.

## Why a second XexpLoadImage detour is rejected

DashLaunch's public hookFunctionStart implementation replaces the first four
instructions at the target entry with a jump to its hook and saves displaced
instructions in a private trampoline. XexpLoadImageHook calls that private
saved-original routine. The reviewed source does not expose a public
multi-subscriber callback or hook-chain interface.

A second plugin that writes another detour at the same entry could overwrite
DashLaunch's branch or create an ordering-dependent trampoline chain. Neither
is approved. Since the startup-overlay design may avoid loader interception
entirely, no second detour should be attempted.

A title-start hook such as XexStartExecutable is also too late to repair an
initial missing import: public XPatch360 source documents it as running after
the title XEX, title update, and imports are loaded.
https://github.com/bobber360/XPatch360/blob/main/plugin/main.cpp

## Emulator comparison

Xenia's XEX loader provides a useful comparison, not a retail-9199 contract.
Its XexModule::LoadContinue path walks import-library records and resolves
imports by module name and ordinal after image loading. This does not prove
that retail 9199 has the same internal sequence.

Source:
https://github.com/xenia-project/xenia/blob/master/src/xenia/cpu/xex_module.cc

The startup-overlay approach does not need to rely on Xenia's exact
Load/LoadContinue ordering if the XAM table is prepared before FH1 is launched.
The retail loader must still be shown to use the normal XAM export table when
binding imports, which is the expected mechanism but has not been verified
from the target kernel binary.

## Implementation boundary

No export-slot writes, memory-protection changes, hook code, patch bytes, or
installer activation are approved by this research. The global installer gate
remains disabled, the per-ordinal XAM identity allowlist remains empty, and
all candidate shims remain unapproved.

No console test is requested or planned. The existing xadapter plugin and
launch.ini must remain untouched. This research identifies a simpler route
worth validating; it does not make the compatibility patch installable.
