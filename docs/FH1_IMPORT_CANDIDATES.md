# FH1 API/import candidates

This file records API names tied to public FH1 reverse-engineering evidence and
candidate ordinal/name pairings from public Xenia export-name tables. The exact
unique import ordinals decoded from the three supplied FH1 XEX files are stored
in data/fh1_import_manifest.json and drive the runtime probe. This document's
name labels are not a retail-9199 export map.

## Revision warning

The public Pinyon Shift analysis describes a USA MS-2505 base disc, version
0.0.0.10, media ID 2DC7007B. The previously documented Europe/Asia disc revision
is version 0.0.0.7, media ID 2B7A1346. These are not the same identified image.
Do not treat addresses, hashes, module layouts, or an import list inferred from
the USA image as exact for the Europe/Asia disc.

The exact manifest records hashes and ordinals for the three supplied FH1
modules, but the files have not been independently matched against the user's
disc revision. The public FH1 ReImagined source describes the title and its two
facade modules; no copyrighted game binaries are included here.

## FH1-related APIs

| Module family | API | Candidate ordinal | FH1 evidence | Confidence |
|---|---|---:|---|---|
| xboxkrnl | `XexLoadImage` | `0x0199` | Main title loads the media and speech facade XEX modules | API path documented; ordinal from Xenia table |
| xboxkrnl | `XexUnloadImage` | `0x01A1` | Media facade is unloaded after front-end video playback | API path inferred from module lifecycle; ordinal from Xenia table |
| xboxkrnl | `XAudioSubmitRenderDriverFrame` | `0x01F5` | FH1 audio runtime calls this render-frame submission API | Call path documented; ordinal from Xenia table |
| xboxkrnl | `KeSetCurrentStackPointers` | `0x009B` | FH1's XAPI fiber/context-switch code calls it | Call path documented; ordinal from Xenia table |
| xboxkrnl | `KeTimeStampBundle` | `0x00A6` / `0x00AD` | FH1 has a documented dependency; older 1640 export map and current Xenia map assign different ordinals | Dependency documented; ordinal mapping conflict unresolved |
| xboxkrnl | `MmCreateKernelStack` | `0x00BB` | FH1 fiber creation allocates a kernel stack | Call path documented; ordinal from Xenia table |
| xboxkrnl | `MmDeleteKernelStack` | `0x00BC` | FH1 fiber deletion releases a kernel stack | Call path documented; ordinal from Xenia table |
| xam.xex | `XMsgInProcessCall` | `0x01F4` | FH1's XAM/Live message family is documented in its import analysis | Family documented; ordinal from Xenia table |
| xam.xex | `XMsgCompleteIORequest` | `0x01F5` | Same | Family documented; ordinal from Xenia table |
| xam.xex | `XMsgSystemProcessCall` | `0x01F6` | FH1 has a title-specific XAM app message path | Call path documented; ordinal from Xenia table |
| xam.xex | `XMsgStartIORequest` | `0x01F7` | FH1's XAM/Live message family is documented in its import analysis | Family documented; ordinal from Xenia table |
| xam.xex | `XMsgCancelIORequest` | `0x01F8` | Same | Family documented; ordinal from Xenia table |
| xam.xex | `XMsgStartIORequestEx` | `0x01FC` | Same | Family documented; ordinal from Xenia table |
| xam.xex | `NetDll_XNetGetTitleXnAddr` | `0x0049` | FH1 imports this network helper | Import documented; ordinal from Xenia table |
| xam.xex | `XNetLogonGetTitleID` | `0x0136` | FH1 imports this logon helper | Import documented; ordinal from Xenia table |
| xam.xex | `XGetAVPack` | `0x03CB` | Pinyon Shift records a confirmed import thunk for this API in the main image | Confirmed import in the documented USA image; ordinal agrees with Xenia table |
| xam.xex | `XamXStudioRequest` | `0x0686` | FH1 polls request 0x1003 from its Kinect/speech path | Call path documented; ordinal from Xenia table |
| xam.xex | `XamNuiGetDeviceStatus` | `0x0885` | FH1 queries Kinect/NUI device status | Call path documented; ordinal from Xenia table |
| xam.xex | `XamVoiceCreate` | `0x030C` | Speech facade voice path | Xenia stub contract; ordinal from Xenia table |
| xam.xex | `XamVoiceHeadsetPresent` | `0x030D` | Speech facade voice path | Xenia stub contract; ordinal from Xenia table |
| xam.xex | `XamVoiceClose` | `0x030F` | Speech facade voice path | Xenia stub contract; ordinal from Xenia table |
| xam.xex | `XamVoiceSubmitPacket` | `0x030E` | FH1's public network tracing source identifies this voice API path | Call path documented; ordinal from Xenia table |
| xam.xex | `XamVoiceGetMicArrayStatus` | `0x0318` | Speech facade's voice/microphone path | Public reverse-engineering evidence; ordinal from Xenia table |
| xam.xex | `XamVoiceIsActiveProcess` | `0x0497` | Speech facade voice path | Xenia stub contract; ordinal from Xenia table |

The public FH1 notes also identify XAM/Live app message families XGI (`0xFB`) and XLiveBase (`0xFC`), alongside the NUI-related app/message path `0xFE / 0x2B003`. The XMsg family entries are imported for these app messages; the candidate shim only handles the documented `0xFE / 0x2B003` no-device message and forwards unrelated messages.

The ordinal column is cross-referenced against the public Xenia export tables:
- `xboxkrnl_table.inc`
- `xam_table.inc`

Those tables are useful for translating names to candidate ordinals, but they
are not asserted to be the exact export tables from the target 9199 console. The
`KeTimeStampBundle` discrepancy (0xA6 in an older 1640 map versus 0xAD in the
current Xenia map) is a concrete example of why an ordinal/name pairing must be
matched to a specific build.
The probe now reports presence/emptiness for every exact imported ordinal from
the supplied FH1 modules. It still cannot turn a populated 9199 slot into a
definitive name-to-export binding because the target kernel export table is
ordinal-only and the XAM identities/ABIs remain unresolved.

## Kernel imports unavailable in reconstructed 9199

The exact FH1 import manifest and reconstructed kernel export-slot inventory
identify 22 imported kernel ordinals without a populated matching slot. The
candidate names below are labels from the public Xenia export-name table only;
they are not verified retail-9199 identities.

| Ordinal | Candidate name label | Reconstructed 9199 status | Imported by |
|---:|---|---|---|
| 0x030D | PsCamDeviceRequest | Empty slot | default.xex |
| 0x0310 | XeCryptSha256Init | Empty slot | default.xex |
| 0x0311 | XeCryptSha256Update | Empty slot | default.xex |
| 0x0312 | XeCryptSha256Final | Empty slot | default.xex |
| 0x0314 | XeCryptSha384Init | Empty slot | default.xex |
| 0x0315 | XeCryptSha384Update | Empty slot | default.xex |
| 0x031F | XeCryptSha512Init | Outside table | default.xex |
| 0x0320 | XAudioRegisterRenderDriverMECClient | Outside table | SpeechFacade_default.xex |
| 0x0321 | XAudioUnregisterRenderDriverMECClient | Outside table | SpeechFacade_default.xex |
| 0x0322 | XAudioCaptureRenderDriverFrame | Outside table | SpeechFacade_default.xex |
| 0x0323 | XeCryptSha512Update | Outside table | default.xex |
| 0x0324 | XeCryptSha512Final | Outside table | default.xex |
| 0x0332 | EtxProducerLog | Outside table | default.xex, SpeechFacade_default.xex |
| 0x0334 | EtxProducerRegister | Outside table | default.xex, SpeechFacade_default.xex |
| 0x0335 | EtxProducerUnregister | Outside table | default.xex, SpeechFacade_default.xex |
| 0x034C | XAudioGetRenderDriverTic | Outside table | SpeechFacade_default.xex |
| 0x034D | XAudioEnableDucker | Outside table | default.xex |
| 0x0350 | XAudioGetDuckerLevel | Outside table | default.xex |
| 0x0351 | XAudioGetDuckerThreshold | Outside table | default.xex |
| 0x0353 | XAudioGetDuckerAttackTime | Outside table | default.xex |
| 0x0355 | XAudioGetDuckerReleaseTime | Outside table | default.xex |
| 0x0357 | XAudioGetDuckerHoldTime | Outside table | default.xex |

The six empty slots are within the reconstructed kernel export-table range and
could, in principle, be supplied by a verified export overlay. The other
sixteen ordinals are outside the table entirely. The existing slot-fill helper
cannot service those ordinals; a separate table-extension or importing-XEX
ordinal-remap design would be required, and neither is implemented or
validated. This is a major blocker independent of the 32 provisional XAM slot candidates.

## Candidate SHA-2 ABI dossier

A public xecorelib crypto header gives candidate prototypes for the imported
SHA-2 functions:

| Candidate API | FH1 ordinal | Public prototype |
|---|---:|---|
| XeCryptSha256Init | 0x0310 | `void (CRYPT_SHA256_STATE *)` |
| XeCryptSha256Update | 0x0311 | `void (CRYPT_SHA256_STATE *, const uint8_t *, uint32_t)` |
| XeCryptSha256Final | 0x0312 | `void (CRYPT_SHA256_STATE *, uint8_t *, uint32_t)` |
| XeCryptSha384Init | 0x0314 | `void (CRYPT_SHA512_STATE *)` |
| XeCryptSha384Update | 0x0315 | `void (CRYPT_SHA512_STATE *, const uint8_t *, uint32_t)` |
| XeCryptSha384Final | 0x0318 | `void (CRYPT_SHA512_STATE *, uint8_t *, uint32_t)` |
| XeCryptSha512Init | 0x031F | `void (CRYPT_SHA512_STATE *)` |
| XeCryptSha512Update | 0x0323 | `void (CRYPT_SHA512_STATE *, const uint8_t *, uint32_t)` |
| XeCryptSha512Final | 0x0324 | `void (CRYPT_SHA512_STATE *, uint8_t *, uint32_t)` |

The same public header defines a 100-byte SHA-256 state
(`uint32_t count; uint32_t state[8]; uint8_t buffer[64]`) and a 200-byte
SHA-384/SHA-512 state (`uint64_t count; uint64_t state[8]; uint8_t buffer[128]`).
It also declares the xboxkrnl `XeCryptSha384Final` candidate at ordinal
`0x0318` (decimal 792). The committed FH1 import manifest does include kernel
ordinal 792; an XAM import at numeric ordinal 792 is a separate library
namespace and must not be conflated with it. A reported static disassembly of
the 9199 kernel slot at RVA `0x000E6598` returns constant `0x80132B7C`, not a
SHA-384 digest. FH1's callsite analysis associates the imported ordinal with
the SHA-384-final branch of its hash dispatch. This is therefore a suspect
present-but-incompatible kernel export, not an absent import. The disassembly
and name/ABI association still need independent reproduction before selecting
an occupied-slot replacement.

These signatures and layouts are useful implementation leads, not verified
retail-9199 contracts. They come from a public 2025 header and must still be
checked against the exact 2.0.21119.0 import-library ABI, PPC calling
convention, structure alignment, digest-size behavior, and retail 9199 loader
requirements before any wrapper is approved.

A separate public emulator HLE for XeCryptSha256 describes a 100-byte
big-endian state, treats the count as total input bytes, rehydrates its SHA-256
context on update, and copies up to the requested output size on finalization.
That implementation explicitly labels the state size unconfirmed. It is
behavioral reference only and does not settle the SHA-384/SHA-512 contracts.

- [Public XeCryptSha256 HLE reference](https://github.com/codepdbh/nfsmw-android/blob/71b4c8056481fb8652eb0e7433017644e5df54f5/sdk/src/kernel/xboxkrnl/xboxkrnl_crypt.cpp)

Sources:
- [xecorelib crypto prototypes](https://github.com/OpenXeChain/xecorelib/blob/c65d67e071357acade681f04c46ae9719797f239/xboxkrnl/xboxkrnl_crypto.h)
- [xecorelib crypto state layouts](https://github.com/OpenXeChain/xecorelib/blob/c65d67e071357acade681f04c46ae9719797f239/xboxkrnl/xboxkrnl_types.h)

## ETX and camera imports remain ABI-unknown

The public nxedk header declares `PsCamDeviceRequest`,
`EtxProducerLog`, `EtxProducerRegister`, and
`EtxProducerUnregister` with unknown parameter lists. A public RexGlue SDK
marks the ETX producer exports as stubs, while a separate reimplementation
documents that it stops at `EtxProducerRegister` because its output layout and
return contract are unresolved. These references do not establish that a
no-op is safe for FH1.

The same nxedk header marks the three MEC render-driver imports
(`XAudioRegisterRenderDriverMECClient`,
`XAudioUnregisterRenderDriverMECClient`, and
`XAudioCaptureRenderDriverFrame`) as signature-unknown. None of these APIs
has an approved wrapper in this repository.

Sources:
- [nxedk declarations](https://github.com/paleauraaaa/nxedk/blob/ed1319567d321fc0ef2f03355c92ce15d722da6d/include/xboxkrnl.h)
- [RexGlue ETX stubs](https://github.com/rexglue/rexglue-sdk/blob/0834472ee354e10b90555019c89a921dc14369f0/src/kernel/xboxkrnl/xboxkrnl_stub.cpp)
- [ETX ABI investigation in Free-Riders-Recompiled](https://github.com/YuutaTsubasa/Free-Riders-Recompiled/blob/aab5c97ebd7a1d9c3b94764c5935d570ee0f4595/docs/etx-investigation.md)

## Candidate XAudio kernel contracts

The public nxedk header gives `XAudioEnableDucker(ULONG enabled) -> ULONG`.
A separate public 360-rcomp HLE implementation treats this as a one-argument
HRESULT function returning success, and treats `XAudioIsDuckerEnabled(void)`
as a Boolean getter. It models the FH1-imported ducker getters at ordinals
0x0350, 0x0351, 0x0353, 0x0355, and 0x0357 as
`HRESULT (PVOID output)`, writing one 32-bit value through the output pointer.

That HLE source explicitly says the getter ABI was inferred from other XAudio
query functions and was not confirmed by a title callsite. It also says the
initial console values are not established. Therefore these are candidate
contracts only; do not treat them as verified FH1 ABI or copy their zero-value
behavior into a retail shim without callsite and target-build evidence.

The other imported XAudio family members
(`XAudioRegisterRenderDriverMECClient`,
`XAudioUnregisterRenderDriverMECClient`,
`XAudioCaptureRenderDriverFrame`, and `XAudioGetRenderDriverTic`) remain
signature-unknown in the public header. They are all part of the 16
out-of-range kernel imports.

Sources:
- [nxedk XAudio declarations](https://github.com/paleauraaaa/nxedk/blob/ed1319567d321fc0ef2f03355c92ce15d722da6d/include/xboxkrnl.h)
- [360-rcomp ducker HLE and its ABI caveat](https://github.com/Phi1ow/360-rcomp/blob/c3640f46f036753b1b43aecbaf18aaced43e4f08/runtime/src/hle_xboxkrnl_audio_ducker.cpp)

## Candidate memory-protection APIs

A public xecorelib kernel-memory header maps these functions to the following
ordinals and contracts:

| API label | Ordinal | Public prototype |
|---|---:|---|
| MmQueryAddressProtect | 0x00C4 | `PageProtection (void *address)` |
| MmSetAddressProtect | 0x00C7 | `void (void *address, uint32_t region_size, PageProtection protection)` |

Both corresponding slots are populated in the reconstructed 9199 kernel
table. Because that table is ordinal-only, slot presence does not independently
prove either identity or ABI. The read-only startup diagnostic now imports
MmQueryAddressProtect and logs the protection flags for the live kernel/XAM
export-table pages and their XEX security-info pointer fields. It does not call
MmSetAddressProtect and does not change any page protections.

These contracts are candidate evidence from the public header, not a verified
retail-9199 contract. A future writer would still need to verify the function
identity, calling convention, page-size/alignment behavior, protection flags,
and safe restoration semantics before changing any page.

Source:
- [xecorelib kernel memory prototypes](https://github.com/OpenXeChain/xecorelib/blob/c65d67e071357acade681f04c46ae9719797f239/xboxkrnl/xboxkrnl_mem.h)

## Probe scope

The runtime probe checks all 239 unique kernel ordinals and 182 unique XAM
ordinals in the committed exact manifest. The older exploratory list of
later-build candidates is no longer used as the probe's source of truth.

## What this establishes — and what it does not

Established from public source:
- FH1 loads separate media and speech facade modules.
- FH1 has real NUI/Kinect and speech paths; they should not be assumed dead in
  single-player.
- FH1 uses XAM message-processing paths.
- FH1's audio path submits render frames.
- The title uses XAPI fibers and kernel-stack helpers.
- At least one main-image import thunk, `XGetAVPack`, is explicitly documented.

Not established:
- Whether the supplied three XEX files exactly match the user's disc revision.
- Which of these APIs are actually absent from retail 9199.
- Whether an absent import is reached during offline single-player.
- Whether a safe retail-9199 shim can be installed before the loader binds imports.

## Source trail

- FH1 ReImagined project and module/revision notes:
  https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/main/docs/PROJECT.md
- FH1 NUI/speech behaviour:
  https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/main/forza-recomp/src/kernel/xam_nui.cpp
- FH1 XAM/Live import-family notes:
  https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/main/docs/online_vision.md
- Pinyon Shift executable/import findings:
  https://github.com/arcanite24/pinyon-shift/blob/main/site/findings/executable.toml
- Xenia kernel ordinal table:
  https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xboxkrnl/xboxkrnl_table.inc
- Xenia XAM ordinal table:
  https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_table.inc


## Provisional candidate cross-check against the recorded 9199 XAM slots

The separate FH1 import audit and currently recorded 2.0.9199.0 XAM inventory
allow an ordinal-level comparison for the candidates above. The XAM inventory
is provisional: its source image/decode has not been reproduced from the
supplied base XAM XEX, whose first-block LZX digest check currently fails.
Consequently, the slot states below are not confirmed retail-9199 availability. The following
candidate ordinals are among the audited FH1 XAM imports:

| Candidate API name (public map) | Ordinal | Reconstructed 9199 slot | Current interpretation |
|---|---:|---|---|
| `XamXStudioRequest` | `0x0686` | Empty | Candidate missing import; speech polling path is documented |
| `XamVoiceIsActiveProcess` | `0x0497` | Empty | Candidate missing import; speech-facade path is documented |
| `XamNuiGetDeviceStatus` | `0x0885` | Empty | Candidate missing import; FH1 NUI query path is documented |
| `XamVoiceGetMicArrayStatus` | `0x0318` | Empty | Candidate missing import; microphone path is documented |
| `XamVoiceCreate` | `0x030C` | Populated | Slot exists, but retail-9199 identity and ABI are not proven |
| `XamVoiceHeadsetPresent` | `0x030D` | Populated | Slot exists, but retail-9199 identity and ABI are not proven |
| `XamVoiceSubmitPacket` | `0x030E` | Populated | Slot exists, but retail-9199 identity and ABI are not proven |
| `XamVoiceClose` | `0x030F` | Populated | Slot exists, but retail-9199 identity and ABI are not proven |

Important: "populated" means only that the provisional reconstructed export
table has a nonzero slot at that ordinal. It does not validate the API name, function
signature, calling convention, or behavior. Likewise, an empty slot plus a public-source API-name mapping is only a
prioritization lead, not proof of retail-9199 availability or API identity.

This comparison narrows the next semantic review: first resolve the four
empty-slot speech/NUI candidates, then verify the four populated voice slots
before considering any wrapper. The NUI status return-register discrepancy
and microphone-array no-device contract remain unresolved. No shim registry
or installer gate should be enabled from this table alone.
