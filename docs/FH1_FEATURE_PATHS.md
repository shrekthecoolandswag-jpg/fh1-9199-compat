# FH1 feature paths relevant to 9199 shims

Public FH1 ReImagined source documents the title's NUI/Kinect and voice-query behaviour. This is useful because a no-Kinect console still has to receive defined answers to these calls; simply assuming the feature is never touched is unsafe.

## NUI / voice observations

The ReImagined implementation notes:

- The game supports Kinect voice commands and head tracking through its speech facade.
- `XamNuiGetDeviceStatus` is handled by zeroing the status structure and returning `0xC0050006` (no Kinect device) in the Xenia-compatible path.
- `XamXStudioRequest(0x1003, &out)` is polled approximately every 30 ms; the project notes that Xenia and the SDK leave it unanswered.
- A title-specific XAM app message `0xFE / 0x2B003` is answered successfully in the Xenia path.

Source:
https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined/blob/main/forza-recomp/src/kernel/xam_nui.cpp

## Compatibility implications

1. Confirm whether each corresponding ordinal is imported by the exact three XEX modules.
2. Check whether each ordinal resolves on retail 9199 using the runtime probe.
3. If an import is missing, verify its exact signature and structure layout before writing a shim.
4. For a console without Kinect, prefer a documented "device absent" result over fabricated device presence.
5. Keep title-specific message handling separate from general XAM emulation.

These observations are from an emulator/recompilation implementation. They are evidence about the game's call patterns and one compatible no-device behaviour, not proof that the same shim will work on the original console.
