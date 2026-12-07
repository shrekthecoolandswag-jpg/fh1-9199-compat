# Evidence and status ledger

Last updated: 2026-12-07

Recent CI and cleanup commits are recorded below. The fixed-address loader patch source, generator, and tests have now been removed; the static workflow is being updated to match. The legacy notification probe remains retired and is not published.

## Current six-part fix status

The local FH1 import audit has been completed for the three supplied modules.
It validated 421 import records: 239 unique xboxkrnl ordinals and 182 unique
XAM ordinals. The reconstructed retail-9199 XAM export inventory and the
9199 kernel export inventory have also been compared against those imports.
This is an inventory comparison only: occupied ordinal slots do not prove
historical API identity, ABI, or behavior.

The comparison found 54 unique imported ordinals without a populated matching
slot in the inventories (22 kernel and 32 XAM). These are candidates for
call-site and semantic analysis, not a list of APIs that can safely be shimmed.
The kernel export table is ordinal-only, and the XAM slot inventory likewise
does not by itself establish the function identity for every occupied slot.

The compatibility planner now deliberately treats every occupied-but-
unidentified slot as uncovered. Its approved XAM shim and XMsg wrapper
registries are empty pending exact 9199 identity, signature, and behavior
evidence. The installer remains fail-closed; no compatibility shim is enabled.

Static CI passed on commit
[eb1fec9](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/commit/eb1fec91bc4a19f903ef2f438cb63fee0e1d0986)
(workflow [47729193370](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47729193370)).
This validates host-side tests, not console compatibility.

Earlier console probe attempts did not produce a usable validation capture:
probe #141 caused a DashLaunch fatal/black-screen failure, and probe #144
ended with the console powering off. Do not repeat those tests or treat either
result as proof of FH1 compatibility. No further console tests are planned
until a non-risky validation path is established.

## Confirmed source findings

### Loader patch research boundary

Public XeBuild 9199 sources contain boot-time kernel patch records related to
XEX media flags, minimum-version checks, and import-library version handling.
Those records are not a resident-plugin implementation, do not establish the
retail loader's complete import-binding sequence, and are not approved
installation instructions. The executable assembly fragment, fixed-address record generator, and
associated generator tests have been removed from the repository. The
remaining addresses are research notes only; do not reconstruct or apply them
as a substitute for a verified pre-import integration point.

### Game modules

The documented FH1 executable set includes:
- `default.xex`
- `XMediaFacade_default.xex`
- `SpeechFacade_default.xex`

Title ID: `4D5309C9`.

Public reverse-engineering projects describe NUI/Kinect and voice code paths. That is a warning not to assume all such imports are unused during single-player.

### Import ordinal decoding

The repo now includes `tools/xex_import_audit.py`. It uses `xex2ool` to obtain the ordered XEX import-record addresses and extract the decompressed PE image. It then reads the big-endian import descriptors at the corresponding virtual addresses.

The descriptor interpretation is cross-checked against Xenia's XEX loader source: top byte = record type; low 16 bits = ordinal. Type 0 records create IAT imports; a following type 1 record with the same ordinal supplies a function thunk. Variable imports may have only type 0, so record counts need not be even. CI validates this parser against a generated XEX as well as synthetic variable/function cases.

The audit was run against the three supplied FH1 modules. All import record types and IAT/thunk ordinal matches validated. This is structural import evidence, not proof of runtime usage or compatibility.

### Export resolution

XEX import binding depends on module export tables and ordinal resolution. A generic later-build ordinal list is not proof of what retail 9199 exports. A runtime query/probe or exact matching 9199 module is needed.

A documented 9199 example: a 9199-target plugin reports that kernel ordinal 745 (`UsbdIsDeviceAuthenticated`) is not publicly exported on 9199; it uses a private 9199 address instead. This illustrates why export presence must be checked per build.

A standalone diagnostic XEX has been built in CI with the pinned
Xenon Forge toolchain. The legacy probe build workflow is retained only as a host-side compile/parser
check; it no longer publishes a downloadable probe artifact. The old
fixed-address loader-patch generator and source have been removed entirely. The probe's earlier
runtime reporting design used XAM notifications and is not the user's
requested USB-file logging implementation.

The old probe must not be treated as an instruction to repeat the failed
console attempts. Probe #141 caused a DashLaunch fatal/black-screen failure
and probe #144 ended with the console powering off. No further console probe
runs are planned. The USB file logger is implemented and has passed pinned-toolchain cross-
compilation. The generated diagnostic XEX's import audit confirmed kernel
ordinals 0x00CF (NtClose), 0x00D2 (NtCreateFile), and 0x00FF (NtWriteFile).
This verifies the logger's linked imports and build structure, not the
Mass0-to-Usb drive mapping or runtime file writes. No console test is requested
or planned. A successful XEX build or parser
self-audit is host-side build evidence only, not retail-console compatibility
evidence.

The exact-import compatibility planner is implemented and its synthetic tests
pass in CI. It consumes a local FH1 import report plus captured probe output;
it does not apply patches. At present, it approves no shim actions because
export identities, ABI contracts, and the pre-title startup-overlay path are
unverified.

## Candidate shim implementation

The repository contains host-tested candidate helper implementations for public-source FH1 paths. These are research candidates only; they are not approved retail-9199 shims:
- `XamNuiGetDeviceStatus`: zero the 24-byte status structure and return
  `0xC0050006` (no Kinect);
- `XamXStudioRequest`: leave the output untouched and preserve the request value
  in the return register;
- XAM app `0xFE`, message `0x2B003`: return success through
  `XMsgSystemProcessCall`, `XMsgInProcessCall`, and immediate overlapped
  `XMsgStartIORequest[Ex]`, while forwarding unrelated messages.

The voice stubs now match the public Xenia contracts: `XamVoiceIsActiveProcess`
returns 0, `XamVoiceCreate` clears its output and returns access denied, and
`XamVoiceClose` / `XamVoiceHeadsetPresent` return 0. `XamVoiceSubmitPacket` and
`XamVoiceGetMicArrayStatus` remain probe-only because their no-device contracts
are not established. Host unit tests pass in CI, and the Xbox 360 probe includes
an in-title self-test of the implemented helpers. The helpers are not yet
installed into the 9199 XAM export table.

## Version-spoof decision

The project will not globally report 17559 on a real 9199 kernel. A reported version does not add exports, and public 9199-target plugin code demonstrates that plugins may select different hard-coded addresses for 9199 versus 17559. The project will preserve the actual kernel version. No loader-gate patch or API shim is currently approved. See [COMPATIBILITY_ARCHITECTURE.md](COMPATIBILITY_ARCHITECTURE.md).

## Unverified / open questions

- Call-site-level analysis linking each missing import to actual FH1 execution paths, including cold-start dependencies.
- A safe, non-risky way to validate runtime export resolution on the target 9199 console; the previous probe builds are not to be re-tested.
- Whether a resident DashLaunch plugin can prepare the already-loaded XAM export table during startup, before FH1 is launched. Public DashLaunch source indicates its own startup code uses XAM before loading configured plugins, making this a plausible route. Live table access, page protection, wrapper residency, and the user's installed DashLaunch build remain unverified.
- Signatures and semantic contracts for each missing API.
- Runtime behaviour of any proposed shim.
- Cold launch, gameplay, save/load, audio, input, and dashboard-return behaviour.

## Important non-conclusions

- Bypassing XEX version checks does not implement newer APIs.
- A successful compilation does not establish compatibility.
- The 17489 XDK recovery and 17559 version spoof are not substitutes for a retail 9199 export inventory.
- Kinect dashboard chronology is useful context, not proof that each individual XAM ordinal is absent.
- The runtime probe's candidate ordinals are not confirmed FH1 imports.


## Installer fail-closed hardening

A review of the C installer found an important future-proofing gap: if its
source-level activation switch were ever changed, populated XAM slots could
previously pass through the planner without an explicit per-ordinal identity
approval. Slot occupancy alone is not enough to establish the imported API.

The installer now has a distinct `FH1_INSTALL_UNVERIFIED_XAM_IMPORT` result
and an explicit per-ordinal verification allowlist. That allowlist currently
returns false for every ordinal, so even after the top-level source gate is
eventually reconsidered, no XAM import can be treated as verified until its
retail-9199 identity and ABI evidence is deliberately added. The activation
gate remains disabled.

This is a safety hardening change, not a compatibility milestone: it does not
resolve any additional FH1 imports, install a shim, or change console behavior.


## Import-library metadata evidence boundary

XEX import-library records carry an ID, version, minimum version, and
ordinal-import list. These values should be preserved in the FH1 audit, but
the public references reviewed do not prove that retail kernel 9199 rejects
imports using a particular ID/version comparison.

Xenia's public `SetupLibraryImports` path stores those metadata values and
then resolves individual imports by module name and ordinal; it does not
visibly compare the stored metadata before resolving the imports. This is
Xenia implementation evidence only, not proof of retail 9199 behavior:
https://github.com/xenia-project/xenia/blob/master/src/xenia/cpu/xex_module.cc

The Xenon Forge XEX toolchain documentation describes XEX construction and
ordinal linking, not a recovered retail 9199 import-loader implementation:
https://github.com/landaire/xenon-forge#xex-link

Therefore, whether retail 9199 validates import-library ID/version metadata
remains open. Preserve the metadata, recover the target loader path, and only
then decide whether the existing version-mismatch patch is relevant. No
installer gate or shim approval changes from this research.


## Three priority API dossiers

Reference-level dossiers for `XamNuiGetDeviceStatus`, `XamXStudioRequest`,
and `XamVoiceIsActiveProcess` are now recorded in
[`PRIORITY_XAM_API_DOSSIERS.md`](PRIORITY_XAM_API_DOSSIERS.md). They consolidate
the FH1 ReImagined and Xenia behavior evidence, the reconstructed 9199 empty
slot for each candidate, and the remaining ABI/identity gaps.

This closes the documentation pass for these three candidates only. It does
**not** close their retail-9199 API verification: all three remain unapproved,
the per-ordinal allowlist remains empty, and no shim is installed.


## Three populated voice-slot dossiers

The next three voice candidates are documented in
[`VOICE_POPULATED_SLOT_DOSSIERS.md`](VOICE_POPULATED_SLOT_DOSSIERS.md):
`XamVoiceCreate` (0x030C), `XamVoiceHeadsetPresent` (0x030D), and
`XamVoiceClose` (0x030F). All three are in the audited FH1 imports and have
populated slots in the reconstructed 9199 XAM table. Xenia provides
reference-level no-voice contracts, but retail 9199 export identity and ABI
remain unverified. These are identity checks, not newly discovered missing
exports; preserve their slots until exact identity is established.


## Remaining voice API evidence boundary

The remaining two voice candidates are documented in
[`VOICE_UNRESOLVED_API_DOSSIERS.md`](VOICE_UNRESOLVED_API_DOSSIERS.md):
`XamVoiceSubmitPacket` (0x030E) and `XamVoiceGetMicArrayStatus` (0x0318).
The reviewed Xenia voice implementation does not supply their contracts, and
the reviewed FH1 reference code does not establish their signatures or
no-device behavior. The former has a populated reconstructed 9199 slot; the
latter has an empty slot. Neither is approved for a shim.


## Full empty-XAM ordinal name triage

A new cross-reference,
[`EMPTY_XAM_ORDINAL_CROSS_REFERENCE.md`](EMPTY_XAM_ORDINAL_CROSS_REFERENCE.md),
maps all 32 empty FH1 XAM import ordinals against the public Xenia XAM table.
It separates NUI UI/camera/identity, voice/microphone, XLFS, profile, input,
and dashboard families. These names are public-map candidates only, not
retail-9199 identity proof. No shim approvals were added.


## Pre-import hook research update

[`PREIMPORT_LOADER_HOOK_RESEARCH.md`](PREIMPORT_LOADER_HOOK_RESEARCH.md)
records a concrete DashLaunch 9199-era loader-hook precedent: DashLaunch hooks
internal `XexpLoadImage` during startup and loads configured plugins after
installing that hook. Public XPatch360 documentation separately confirms
`XexStartExecutable` runs after title imports have already been loaded, so it
cannot repair a missing initial import.

The internal `XexpLoadImage` path is now the leading research candidate, not
an approved hook. Safe chaining with DashLaunch's existing hook, exact 9199
pre-resolution timing, and export-table stability remain unproven. No hook
code or patch bytes were added; installer remains disabled.


## Loader-path coverage and safe-chain review

A follow-up review of DashLaunch's public `XexpLoadImage` hook and
`hookFunctionStart` implementation is recorded in
[`PREIMPORT_LOADER_HOOK_RESEARCH.md`](PREIMPORT_LOADER_HOOK_RESEARCH.md).

The two FH1 facade modules are documented as separately loaded images, and
the audited main executable imports `XexLoadImage`; this supports a likely
shared `XexpLoadImage` path. The exact target-9199 call chain for each image,
especially the initial `default.xex` path, is not yet proven. DashLaunch's
hook replaces the loader entry with a single-owner detour and keeps its
original trampoline private. No public callback/chain interface was found in
the reviewed code, so a second plugin detour is explicitly rejected.

The next safe implementation prerequisite is either a cooperative callback
inside the existing DashLaunch hook or independent proof of a separate
pre-import extension point. The current xadapter plugin and launch.ini remain
untouched. No console test, hook code, or patch bytes were added. Installer
activation remains disabled and the retail-identity allowlist remains empty.


## DashLaunch callback-order refinement

The pinned public DashLaunch source review is now more precise in
[`PREIMPORT_LOADER_HOOK_RESEARCH.md`](PREIMPORT_LOADER_HOOK_RESEARCH.md).
DashLaunch installs its `XexpLoadImage` detour during startup, then its first
dashboard-load callback parses configuration and loads plugins before calling
the saved original loader. Later non-dashboard loads go directly to that
private saved-original trampoline; the reviewed source exposes no general
plugin callback list.

This means the existing plugin is loaded while DashLaunch already owns the
loader entry, but it does not gain a supported way to join the hook. A second
detour remains rejected. The leading design is a cooperative callback in the
existing DashLaunch hook, with explicit pre-import timing and reentrancy rules.
Exact retail-9199 loader binding order and coverage of the initial title
executable and both facades remain unproven. No console action, loader patch,
or installer activation was made.


## Loader-order comparison update

The DashLaunch hook-order refinement was checked by static CI on commit
[`6646699`](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/commit/6646699ceae36a4501b8761a87f244ffb6028eac);
workflow [47731255002](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47731255002)
completed successfully. This is repository structure/patch-fragment validation,
not a console or compatibility test.

A new comparison note in
[`PREIMPORT_LOADER_HOOK_RESEARCH.md`](PREIMPORT_LOADER_HOOK_RESEARCH.md)
records Xenia's split `XexModule::Load` / `LoadContinue` sequence: Xenia
resolves ordinal imports in `LoadContinue`, after image loading. This is
useful emulator evidence only. It does not prove retail 9199's internal
sequence or a safe resident-plugin interception point.

The exact retail loader disassembly/call graph is still the gating dependency.
The DashLaunch cooperative callback remains a design hypothesis, not an
implemented or proven install point. No compatibility code was activated.


## Latest loader research pass

The import-binding timing note was corrected to reflect Xenia's actual split
sequence: `XexModule::Load` loads the image, then `LoadContinue` parses
imports and calls `SetupLibraryImports` to resolve and rewrite ordinal
imports. This remains emulator evidence only. Static checks passed for the
documentation commit [`57a97c2`](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/commit/57a97c26ffb749eac04207dafb048caf58987514)
in workflow
[47731560710](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47731560710).
That workflow validates repository structure and synthetic host-side checks;
it is not a retail console test.

A further source review of FH1 ReImagined's `module_resident.cpp` confirms
that both `XMediaFacade_default.xex` and `SpeechFacade_default.xex` are
loaded at runtime through `XexLoadImage` and unloaded/reloaded around online
races. This supports the facade public-API path, but does not prove that retail
9199 routes those calls through DashLaunch's internal hook target or reveal
the import-binding point. See
[`PREIMPORT_LOADER_HOOK_RESEARCH.md`](PREIMPORT_LOADER_HOOK_RESEARCH.md).

The new facade-source note is commit
[`4a2c6fa`](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/commit/4a2c6fa12acb683b0459e221e3e8886f4de51df8);
its CI result is not yet known. Main executable initial-launch routing and
retail 9199 import-binding internals remain unresolved. Installer gate remains
closed; no console action is requested.


## Probe artifact safety cleanup

The probe build workflow no longer packages the generated 48-byte XeBuild
loader patch-record fragment. Those records contain fixed-address kernel
patch candidates that are not a recovered resident-plugin hook and are not an
approved installation artifact. The probe artifact is now limited to the
standalone diagnostic XEX and its parser self-audit. The runtime-probe notes
also clarify that the old probe design is not a request to repeat the previous
console attempts.

Static CI completed successfully for the preceding facade-source commit
[`4a2c6fa`](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/commit/4a2c6fa12acb683b0459e221e3e8886f4de51df8)
(workflow [47731613504](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47731613504))
and the follow-up evidence-ledger commit
[`eaf2a1c`](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/commit/eaf2a1c866c94c9512fbfda3611311f46c2fab94)
(workflow [47731639599](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47731639599)).
Both workflows run repository/static checks only.

The artifact cleanup is committed in
[`929c042`](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/commit/929c04239d44cce248ece7ac590a362d5bce9a83)
and
[`8827b3a`](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/commit/8827b3a95fe7f08a944cf73d840736c7e98a80aa).
The installer activation gate and empty per-ordinal allowlist remain
unchanged. No console action is requested.


## December 2026 repository cleanup

The old fixed-address loader patch fragment was removed from
`patches/9199/`, along with its record generator and tests. The public
XeBuild addresses are retained only as historical research notes in
`docs/LOADER_PATCH.md`. The static CI workflow no longer treats those
unverified records as required project artifacts.

The notification-based probe has been replaced in source by a USB file logger
and is not published as a downloadable artifact. No console run is requested
or planned. The logger's native USB mass-storage path is based on pinned SDK
interfaces and independent Xbox 360 plugin precedent, but still needs a
non-console way to confirm its device mapping. This cleanup does not resolve
any missing API or loader blocker.


## USB logger build verification

- USB logger implementation: `probe/usb_log.c` and `probe/usb_log.h`.
- Probe reporting no longer uses XAM notifications or DbgPrint.
- Host-side source contract tests passed in static workflow
  [47733537060](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47733537060).
- Pinned Xenon Forge cross-build and XEX import audit passed in workflow
  [47733433982](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47733433982).
- The generated diagnostic XEX was identified as an Xbox 360 executable
  (FX-14641) with SHA-256
  `c66b037b4bd95c76dd139098e123a77b64b43ceda9b7d256f95d3ff68b114c6f`.
  It contains the expected kernel imports: `NtClose` (0x00CF),
  `NtCreateFile` (0x00D2), and `NtWriteFile` (0x00FF). The parser reported
  six total imports and validated the XEX import-record structure.
- No downloadable XEX artifact is published, and no console run is requested.
  The USB device path's mapping to the user's `Usb:\\` alias and actual
  runtime file output remain unverified.


## Pre-title XAM overlay research update

A closer reading of the pinned public DashLaunch source identifies a simpler
integration route than hooking the internal image loader. DashLaunch's
DLL_PROCESS_ATTACH path calls launchStartup, which uses XAM APIs before
first-run plugin loading. Its XexpLoadImage hook then loads configured plugins
before calling the saved original loader for the dashboard. This means XAM is
already available when those plugins receive process attach.

A resident compatibility plugin could therefore potentially locate the live
xam.xex module and prepare its export table once at startup, before the user
later launches FH1. This would avoid a second detour on DashLaunch's private
XexpLoadImage hook and would cover the main executable and both facade loads.

This is now the preferred integration research path. It is not yet an
implemented or approved patch: live export-table page protection, module
entry parsing in plugin context, wrapper address encoding/residency, the
installed DashLaunch binary match, and the user's requirement to keep
launch.ini and the adapter plugin untouched still need resolution. No XAM
slots are written, no console test is requested, and the installer gate and
per-ordinal allowlist remain disabled. See
[pre-title overlay research](PREIMPORT_LOADER_HOOK_RESEARCH.md).


## Read-only startup diagnostic build

The DashLaunch startup diagnostic now performs a read-only parse of the live
XAM loader entry and export table during plugin process attach. It records
image base/size, export-table address, base ordinal, slot count, and empty-slot
count to the same USB log file used by the standalone probe. The plugin does
not change XAM export slots, page protections, or kernel/title memory.

- Pinned Xenon Forge cross-build and host-side safety tests passed in workflow
  [47735687734](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47735687734).
- Plugin XEX SHA-256:
  `6b5752a61a3fe0560da16222ded77db7e6f0bb4ce764bf1e9dbbece41ed83ca0`.
- Host-side source-contract tests passed in workflow
  [47735738070](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47735738070).
- The build workflow keeps the XEX inside CI; it does not publish a downloadable
  plugin artifact. No console run is requested or planned.

The startup inspector is not a compatibility patch. Its live loader-entry
parsing and USB device mapping remain unvalidated on the user's console. The
installer gate and per-ordinal verification allowlist remain disabled.
