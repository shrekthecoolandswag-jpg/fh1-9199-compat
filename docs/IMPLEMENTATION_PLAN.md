# Implementation plan

## Phase 1 — establish exact inputs

1. Use public FH1 reverse-engineering evidence to identify the documented modules, API paths, and known import candidates.
2. Record the known disc-revision mismatch: the public Pinyon Shift analysis uses USA MS-2505 version 0.0.0.10 (media ID 2DC7007B), while the previously documented Europe/Asia disc is version 0.0.0.7 (media ID 2B7A1346).
3. The supplied three XEX modules have been locally audited; their import records and IAT/thunk ordinal pairs were structurally valid. Their hashes are recorded in the project research notes. Do not assume those inputs identify every regional/revision variant.
4. The exact unique-import manifest was generated from those three audited modules and used for offline export-table comparison. The raw copyrighted XEX files and full local audit output are not committed.
5. Do not treat the public candidate list as the exact import manifest for a different disc revision.

## Phase 2 — establish exact 9199 exports

Current progress: the kernel 9199 export inventory has been analyzed against a source binary hash. The XAM 2.0.9199.0 inventory is provisional: its recorded source hash has no committed derivation tying it to the supplied base XAM XEX, and the user's retail-key first-block decryption did not match the header
digest. The archived decoder tries both retail and devkit keys, but the
devkit-key result has not been checked against this file. The standalone probe builds in CI and has been run on the console, but earlier attempts ended in console failures and did not produce an accepted complete runtime inventory. No further console probe run is planned. Offline slot presence is not runtime resolver proof or API identity proof.

Preferred evidence order:

1. Exact retail 9199 kernel/XAM binaries with provenance and hashes, if publicly available.
2. Cross-check against 9199-target plugin sources and exact 9199 symbol/export maps.
3. A safe target-side capture only if it can be obtained without repeating the failed probe runs. No further console probe run is currently planned.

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

## Phase 4 — loader architecture

Determine whether a resident DashLaunch plugin can prepare the already-loaded XAM export table during startup, before FH1 is launched. Public DashLaunch source shows its own startup code uses XAM before loading configured plugins, making this a plausible pre-title overlay path. Verify the installed DashLaunch build, live XAM table layout/protection, wrapper address encoding, and module residency. The user's existing adapter plugin and `launch.ini` must remain unchanged, so do not assume a second configured DashLaunch plugin can be added; a viable integration path must respect that constraint. Do not assume a detour on the public `XexGetProcedureAddress` export intercepts the loader. A second detour on DashLaunch's private XexpLoadImage hook is not planned. Preserve module identity and the real kernel version; do not globally spoof 17559. See [the compatibility architecture](COMPATIBILITY_ARCHITECTURE.md).

A post-load IAT patch is insufficient if the stock loader rejects the module before entry point execution.

## Phase 5 — shims

Candidate shim code exists, but none of its API contracts is approved for
retail 9199.

- `XamNuiGetDeviceStatus`: Xenia confirms a 24-byte status structure with its
  status field at offset 12 and a no-device state. FH1 ReImagined documents a
  return value of `0xC0050006`, while the inspected Xenia stub is void and does
  not explicitly set r3. The retail return-register contract is unresolved.
- `XamXStudioRequest`: FH1 ReImagined documents request `0x1003` polling and
  an unanswered request with r3 preserved. This is reference behavior, not a
  verified retail-9199 ABI.
- XAM app `0xFE`, message `0x2B003`: FH1 ReImagined documents a success
  response for this exact pair and forwarding of unrelated messages. The
  retail XMsg entry-point signatures and overlapped completion semantics remain
  unverified.
- `XamVoiceIsActiveProcess`, `XamVoiceCreate`, `XamVoiceClose`, and
  `XamVoiceHeadsetPresent`: these follow published Xenia no-voice stubs only;
  retail identity, ABI, and title-specific expectations remain unverified.

These helpers have host tests and synthetic self-tests, but are not installed
into XAM. Do not add `XamVoiceSubmitPacket`, `XamVoiceGetMicArrayStatus`, or
other speculative APIs until their exact ABI and semantics are verified.
Final shim selection depends on the exact FH1 import manifest, retail-9199
export identity evidence, and a proven pre-title startup-overlay path.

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
