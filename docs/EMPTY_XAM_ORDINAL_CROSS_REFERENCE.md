# Public-name cross-reference for 32 provisional FH1 XAM slot candidates

The audited FH1 import manifest contains 32 unique XAM ordinals flagged as
empty by the currently recorded 2.0.9199.0 XAM inventory. That inventory is
provisional: its source image/decode has not been reproduced from the supplied
base XAM XEX, whose first-block LZX digest check currently fails. This file
maps the candidate ordinals against the current public Xenia XAM export-name
table; it does not establish that the slots are actually empty on retail 9199.

**Evidence boundary:** these are candidate names from a later/public XAM map.
They are not proof that retail 9199 used the same name at each ordinal, and
they do not establish signatures, ABI, runtime reachability, or safe shim
behavior. In particular, this mapping does not authorize populating any slot.

| Ordinal | Public Xenia name | Broad family | Immediate research priority |
|---:|---|---|---|
| 0x02AD | XamInputGetCapabilitiesEx | Input | Check if FH1 call path is relevant to controller fallback |
| 0x0318 | XamVoiceGetMicArrayStatus | Voice / microphone | No public implementation contract found; no stub |
| 0x0356 | XamShowNuiGuideUI | NUI UI | Determine whether title imports/calls this UI path |
| 0x046B | XamShowNuiTroubleshooterUI | NUI UI | Optional UI path; likely not a generic no-device shim |
| 0x0470 | XamShowNuiDeviceSelectorUI | NUI UI | Device-selection UI; requires UI semantics |
| 0x0477 | XamShowNuiMessageBoxUI | NUI UI | Message-box UI; requires UI semantics |
| 0x047A | XamShowNuiSigninUI | NUI / sign-in | Sign-in UI path; do not replace with unconditional success |
| 0x0482 | XamXlfsInitializeUploadQueue | XLFS | Determine title use and storage dependency |
| 0x0483 | XamXlfsUninitializeUploadQueue | XLFS | Pair with upload queue lifecycle |
| 0x0484 | XamXlfsMountUploadQueueInstance | XLFS | Requires queue/object semantics |
| 0x0485 | XamXlfsUnmountUploadQueueInstance | XLFS | Pair with mount lifecycle |
| 0x048E | XamVoiceGetMicArrayUnderrunStatus | Voice / microphone | No public implementation contract found |
| 0x0490 | XamVoiceGetMicArrayAudioEx | Voice / microphone | No public implementation contract found |
| 0x0497 | XamVoiceIsActiveProcess | Voice | Covered by priority reference dossier |
| 0x04A5 | XamUserGetAgeGroup | User profile | Requires profile/privacy semantics |
| 0x0686 | XamXStudioRequest | Speech / XStudio | Covered by priority reference dossier |
| 0x07E1 | XamGetActiveDashAppInfo | Dashboard integration | Determine if title uses dashboard-app context |
| 0x0849 | XamReadBiometricData | Biometrics | Device/privacy-sensitive; not a generic shim candidate |
| 0x084A | XamWriteBiometricData | Biometrics | Device/privacy-sensitive; not a generic shim candidate |
| 0x0863 | XamUserNuiEnableBiometric | NUI / biometrics | Requires device and user-consent semantics |
| 0x0865 | XamNuiCameraRememberFloor | NUI camera | Requires camera state semantics |
| 0x0869 | XamUserNuiGetUserIndex | NUI / user binding | Requires user-binding semantics |
| 0x086A | XamUserNuiGetEnrollmentIndex | NUI / enrollment | Requires enrollment semantics |
| 0x086D | XamNuiCameraTiltSetCallback | NUI camera | Callback lifetime and ABI required |
| 0x0870 | XamNuiCameraTiltGetStatus | NUI camera | Requires camera status structure |
| 0x0873 | XamNuiIdentityGetSessionId | NUI identity | Requires identity/session semantics |
| 0x0880 | XamNuiCameraElevationSetAngle | NUI camera | Requires camera-control semantics |
| 0x0881 | XamNuiCameraElevationGetAngle | NUI camera | Requires camera state semantics |
| 0x0883 | XamNuiCameraElevationStopMovement | NUI camera | Requires camera-control semantics |
| 0x0885 | XamNuiGetDeviceStatus | NUI | Covered by priority reference dossier |
| 0x0895 | XamNuiCameraTiltReportStatus | NUI camera | Requires status/callback semantics |
| 0x08DD | XamNuiGetDeviceSerialNumber | NUI device identity | Requires device identity semantics |

## What this mapping changes

It improves name-level triage if these ordinal assignments are confirmed:
the 32 provisional XAM candidates are not one generic class. They cluster into NUI UI/camera/identity, voice/microphone, XLFS,
profile, input, and dashboard families. Many are stateful APIs where a generic
"no device" success stub would be unsafe or incorrect.

The first priority remains the three documented no-device reference paths
(NUI device status, XStudio request, and voice active-process), plus the
microphone-array status candidate whose contract remains unknown. The NUI
camera, biometrics, user-binding, and XLFS APIs need their own caller and
semantic analysis before any implementation is considered.

## Sources and limitations

- Xenia public XAM ordinal/name table:
  https://github.com/xenia-project/xenia/blob/master/src/xenia/kernel/xam/xam_table.inc
- FH1 audited import/export comparison: see the project status ledger and
  reports/9199_import_availability.json (local research report; raw game
  executables are not committed).

The ordinal/name map and the underlying XAM slot-availability comparison
are provisional cross-references only. They are not a retail 9199 symbol or
availability map. No installer allowlist entries or shim implementations were added by
this report.
