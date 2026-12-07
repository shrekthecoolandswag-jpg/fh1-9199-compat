# DashLaunch system-module startup diagnostic

plugin/ builds an Xbox 360 system-module XEX using Xenon Forge's system-module
entry bridge and DLL module flags.

## Current behavior

On process attach, the module:

1. calls XexGetModuleHandle for xam.xex;
2. parses the pinned 32-bit LDR_DATA_TABLE_ENTRY offsets to read the XAM image
   base, image size, and XEX header pointer;
3. validates the live XAM export-table address and bounds;
4. reads the export-table image base, base ordinal, slot count, and empty-slot
   count;
5. checks the live slot state of all 32 XAM ordinals that the exact FH1 import
   audit found empty or outside the reconstructed 9199 XAM table;
6. writes the export-table summary and per-ordinal states to the USB log path
   through the native first mass-storage device path, then closes the file.

The startup plugin truncates the log at boot using the pinned Xbox kernel
file APIs. The standalone export probe uses append mode, so its later output
can follow the startup summary in the same file. The intended user-visible location is Usb:\\fh1_9199_probe.log; the
exact mapping of \\Device\\Mass0 to the console's Usb: alias has not been
verified on the user's setup.

## Deliberate limits

- It reads XAM metadata and import-slot values only; it does not change export
  slots or page protections.
- It does not patch kernel code, title imports, or game files.
- It does not install compatibility shims.
- It does not alter launch.ini or the existing adapter plugin.
- It is a read-only startup diagnostic, not a usable FH1 compatibility plugin
  and must not be installed as one.

The pre-title XAM export-overlay route remains research-only. The startup
log can confirm whether the live XAM table agrees with the offline slot
inventory, but it cannot prove the identity or ABI of occupied exports. Live table
access is being validated by source and host build evidence, but no export
write is approved until the table protection, wrapper residency, exact
retail-9199 API identities, and ABI contracts are proven. No console test is
requested or planned.
