# Implementation plan

## Phase 1 — establish exact inputs

1. Extract the three XEX modules from the user's own disc locally.
2. Record SHA-256, XEX version, media ID, security/load address, import library names, versions, and minimum versions.
3. Extract each import thunk's ordinal and preserve module/library association.
4. Keep copyrighted XEX files out of this repository; commit only text manifests and hashes if the user chooses to share them.

## Phase 2 — establish exact 9199 exports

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

## Phase 4 — loader architecture

Determine whether 9199 resolves imports through export table bounds and whether a compatibility export can be exposed before game import binding. Preserve module identity and version semantics unless exact loader analysis proves a safe alternative.

A post-load IAT patch is insufficient if the stock loader rejects the module before entry point execution.

## Phase 5 — shims

Only implement shims after the exact missing-import list is known. Each shim needs:
- verified calling convention and signature;
- defined success/failure behaviour;
- structure size/version handling;
- thread-safety and lifetime rules;
- test coverage for callers.

Do not return unconditional success from unknown APIs. For optional Kinect/online functions, implement only behaviour justified by the game's observed call paths.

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
