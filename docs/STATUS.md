# Evidence and status ledger

Last updated: 2026-12-07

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

### Retail 9199 loader patch locations

The public XeBuild 9199 assembly source contains the following patch sites:

| Address | Purpose | Proposed replacement |
|---|---|---|
| `0x800785E4` | Media flags check path | Branch over the check |
| `0x800785E8` | XEX minimum-version check | Three PPC NOPs |
| `0x800791C8` | Import-library version mismatch path | `li r3, 0` |

Cross-reference sources:
- https://github.com/cOzInABox/XeBuild/blob/main/patches/9199/patches_kernel_9199.S
- https://github.com/mitchellwaite/xbox360_xebuild_patches/blob/main/src/KHV/9199/inc/khv_9199.S
- https://github.com/dotprofile/zero-fuse-xebuild-patches/blob/main/9199-devgl.asm

These are boot-time kernel patch records in XeBuild's patch workflow, not a ready-made retail plugin. Applying them to a system that already has the same patches is redundant. The media-flags patch is not needed for a launch from the original retail disc.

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

A standalone runtime probe has been built successfully as an Xbox 360 XEX in CI using the pinned Xenon Forge toolchain. Latest successful build: [workflow run 47699612960](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47699612960), commit `ddaf277cfd35ba3eaa5881ac535ed79925645f2e`. Artifact `fh1-9199-compat-pretest` (ID `16008427036`, expires 2027-03-06) contains a 98,304-byte probe XEX, its parser audit JSON, and the 48-byte loader-patch records. Probe SHA-256: `143d9cd0791502b3040cbc016701aca587c1e66fb2e5864b6bacd50b73585dc1`. The audit JSON describes the diagnostic probe title, not FH1. It reads each loaded module's XEX2 security-info export-table pointer, validates the export-table bounds against the module image, and distinguishes occupied slots from zero slots and ordinals outside the table range. For occupied slots it cross-checks the reconstructed address against `XexGetProcedureAddress`. It reports results through XAM notifications. It separately checks the two
kernel page-protection support candidates (`MmQueryAddressProtect` and
`MmSetAddressProtect`), XAM `RtlSetLastError`, and the current protection flags
on the XAM export-table pages. These are prerequisites for a possible resident
export-overlay installer.
The candidate list is provisional and is not the game's import list.

Build and parser evidence:
- Workflow: https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47699612960
- Artifact: `fh1-9199-compat-pretest`, ID `16008427036`; ZIP size 8,641 bytes (probe XEX, JSON audit report, and loader patch records)
- Probe XEX size: 98,304 bytes
- Probe XEX SHA-256: `143d9cd0791502b3040cbc016701aca587c1e66fb2e5864b6bacd50b73585dc1`
- Loader patch fragment SHA-256: `1d18b6bcaba06daaf3f59b13ae6f5ce7ce89f6cf2879b6ac876498a315ebfcdf`
- The parser self-test passed against the generated probe XEX and decoded 4 imports; all record types and IAT/thunk ordinal pairs validated.
- The exact-import compatibility planner is implemented and its synthetic tests pass in CI. It consumes a local FH1 import report plus captured probe output; it does not apply patches. At present, it approves no shim actions because export identities and ABI contracts are unverified.
- Console probe attempts were made but failed to produce a usable capture; see the current status above.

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

The project will not globally report 17559 on a real 9199 kernel. A reported version does not add exports, and public 9199-target plugin code demonstrates that plugins may select different hard-coded addresses for 9199 versus 17559. The chosen design preserves the actual kernel version and targets the XEX loader gates plus only verified missing APIs. See [COMPATIBILITY_ARCHITECTURE.md](COMPATIBILITY_ARCHITECTURE.md).

## Unverified / open questions

- Call-site-level analysis linking each missing import to actual FH1 execution paths, including cold-start dependencies.
- A safe, non-risky way to validate runtime export resolution on the target 9199 console; the previous probe builds are not to be re-tested.
- Whether a safe pre-resolution compatibility export layer can be installed before FH1's imports are bound. The repository has tested helpers to fill an existing empty slot or replace an occupied slot while returning its previous relative address, but no resident launcher/plugin that locates and patches XAM at the required time.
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
