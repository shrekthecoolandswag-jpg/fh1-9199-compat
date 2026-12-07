# Two unresolved speech API candidates

These are the remaining voice-related candidates in the current FH1 import
candidate list that do not have a source-backed no-device implementation in
the reviewed Xenia voice module or FH1 ReImagined's public NUI implementation.
They are deliberately recorded as unresolved. No guessed signatures or
return values are added to the shim code.

## 1. XamVoiceSubmitPacket — candidate ordinal 0x030E

**FH1 evidence:** the public FH1 import research identifies a voice packet
submission path in the speech facade. The audited import manifest includes
the ordinal. The reconstructed 9199 XAM slot at 0x030E is populated.

**Public Xenia evidence:** the XAM export-name table maps 0x030E to
XamVoiceSubmitPacket. The reviewed xam_voice.cc implementation does not
provide an entry-point implementation for it; it only implements
XamVoiceIsActiveProcess, XamVoiceCreate, XamVoiceClose, and
XamVoiceHeadsetPresent.

**Unknowns:** argument count and types, packet layout, buffer ownership,
synchronous/asynchronous behavior, return codes, voice-object lifetime, and
whether FH1 reaches the call in offline play.

**Decision:** do not create a stub or overwrite the populated 9199 slot.
A no-op could silently discard required state or violate caller expectations.

Sources:
- https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_table.inc
- https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_voice.cc
- https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined

## 2. XamVoiceGetMicArrayStatus — candidate ordinal 0x0318

**FH1 evidence:** the public FH1 import research identifies a microphone-array
status path in the speech facade. The audited import manifest includes the
ordinal. The reconstructed 9199 XAM slot at 0x0318 is empty.

**Public Xenia evidence:** the XAM export-name table maps 0x0318 to
XamVoiceGetMicArrayStatus. The reviewed Xenia voice implementation does not
implement this API, and the reviewed FH1 ReImagined NUI source does not define
its signature or behavior.

**Unknowns:** output structure layout and size, status codes, device-state
semantics, calling convention, and whether the function is called when no
microphone array is attached.

**Decision:** do not add a guessed no-device response. An empty 9199 slot plus
a later/public name-to-ordinal map is not sufficient to establish the retail
9199 identity or ABI.

Sources:
- https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_table.inc
- https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_voice.cc
- https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined

## Summary

| Candidate | Ordinal | FH1 import | Reconstructed 9199 slot | Public behavior contract | Current decision |
|---|---:|---|---|---|---|
| XamVoiceSubmitPacket | 0x030E | Yes | Populated | Not found in reviewed implementation | Preserve; no stub |
| XamVoiceGetMicArrayStatus | 0x0318 | Yes | Empty | Not found in reviewed implementation | Unresolved; no stub |

The next useful evidence is an exact retail-9199 export identity and ABI
recovery, plus call-site analysis from the matching FH1 speech facade. Until
then, both remain outside the approved shim registry and installer allowlist.
