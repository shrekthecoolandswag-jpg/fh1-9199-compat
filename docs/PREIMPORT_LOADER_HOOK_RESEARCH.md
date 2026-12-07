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

## Current loader-hook decision

| Candidate point | Evidence | Can it repair a missing initial import? | Decision |
|---|---|---|---|
| DashLaunch plugin process attach | Runs during startup, before later title launches | Not by itself; plugin attach is not the title import resolver | Too early in lifecycle, but no loader interception proven |
| `XexStartExecutable` | Public hook documentation says title imports are already loaded | No | Reject for missing-import repair |
| DashLaunch's internal `XexpLoadImage` hook | DashLaunch hooks it on 9199 and calls the original loader after its wrapper preamble | Plausible only if the preamble can safely modify XAM before import resolution | Best research lead; not approved |
| Post-load module export overlay | Requires module already loaded | No, if initial binding failed | Reject as sole missing-import solution |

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
