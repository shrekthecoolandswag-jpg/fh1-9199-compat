# FH1 API/import candidates

This file records API names tied to public FH1 reverse-engineering evidence and the
ordinal numbers used by the public Xenia export-name tables. It is an **input to
the runtime probe**, not a verified import manifest for the user's disc and not a
retail-9199 export map.

## Revision warning

The public Pinyon Shift analysis describes a USA MS-2505 base disc, version
0.0.0.10, media ID 2DC7007B. The previously documented Europe/Asia disc revision
is version 0.0.0.7, media ID 2B7A1346. These are not the same identified image.
Do not treat addresses, hashes, module layouts, or an import list inferred from
the USA image as exact for the Europe/Asia disc.

The public FH1 ReImagined source also describes the title and its two facade
modules, but does not publish the user's actual encrypted XEX modules. No
copyrighted game binaries are included here.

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
| xam.xex | `XMsgCompleteIORequest` | `0x01F5` | FH1 imports the XMsg family for XAM/Live app messages | Family documented; ordinal from Xenia table |
| xam.xex | `XMsgCancelIORequest` | `0x01F8` | Same | Family documented; ordinal from Xenia table |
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
The probe therefore reports *candidate ordinal presence*, not a definitive
name-to-export binding for 9199.

## Broader later-build candidates

The probe also checks a separate set of later-build candidate ordinals from
public export-map research (SHA-2, NUI UI, biometrics, XAudio ducker, ETX, and
related families). These are intentionally classified as exploratory. Their
presence or absence does not, by itself, say whether FH1 imports or calls them.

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
- The complete ordinal list for the user's disc revision.
- Which of these APIs are actually absent from retail 9199.
- Whether an absent candidate is reached during offline single-player.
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
