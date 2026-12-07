# DashLaunch system-module startup diagnostic

plugin/ builds an Xbox 360 system-module XEX using Xenon Forge's system-module
entry bridge and DLL module flags.

## Current behavior

On process attach, the module:

1. calls XexGetModuleHandle for xboxkrnl.exe and xam.xex;
2. parses the pinned 32-bit LDR_DATA_TABLE_ENTRY offsets to read each module's
   image base, image size, and XEX header pointer;
3. validates each live export-table address, signature, and bounds;
4. reads each table's base ordinal, slot count, and empty-slot count;
5. queries the page-protection flags for each export table and its XEX
   security-info pointer field using the candidate MmQueryAddressProtect import (ordinal 0xC4 in a public XDK header; its 9199 identity is not independently verified);
6. checks all 22 kernel candidates and 32 XAM candidates flagged by the offline
   inventories against the live slot tables; the XAM comparison is provisional;
7. writes both table summaries, protection flags, and all 54 per-ordinal
   states to the USB log path through the native first mass-storage device path, then closes the file.

The startup plugin truncates the log at boot using the pinned SDK's kernel
file imports. The current source does not query page-protection flags or call
MmQueryAddressProtect; that candidate import was removed because its 9199
identity is unverified. The standalone export probe uses append mode, so its later output
can follow the startup summary in the same file. The intended user-visible location is Usb:\fh1_9199_probe.log; the
exact mapping of \Device\Mass0 to the console's Usb: alias has not been
verified on the user's setup.

## Deliberate limits

- It reads kernel/XAM metadata and import-slot values only; it does not change
  export slots or page protections.
- It does not patch kernel code, title imports, or game files.
- It does not install compatibility shims.
- It does not alter launch.ini or the existing adapter plugin.
- It is a read-only startup diagnostic, not a usable FH1 compatibility plugin
  and must not be installed as one.

The pre-title kernel/XAM export-overlay route remains research-only. The startup
log can compare the live kernel/XAM slot availability against the offline
inventory, but it cannot prove the identity or ABI of occupied exports. The
XAM offline inventory is provisional and its 32 flagged ordinals are not
confirmed missing exports. The
22 missing kernel imports also need a separately verified resolution path. Live table
access is being validated by source and host build evidence, but no export
write is approved until the table protection, wrapper residency, exact
retail-9199 API identities, and ABI contracts are proven. No console test is
requested or planned.


## Host build evidence

An earlier diagnostic revision included a call to the candidate
`MmQueryAddressProtect` export. That call was removed because its identity is
not independently verified for retail 9199. The current source only reads
loader metadata, export-table headers, and import-slot values; it does not
query or change page protections. Current-source cross-compilation passed in
[workflow 47821048926](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47821048926).
Builds remain inside CI;
no downloadable artifact is published. Host build evidence is not console
validation or proof of compatibility.
