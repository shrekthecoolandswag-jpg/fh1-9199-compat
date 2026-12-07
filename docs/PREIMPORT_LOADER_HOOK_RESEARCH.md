# Pre-import loader-hook research

## Finding

The usual title-start hook is too late to supply missing imports. A public
DashLaunch implementation provides evidence for an earlier internal loader
hook candidate, but it does not yet prove the exact 9199 import-resolution
boundary or a safe way for an additional plugin to chain into it.

This narrows the architecture question from "can a resident plugin run early?"
to "can the project safely participate in the existing 9199 XexpLoadImage
hook before the original loader resolves the title's imports?"

## Evidence: DashLaunch startup order

The public XeFreedom/DashLaunch source explicitly supports retail kernel 9199
in its version table. In `dll/launch.c`, `launchStartup` calls `XexHook()`
during DashLaunch DLL process attach. In `dll/hooks/XexHook.c`, that hook
locates the internal `XexpLoadImage` routine by following the kernel import
for `XexLoadImage` (ordinal 409), then installs a function-entry hook.

The hook body, `XexpLoadImageHook`, calls `firstRunTasks` for the dashboard
load before calling the saved original `XexpLoadImage`. The first-run path
parses launch.ini and calls `loadPlugins()`, which loads each configured
plugin with `XexLoadImage`. Thus DashLaunch has installed its internal image
loader hook before it loads the configured system plugins. Those plugins are
loaded during startup, before the user later launches a title.

Relevant source:
- https://github.com/XeFreedom/DashLaunch/blob/main/dll/launch.c
- https://github.com/XeFreedom/DashLaunch/blob/main/dll/hooks/XexHook.c
- https://github.com/XeFreedom/DashLaunch/blob/main/ReadMe/readme.txt

This establishes a real 9199-era precedent for a resident plugin environment
with an internal image-loader hook. It does **not** establish that the FH1
project's plugin can safely add a second hook at the same entry point. The
existing DashLaunch hook owns that function entry, and blindly overwriting it
could break DashLaunch or conflict with other plugins.

## Evidence: title-start hooks are post-import

The public XPatch360 source documents its `XexStartExecutable` early-patching
hook as running only after the title XEX, title update, and imports are loaded.
That hook is useful for modifying a loaded title before its main thread starts,
but it cannot populate an XAM export slot needed to complete the title's
initial import binding.

Source:
- https://github.com/bobber360/XPatch360/blob/main/plugin/main.cpp

Therefore `XexStartExecutable` is explicitly ruled out as the mechanism for
repairing a missing import that prevents the title from loading.

## Previous loader-hook decision (superseded by startup-overlay research)

| Candidate point | Evidence | Can it repair a missing initial import? | Decision |
|---|---|---|---|
| DashLaunch plugin process attach | Runs during startup while XAM is already available | Potentially yes, by preparing XAM exports before later title loads | Preferred research route; export-table access/protection still unverified |
| `XexStartExecutable` | Public hook documentation says title imports are already loaded | No | Reject for missing-import repair |
| DashLaunch's internal `XexpLoadImage` hook | DashLaunch owns a single-subscriber detour | Not needed if a startup overlay is installed earlier | Do not add a second detour; callback only if startup overlay proves impossible |
| Post-load module export overlay | Requires module already loaded | No, if initial binding failed | Reject as sole missing-import solution |

## New route to investigate: pre-title XAM export overlay at plugin startup

The startup ordering above exposes a simpler possibility than a second
XexpLoadImage hook. DashLaunch's own launchStartup runs during its DLL
process attach and calls XAM APIs, including XamUpdateGetCurrentSystemVersion,
before the first-run path loads configured plugins. The first-run path then
loads each configured plugin with XexLoadImage from inside the DashLaunch
loader wrapper, before that wrapper calls its saved original loader for the
dashboard image.

This means the XAM module is already available when DashLaunch begins loading
plugins: DashLaunch itself has already resolved and is executing XAM imports.
A resident plugin's process-attach routine can therefore potentially:

1. obtain the already-loaded xam.xex module handle;
2. locate and validate its export table;
3. fill only independently verified empty ordinal slots with resident shim
   entry points;
4. leave the overlay in place before the user later launches FH1.

If this ordering is confirmed for the installed DashLaunch build, this design
does not require a second detour, a callback into DashLaunch's private
trampoline, or interception of the retail import-binding routine. The loader
would simply see the prepared XAM export table when FH1 is loaded later.

### What the source establishes

- DllMain(DLL_PROCESS_ATTACH) calls launchStartup.
- launchStartup invokes XAM-dependent functions before plugin loading.
- XexHook is installed during startup.
- The first-run dashboard-load path calls loadPlugins before the saved
  original XexpLoadImage.
- loadPlugins calls XexLoadImage for each configured plugin.

Pinned source reviewed:
- https://github.com/XeFreedom/DashLaunch/blob/f57eca9ba6dbba15dbdb226059fa94ad0dfaee98/dll/launch.c
- https://github.com/XeFreedom/DashLaunch/blob/f57eca9ba6dbba15dbdb226059fa94ad0dfaee98/dll/hooks/XexHook.c

### What is not yet proven

- The user's installed DashLaunch binary matches the reviewed source closely
  enough for this exact startup ordering.
- The xam.xex export table is writable from a plugin's process-attach
  context, or which verified 9199 API can safely change its page protection.
- The live export-table layout and page protections match the reconstructed
  XAM image used by offline analysis.
- The resident plugin's code address can be represented safely as an XAM
  export-table relative target and remains resident for the title's lifetime.
- The user's existing plugin arrangement provides a way to load the
  compatibility module without replacing or changing the existing adapter
  plugin or launch.ini.

The existing XexGetModuleHandle("xam.xex") helper currently checks only
that the module handle is non-null; it deliberately does not dereference the
loader entry. The export-table parsing helper is host-tested, but no startup
overlay is enabled. The memory-protection helper ordinals and every candidate
API identity/ABI remain unverified. Therefore this is a promising integration
architecture, not permission to patch the live table yet.

### Updated architecture decision

The preferred integration research target is now a pre-title XAM export
overlay installed by an early resident plugin, not a second hook on
XexpLoadImage. The loader-hook research remains useful for understanding
module loads, but a loader callback may be unnecessary if the XAM table can be
prepared before any FH1 image is loaded.

No export slots are changed by the current plugin. The installer activation
gate remains disabled, the per-ordinal verification allowlist remains empty,
and no console test or launch.ini change is requested.

## Evidence still required

Before implementing any loader hook, recover and verify all of the following
from the actual retail 9199 image and its matching DashLaunch build:

1. The exact internal `XexpLoadImage` entry and its callers for the main
   executable path (not just the public `XexLoadImage` export).
2. Whether the routine resolves XAM imports before, during, or after the
   point a wrapper can safely run.
3. Whether the existing DashLaunch hook can be extended or chained without
   replacing its trampoline or conflicting with plugin hooks.
4. Whether XAM's loaded export table is writable at that point and remains
   stable until FH1 import binding completes.
5. Whether the title's main executable and the two facade XEX modules pass
   through the same relevant loader path.

The public DashLaunch implementation is a reverse-engineering reference and
not proof that its current source exactly matches the user's installed
DashLaunch binary. The user must keep the existing xadapter plugin and
launch.ini unchanged; this research does not request configuration changes,
console tests, or any hook installation.

## Implementation boundary

No addresses, patch bytes, detours, or loader-hook code are approved by this
document. The export overlay and candidate shims remain inert. The installer
gate stays disabled, and the per-ordinal retail identity allowlist stays
empty. This finding improves the loader architecture hypothesis but does not
make a compatibility patch installable.


## Follow-up: module coverage and hook-chain constraints

A closer read of the public DashLaunch implementation sharpens two points.

### What the three FH1 images tell us

| FH1 image | Public evidence for reaching the image loader | What is still unproven |
|---|---|---|
| `default.xex` | It is the title's primary executable and therefore enters through the system title-image load/start path. XPatch360's description of `XexStartExecutable` places that later start hook after the title image and imports have loaded. | The exact retail-9199 caller chain from title launch into `XexpLoadImage` has not been recovered from the target kernel/XAM image. |
| `XMediaFacade_default.xex` | The FH1 import audit records `XexLoadImage` in the main title's kernel imports, and the public FH1 source describes the media facade being loaded as a separate image. DashLaunch locates its internal loader hook by following the kernel's `XexLoadImage` ordinal-409 import. | The exact callsite and whether this facade load takes the same internal branch on the user's installed 9199 build remain unverified. |
| `SpeechFacade_default.xex` | Same public evidence: the main title loads a separate speech facade, and the audited main image imports `XexLoadImage`. | Its exact callsite and per-load ordering relative to XAM import resolution remain unverified. |

The strongest defensible conclusion is that all three are expected to be
processed as XEX image loads, and the two facade loads have a direct
`XexLoadImage` dependency in the audited title. A pre-title XAM export overlay
would cover all later FH1 image loads without depending on which internal
loader path each one uses. It is **not yet proven** that the plugin can safely
write the live XAM table at startup. In particular, the public sources do not establish whether the
title's initial executable path calls the same internal routine as the
facade's explicit `XexLoadImage` calls.

### Why a second independent detour is not safe chaining

DashLaunch's public `hookFunctionStart` implementation replaces the first
four instructions at the target entry with a jump to its hook. It copies the
four displaced instructions into a private save stub, relocates linked
branches where needed, and stores the original words in a caller-owned array.
The XEX hook then calls its private `XexpLoadImageSave` trampoline.

That design is a single-owner inline detour, not a published multi-subscriber
hook interface. The trampoline and hook state are private to DashLaunch's
XEX-hook translation unit. A second plugin that writes another detour at the
same entry would overwrite the DashLaunch branch or create an ordering-
dependent trampoline chain. Neither outcome is approved.

A safe integration therefore needs one of these forms, in descending order
of confidence:

1. **DashLaunch-side cooperation:** add a documented pre-load callback to
   the existing `XexpLoadImageHook`, with a defined callback ABI, lifetime,
   reentrancy rules, and a guaranteed call position before the original
   loader begins import resolution.
2. **A supported hook-chain facility:** use an existing, verified dispatcher
   that owns the entry and explicitly chains callbacks. No such facility has
   been identified in the reviewed public source.
3. **A separately verified kernel loader extension point:** only if exact
   9199 disassembly proves it is distinct from the DashLaunch-owned entry,
   runs before import binding, and can be installed without racing or
   replacing existing hooks.

The project must not implement option 2 or 3 by guessing at function
addresses, copying DashLaunch's trampoline, or patching the entry a second
time. The existing `Usb:\\Apps\\xadapter\\xa.xex` plugin and
`launch.ini` remain untouched; this research requires no console test or
configuration change.

### Updated conclusion

- **Loader order:** partially constrained by source-level evidence, not yet
  proven for retail 9199. DashLaunch's wrapper performs its pre-load work
  before calling its saved original; the original's internal import-binding
  sequence is still unknown.
- **Module coverage:** both facade modules have a documented explicit
  `XexLoadImage` route; the main executable's exact route still needs
  target-build confirmation. A common path is plausible, not certified.
- **Safe chaining:** no plugin-to-plugin chain API is visible in the reviewed
  DashLaunch hook implementation. The current safe decision is to require
  DashLaunch cooperation or a separately proven extension point, and to
  reject a second blind inline detour.

No hook code, export-slot writes, installer activation, or per-ordinal approvals
result from this analysis.


## Source-level refinement: where DashLaunch's callback actually runs

The pinned public DashLaunch source reviewed for this pass is commit
`f57eca9ba6dbba15dbdb226059fa94ad0dfaee98`.

Its control flow is more specific than the broad "pre-load hook" description:

1. `launchStartup` calls `XexHook()` during DashLaunch DLL process attach.
2. `XexHook()` finds the internal `XexpLoadImage` target by following the
   kernel's `XexLoadImage` import (ordinal 409), then installs the entry
   detour.
3. During the first dashboard image load, `XexpLoadImageHook` detects the
   dashboard and calls `firstRunTasks` **before** calling its saved original
   `XexpLoadImage`.
4. `firstRunTasks` parses the launch configuration and calls
   `loadPlugins()`; each configured plugin is loaded with `XexLoadImage`.
   Thus the DashLaunch hook is active before the configured plugin images are
   loaded.
5. For a later non-dashboard image, the reviewed wrapper does not call
   `firstRunTasks`; it proceeds directly to its saved original loader call.
   The public wrapper has no general registered callback list for plugins.

This confirms the ordering of DashLaunch's own startup work and plugin loading.
It does **not** show that a third-party plugin can insert a callback before
the original loader's import binding. The pre-original code path is private
DashLaunch logic, and the original loader's internal sequence remains opaque
in this source.

### Revised integration conclusion

A normal resident DashLaunch plugin is loaded early enough to observe that
DashLaunch already owns the `XexpLoadImage` entry, but not early enough to
claim ownership of that hook or its private trampoline. The source offers no
documented extension point for a plugin callback. Therefore the preferred
architecture is now explicitly **a DashLaunch-cooperative callback or patch
to the existing DashLaunch hook**, not a second plugin detour.

The callback contract would need to specify:
- invocation before the original loader begins binding imports;
- the image identity/path and load context supplied to the callback;
- safe behavior for nested/reentrant image loads (DashLaunch itself loads
  plugins from inside its loader hook);
- callback lifetime and error handling;
- preservation of DashLaunch's existing saved-original call and post-load
  behavior.

The reentrancy point is important: plugin loading occurs inside the first
dashboard load's hook. A callback design must not recursively try to install
the FH1 overlay while unrelated startup plugins are still loading.

### Remaining target-build proof

The DashLaunch source is pinned and its 9199 support is documented, but the
user's installed DashLaunch binary has not been matched byte-for-byte to this
source revision. Also still required from the exact retail 9199 kernel:
- disassembly/call graph from the public `XexLoadImage` entry to the
  `XexpLoadImage` hook target;
- confirmation whether initial title executable loading follows that same
  target, rather than a separate executable-start path;
- confirmation whether the facade `XexLoadImage` calls reach that target;
- the exact import-binding point inside the original loader, relative to any
  safe callback position.

No addresses or hook instructions are inferred from this source review. No
second detour is proposed, and the installer remains disabled.


## Emulator comparison: import binding occurs in the image-load continuation

A separate read of Xenia's current `src/xenia/cpu/xex_module.cc` provides a
useful comparison point, but **not a retail-9199 implementation**.

In Xenia:
- `XexModule::Load` reads the XEX header/security data and image, then returns
  with a comment that the caller must invoke `LoadContinue`.
- `XexModule::LoadContinue` parses the PE headers and then walks the XEX
  import-library records.
- For each import record, `SetupLibraryImports` looks up the export by
  ordinal and rewrites the variable slot or function thunk. The source also
  preserves import-library ID/version/minimum-version metadata in its
  `ImportLibrary` structure.

This establishes the ordering in Xenia's emulator: the image has been loaded
into memory before import records are resolved, and import binding is part of
the continuation before the module is considered ready for normal use.
It does **not** establish the retail kernel's order, nor does it show that
retail 9199 exposes an equivalent gap where a resident plugin can safely
rewrite XAM exports.

Source reviewed:
https://github.com/xenia-project/xenia/blob/master/src/xenia/cpu/xex_module.cc

### Why this does not close the hook question

DashLaunch's `XexpLoadImageHook` calls its saved original loader after its
own pre-load work. The Xenia sequence suggests that import resolution is
within the original image-load operation, but Xenia is a reimplementation
with its own split `Load` / `LoadContinue` design. We cannot transplant
that internal ordering onto the retail kernel.

The decisive missing evidence remains a retail-9199 disassembly/call graph
that locates:
1. image mapping/decryption completion;
2. export-library lookup and ordinal binding;
3. the first point at which the loader can safely call a pre-binding
   extension without recursion or racing other loads.

Until that sequence is recovered, the callback position is a design
requirement, not a proven address or install point. No code or patch records
were generated from the emulator comparison.


## Independent FH1 facade-load confirmation

The FH1 ReImagined source provides stronger evidence for the two facade
modules' public load API than the XEX manifest alone:

- `forza-recomp/src/kernel/module_resident.cpp` explicitly states that FH1
  loads `XMediaFacade_default.xex` and `SpeechFacade_default.xex` with
  `XexLoadImage`, and unloads/reloads them around online races.
- Its `XexUnloadImage` replacement identifies facade modules by name and
  keeps them resident on the last unload. This is a reimplementation-side
  workaround for its own module lifecycle, not evidence about the retail
  kernel's loader internals.
- The project's `docs/PROJECT.md` records the facade load addresses as
  `0x88000000` and `0x89000000`, respectively. Those are image load
  addresses in the documented game configuration, not loader function
  addresses and not proof of import-binding order.

This independently corroborates that both facades use the public
`XexLoadImage` API at runtime. It still does not prove that the retail
implementation of that API routes through the same internal `XexpLoadImage`
entry detoured by DashLaunch, nor where import binding occurs relative to that
entry. The main executable's initial title-launch path remains a separate
unresolved question.

Source reviewed:
https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/e4623edbcbe3a245c1305a1afc55373295368aad/forza-recomp/src/kernel/module_resident.cpp
https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/e4623edbcbe3a245c1305a1afc55373295368aad/docs/PROJECT.md
