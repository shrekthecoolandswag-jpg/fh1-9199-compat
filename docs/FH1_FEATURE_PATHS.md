# FH1 feature paths relevant to 9199 shims

Public FH1 ReImagined source documents real NUI/Kinect, speech, and XAM/Live message
paths. This matters because offline single-player still queries these services; it is
not safe to assume that all of them are dead code.

These are call-path and reference-emulator findings, not an exact import manifest for
the user's disc revision or proof of retail-9199 export availability.

## NUI / Kinect

- `XamNuiGetDeviceStatus` is candidate ordinal `0x0885` in the public Xenia export
  table.
- Xenia's `X_NUI_DEVICE_STATUS` structure is 24 bytes; the `status` field is at
  offset 12. Its implementation zeroes the structure and sets `status = 0`
  (not connected).
- FH1 ReImagined documents the no-Kinect result as `0xC0050006` in register r3.
  However, the inspected Xenia source at commit
  `95a5c3ee250f80c3b9d139658649d9ffb6db3eec` implements this as a void stub that
  zeroes the structure and sets the status field, without explicitly returning
  `0xC0050006`. The return-register contract is therefore unresolved and must not
  be guessed in a 9199 shim.
- The title supports Kinect voice commands and head tracking through its speech
  facade.

Sources:
- FH1 call behaviour:
  https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/e4623edbcbe3a245c1305a1afc55373295368aad/forza-recomp/src/kernel/xam_nui.cpp
- Xenia structure and implementation:
  https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/kernel/xam/xam_nui.cc
- Xenia ordinal:
  https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/kernel/xam/xam_table.inc

## XStudio / speech

- `XamXStudioRequest` is candidate ordinal `0x0686`.
- FH1 polls `XamXStudioRequest(0x1003, &out)` approximately every 30 ms.
- FH1 ReImagined reports that its Xenia path and the SDK leave the request unanswered,
  with r3 retaining the request code. This is a useful candidate no-device behaviour,
  but it is not yet a verified retail-9199 contract.
- The speech facade also uses voice-related APIs. Xenia's current `XamVoiceIsActiveProcess`
  stub returns 0 to short-circuit voice handling (candidate ordinal `0x0497`).
  Its `XamVoiceCreate` stub clears the output handle and returns access denied;
  `XamVoiceClose` and `XamVoiceHeadsetPresent` return 0.

Sources:
- FH1 polling and facade notes:
  https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/e4623edbcbe3a245c1305a1afc55373295368aad/forza-recomp/src/kernel/xam_nui.cpp
- Xenia voice stubs:
  https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/kernel/xam/xam_voice.cc
- Xenia ordinals:
  https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/kernel/xam/xam_table.inc

## Title-specific XAM app message

FH1 ReImagined identifies a title-specific XAM app message:

- app ID: `0xFE`
- message ID: `0x0002B003`
- observed call: `XMsgSystemProcessCall(DWORD app, DWORD message, void* buffer, DWORD size)`
- reference Xenia behaviour: return success for this exact app/message pair. The buffer
  is described as three 64-bit values, but its layout is unknown.
- The same message is also encountered through `XMsgInProcessCall` and
  `XMsgStartIORequest[Ex]` paths; the public implementation handles those in a
  separate XMsg layer and delegates unrelated messages to the SDK.

This is a more concrete title-specific compatibility candidate than globally
spoofing the kernel version. The message should be handled narrowly; unknown XAM
messages must continue to the original implementation.

Sources:
- FH1-specific handling:
  https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/e4623edbcbe3a245c1305a1afc55373295368aad/forza-recomp/src/kernel/xam_nui.cpp
- XMsg path and function signature:
  https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/e4623edbcbe3a245c1305a1afc55373295368aad/forza-recomp/src/kernel/live_xmsg.cpp
- Message overview:
  https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/e4623edbcbe3a245c1305a1afc55373295368aad/docs/online_vision.md

## Compatibility implications

1. Confirm whether each corresponding ordinal is imported by the exact three XEX
   modules before adding it to a required-import list.
2. Check whether each ordinal resolves on retail 9199 using the runtime probe.
3. If an import is missing, verify its exact signature, calling convention, and
   structure layout before writing a shim.
4. For a console without Kinect, return a documented device-absent state; do not
   fabricate device presence.
5. Keep title-specific message handling separate from general XAM emulation.
6. Do not install a post-load IAT patch as a substitute for an import that prevents
   the title from loading in the first place.

## Candidate shim source

The repository now has `shims/fh1_xam_shims.c` with candidate implementations for:
- no-Kinect `XamNuiGetDeviceStatus` (24-byte status structure zeroed; return code is
  configurable because the inspected references disagree);
- unanswered `XamXStudioRequest` polling;
- voice-disabled stubs documented by Xenia;
- the FH1-specific `0xFE / 0x2B003` XAM message across synchronous and overlapped
  XMsg entry points, delegating unrelated messages to the original handler.

These functions are unit-tested on the host and are being cross-compiled in the
probe workflow. They are not yet wired into XAM's export table or the XEX loader.

These observations are from public emulator/recompilation implementations. They guide
shim design but do not prove that the same shim will work on the original console.


## Provisional cross-check against the recorded 9199 XAM inventory

The currently recorded 2.0.9199.0 XAM export inventory flags empty slots at
the following candidate ordinals. This comparison is provisional: the source
image/decode has not been reproduced from the supplied base XAM XEX, whose
first-block LZX digest check currently fails. Do not treat these as confirmed
missing retail-9199 exports:

| Public-source API candidate | Candidate ordinal | 9199 slot | Evidence still missing |
|---|---:|---|---|
| `XamXStudioRequest` | `0x0686` | Empty | Exact retail export identity and ABI confirmation |
| `XamVoiceIsActiveProcess` | `0x0497` | Empty | Exact retail export identity and ABI confirmation |
| `XamNuiGetDeviceStatus` | `0x0885` | Empty | Exact retail export identity, structure layout, and return contract |

These are useful high-priority research candidates because public FH1 source
describes the corresponding speech/NUI paths. The current XAM inventory flags
no populated slot at those ordinal values, but that availability result is not
validated. The API names are still translated
from public Xenia/FH1 research, not from symbols in the retail XAM binary.
Therefore this correlation is not sufficient to install a shim. In particular,
the NUI return-register behavior remains unresolved across the reference
implementations. Keep the planner registries empty and the installer disabled
until the retail identity, ABI, and required behavior are independently proven.


## Semantic evidence from the current FH1 ReImagined implementation

The public FH1 ReImagined source now provides useful behavior-level reference
evidence for three of the empty-slot candidates. This is stronger than an
ordinal-name guess, but it is still not a verified retail-9199 ABI contract.

### NUI device status

In `forza-recomp/src/kernel/xam_nui.cpp`, the implementation documents
`XamNuiGetDeviceStatus(status)` as zeroing the device-status structure and
returning `0xC0050006` (NUI device not connected). It explicitly notes that
the SDK helper zeroes the structure but does not set the return register, which
can leave the status pointer in the return register and appear successful.

Research implication: a future compatibility implementation must distinguish
the output-structure contents from the function return value. A generic
success-returning stub is not equivalent to the documented no-device result.
The exact structure layout, retail 9199 ABI, and whether the same behavior is
required on the target remain to be verified.

### XStudio request polling

The same source documents `XamXStudioRequest(request, out)` as a request that
the game polls repeatedly. Its implementation intentionally leaves the request
unanswered, matching Xenia's behavior, and does not overwrite the return
register. The source comments describe frequent polling during a session.

Research implication: this is not evidence that the import is unused just
because the player has no Kinect. It is an active polling path in the
reference implementation. A replacement must preserve the correct return
register and output-buffer behavior; blindly returning success or writing
arbitrary output would not be justified.

### XAM app message path

The source also handles XAM app `0xFE`, message `0x2B003`, as a title-specific
no-device/metadata query and returns success for that exact pair. It leaves
unrelated messages to the SDK. The associated XMsg processing functions are
handled in `live_xmsg.cpp`.

Research implication: any future XMsg wrapper must match only the proven
message pair and preserve normal forwarding for all other messages. This
does not authorize a generic XMsg stub or broad message interception.

### Evidence boundary

Sources reviewed:
- FH1 ReImagined `forza-recomp/src/kernel/xam_nui.cpp`:
  https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/main/forza-recomp/src/kernel/xam_nui.cpp
- FH1 ReImagined `forza-recomp/src/kernel/live_xmsg.cpp`:
  https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/main/forza-recomp/src/kernel/live_xmsg.cpp

These files describe the current reimplementation/reference behavior, not
Microsoft's original retail XAM implementation. They do not prove the retail
9199 export names, function signatures, stack/register ABI, structure layouts,
or the correct way to install an export overlay before FH1's imports bind.
Consequently, no shim is approved and the installer remains fail-closed.
