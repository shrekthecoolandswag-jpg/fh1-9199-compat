# Candidate XAM shim behavior

This is a behavior ledger for the isolated C shim functions. It is not a claim
that any listed ordinal is missing on retail 9199, nor that the functions have
been installed into XAM's live export table.

| Function/path | Implemented behavior | Evidence | Status |
|---|---|---|---|
| XamNuiGetDeviceStatus | Zero the 24-byte status structure and return `0xC0050006` (no NUI device) | FH1 ReImagined `xam_nui.cpp` no-device path | Host-tested; not installed |
| XamXStudioRequest request `0x1003` | Leave output untouched and return the request value, matching FH1's unanswered poll path | FH1 ReImagined `xam_nui.cpp` | Host-tested; not installed |
| XMsg app `0xFE`, message `0x2B003` | Return success for the documented Games Used query | FH1 ReImagined `live_xmsg.cpp` | Host-tested; not installed |
| XMsgStartIORequest / Ex for that message | Complete the supplied overlapped request immediately with success, clear last error, and return `0x3E5` when overlapped is supplied | FH1 ReImagined `live_xmsg.cpp` | Host-tested; not installed |
| XamVoiceIsActiveProcess | Return zero to short-circuit voice initialization | Xenia `xam_voice.cc` | Host-tested; not installed |
| XamVoiceCreate | Null the output voice pointer and return `0x80070005` | Xenia `xam_voice.cc` | Host-tested; not installed |
| XamVoiceClose | Return success | Xenia `xam_voice.cc` | Host-tested; not installed |
| XamVoiceHeadsetPresent | Return zero (no headset) | Xenia `xam_voice.cc` | Host-tested; not installed |

## Deliberately not stubbed yet

- `XamVoiceGetMicArrayStatus`: no reliable signature/return structure for the
  target build has been established.
- `XamVoiceSubmitPacket`: the public FH1 source traces it, but a compatible
  9199 signature and no-device behavior have not been established.
- `XMsgCancelIORequest` and `XMsgCompleteIORequest`: reference implementations
  exist, but the actual FH1 call contract and whether retail 9199 already
  exports them must be established before replacing them.

## Installation gate

Do not install a shim solely because its candidate ordinal is absent from a
generic later-build export map. First generate the exact three-module FH1
import manifest, inspect the retail-9199 XAM export table, verify the ordinal
slot is genuinely unused and in range, and confirm the shim's ABI against the
target build. The current runtime probe is read-only.

## Sources

- FH1 NUI and speech path: https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/e4623edbcbe3a245c1305a1afc55373295368aad/forza-recomp/src/kernel/xam_nui.cpp
- FH1 XAM/Live message behavior: https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/e4623edbcbe3a245c1305a1afc55373295368aad/forza-recomp/src/kernel/live_xmsg.cpp
- Xenia voice stubs: https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/kernel/xam/xam_voice.cc
- Xenia XAM message implementations: https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/kernel/xam/xam_msg.cc
