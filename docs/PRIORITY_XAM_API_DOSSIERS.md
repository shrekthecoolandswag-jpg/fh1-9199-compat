# Three priority XAM API dossiers

Scope: this records the strongest public-reference evidence for the first
three empty-slot candidates. "Reference contract" means behavior in public
FH1 ReImagined/Xenia sources. It is not a retail 9199 symbol, signature, or
calling-convention verification. The currently recorded XAM inventory has zero at each candidate ordinal,
but that inventory is provisional: its source image/decode has not been
reproduced from the supplied base XAM XEX. These ordinals are therefore
prioritization candidates, not confirmed empty retail-9199 slots.

## 1. XamNuiGetDeviceStatus — candidate ordinal 0x0885

**FH1 use:** the NUI/Kinect path queries device status.

**Reference structure:** Xenia defines `X_NUI_DEVICE_STATUS` as six big-endian
32-bit fields (24 bytes total), with the status field at byte offset 12.
Its implementation zeroes the structure and sets the status field to zero
(not connected).

**Return-register conflict:** FH1 ReImagined documents `0xC0050006` as the
no-device return in r3. It also notes that the SDK helper clears the structure
but does not explicitly set r3, which can leave the input pointer in r3.
Xenia's inspected implementation is a void-return stub and likewise does not
explicitly return `0xC0050006`.

**What is safe to conclude:** structure size/field offset are supported by the
Xenia implementation; the absent-device state is supported. The retail
function's return value and exact structure contract are unresolved. The
existing C candidate returns `0xC0050006`, so it must remain unapproved.

Sources:
- https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_nui.cc
- https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/main/forza-recomp/src/kernel/xam_nui.cpp
- https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_table.inc

## 2. XamXStudioRequest — candidate ordinal 0x0686

**FH1 use:** the speech facade polls request `0x1003` with an output pointer.
The FH1 ReImagined source describes this as a repeated poll (approximately
every 30 ms in its observed session) and intentionally leaves the request
unanswered.

**Reference return/output behavior:** that implementation leaves the output
buffer untouched and does not overwrite r3, so the request code remains in
the return register. The source says the SDK path behaves similarly.

**What is safe to conclude:** the call is an active polling path in the
reference implementation; it must not be dismissed as unused just because no
Kinect is connected. The public signature shape is two 32-bit arguments
(request, output pointer), but the retail 9199 ABI, exact output-buffer
semantics, and whether r3 preservation is required remain unverified. The
existing C candidate mirrors the reference behavior only.

Sources:
- https://github.com/FH1-Reimagined/ForzaHorizon1-ReImagined/blob/main/forza-recomp/src/kernel/xam_nui.cpp
- https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_table.inc

## 3. XamVoiceIsActiveProcess — candidate ordinal 0x0497

**FH1 use:** the speech facade imports this voice-related API.

**Reference behavior:** Xenia's implementation has no arguments and returns
zero, with a comment that this short-circuits voice handling. Its export table
maps the name to ordinal `0x0497`.

**What is safe to conclude:** zero is a documented Xenia no-voice behavior.
It does not establish that the retail function has no hidden state, that
FH1's retail call uses the same argument contract, or that returning zero is
correct on a physical console. No exact retail 9199 signature or ABI evidence
has been found.

Sources:
- https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_voice.cc
- https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_table.inc
- https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined

## Shared 9199 evidence and approval status

| Candidate | Ordinal | Provisional inventory slot | Reference behavior | Retail 9199 approval |
|---|---:|---|---|---|
| XamNuiGetDeviceStatus | 0x0885 | Empty | 24-byte status structure; no-device state; return register conflict | Not approved |
| XamXStudioRequest | 0x0686 | Empty | request 0x1003 polled; output untouched; r3 preserved | Not approved |
| XamVoiceIsActiveProcess | 0x0497 | Empty | no-argument Xenia stub returns zero | Not approved |

If the provisional inventory is accurate, an empty slot would indicate no
target at that ordinal. The inventory itself must first be reproduced. It does not independently prove the API name associated with the
ordinal on retail 9199. Public Xenia ordinals and FH1 ReImagined behavior are
cross-reference evidence only.

To close any of these dossiers for retail 9199, the project still needs:
- exact-build export identity evidence for the ordinal;
- retail-compatible function signature and PPC ABI;
- return-register and output-buffer contract;
- proof that the exact FH1 import manifest needs the API;
- a proven pre-import integration point.

The per-ordinal installer allowlist therefore remains empty and the global
installer gate remains disabled. These three dossiers are complete as
reference-level research, not as retail API verification.
