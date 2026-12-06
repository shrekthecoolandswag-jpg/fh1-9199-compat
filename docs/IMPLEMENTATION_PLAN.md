# Implementation plan

## Phase 1 — establish exact inputs

1. Use public FH1 reverse-engineering evidence to identify the documented modules, API paths, and known import candidates.
2. Record the known disc-revision mismatch: the public Pinyon Shift analysis uses USA MS-2505 version 0.0.0.10 (media ID 2DC7007B), while the previously documented Europe/Asia disc is version 0.0.0.7 (media ID 2B7A1346).
3. Keep `tools/xex_import_audit.py` as the local-only path for an exact module manifest if the relevant XEX files become available in a local analysis environment. Do not require the user to upload copyrighted executables.
4. Use `tools/generate_probe_imports.py` on the local audit report to replace the probe's provisional candidate header with the exact unique imports from the audited three-module set.
5. Do not treat the public candidate list as the exact import manifest for the user's disc revision.

## Phase 2 — establish exact 9199 exports

Current progress: the standalone probe now builds successfully as an Xbox 360 XEX in CI. Its physical-console run remains outstanding; until then, there is no exact 9199 export inventory.

Preferred evidence order:

1. Exact retail 9199 kernel/XAM binaries with provenance and hashes, if publicly available.
2. A read-only runtime probe on the target console using documented resolver APIs.
3. Cross-check against 9199-target plugin sources and exact 9199 symbol/export maps.

Do not infer missing exports from a 17559, 17489, 12611, or emulator table.

## Phase 3 — classify imports

For each imported ordinal, record:
- importing XEX module;
- import library;
- ordinal;
- export name (only when supported by a matching-build source);
- exact 9199 presence evidence;
- call sites / use path if known;
- confidence level.

Classify as present, absent, unresolved, or not applicable. Do not mark an import absent merely because a later-build map labels it as a new API.

## Phase 4 — pre-import integration

A resident system-module entrypoint now exists at `plugin/fh1_compat_plugin.c`. Its `DllMain` starts a system worker; the worker locates the loaded kernel and XAM modules, validates their export tables, resolves the page-protection support APIs, obtains resident wrapper addresses, and calls `FH1InstallBeforeImportResolution`. CI builds the plugin XEX at `0x91c00000` and audits its imports and load address.

The plugin remains deliberately disarmed while `FH1_IMPORT_MANIFEST_EXACT` is false. It still needs a boot-time system-plugin loader configuration and physical-console proof that it loads and completes before FH1 import binding. A detour on public `XexGetProcedureAddress` is not presumed to intercept internal loader binding; the design instead pre-populates XAM export slots before launching the title. Preserve module identity and the real kernel version; do not globally spoof 17559. See [the compatibility architecture](COMPATIBILITY_ARCHITECTURE.md) and [pre-import integration contract](PRELOAD_INTEGRATION.md).

A post-load IAT patch is insufficient if the stock loader rejects the module before entry point execution.

## Phase 5 — shims

Source-backed candidate shims now exist for the confirmed FH1 no-device paths:
- `XamNuiGetDeviceStatus` zeroes the 24-byte status structure and returns the
  documented no-device result;
- `XamXStudioRequest` leaves the output untouched and preserves the request
  value in the return register;
- XAM app `0xFE`, message `0x2B003` succeeds through synchronous and immediate
  overlapped XMsg entry points, while unrelated messages are forwarded.

These helpers have host tests and a synthetic in-title self-test, but are not
installed into XAM. The four voice stubs (`XamVoiceIsActiveProcess`,
`XamVoiceCreate`, `XamVoiceClose`, and `XamVoiceHeadsetPresent`) follow the
published Xenia no-voice contracts. Do not add `XamVoiceSubmitPacket`,
`XamVoiceGetMicArrayStatus`, or other speculative APIs until their exact ABI and
semantics are verified. Final shim selection depends on the verified FH1 import
manifest and retail-9199 export inventory.

Every integrated shim needs:
- verified calling convention and signature;
- defined success/failure behaviour;
- structure size/version handling;
- thread-safety and lifetime rules;
- test coverage for callers.

Do not return unconditional success from unknown APIs. Candidate no-device shims now cover the documented NUI, XStudio, one XAM app-message path, and Xenia's voice no-device stubs. Keep them isolated and do not install them until the exact import manifest and retail-9199 export slots justify each mapping. For optional Kinect/online functions, implement only behaviour justified by the game's observed call paths.

## Phase 6 — test

Test separately:
- loader acceptance;
- title boot;
- menu navigation;
- offline single-player;
- controller input and Guide return;
- audio;
- save creation/load;
- race/replay/gameplay;
- graceful exit and dashboard return.

Record console model, NAND/kernel build, game disc region/revision, patch commit, and test outcome. Never label an untested build as compatible.
