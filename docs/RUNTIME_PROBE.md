# Retail 9199 diagnostic probe (host-validated only; not for console use)

## Status and safety boundary

This source has now been changed to use synchronous kernel file I/O rather
than XAM notifications or DbgPrint. It opens
`\\Device\\Mass0\\fh1_9199_probe.log` with `NtCreateFile`, writes CRLF-terminated
records with `NtWriteFile`, and closes the handle with `NtClose`. This is the
native first USB mass-storage device path used by other Xbox 360 plugin source;
it is intended to place the file at the USB root (the user's `Usb:\\` view),
but the exact device-to-drive alias mapping on the user's console has not been
verified. The logger overwrites the existing log each time it opens.

The pinned Xenon Forge SDK declares these kernel interfaces and structures:
- [`NtCreateFile`, `NtWriteFile`](https://github.com/landaire/xenon-forge/blob/baef1fb7b33dfd69787f92d5070c7ad3eb6578d7/src/sdk/include/xbox360/xboxkrnl/io.h)
- [`ANSI_STRING`, `OBJECT_ATTRIBUTES`, `IO_STATUS_BLOCK`](https://github.com/landaire/xenon-forge/blob/baef1fb7b33dfd69787f92d5070c7ad3eb6578d7/src/sdk/include/xbox360/xboxkrnl/ntdef.h)
- [`NtClose`](https://github.com/landaire/xenon-forge/blob/baef1fb7b33dfd69787f92d5070c7ad3eb6578d7/src/sdk/include/xbox360/xboxkrnl/ex.h)

An independent Xbox 360 plugin uses `\\Device\\Mass0\\` as its USB root path:
[rtl_boot.c](https://github.com/JoaoCarlosPereira/xbox360-bluetooth/blob/2438fd9fc3551fc5f174d134e06fda726f23f7fc/src/plugin/rtl_boot.c).
This is source-level precedent, not target-console validation.

The old probe must still not be run on the console. Previous attempts ended
in a DashLaunch fatal/black screen and a console power-off; those attempts must
not be repeated. CI can validate compilation and import parsing only; it
cannot prove that the path resolves on the user's device or that FH1 is
compatible.

## Diagnostic scope

`probe/retail9199_export_probe.c` builds as a standalone Xbox 360 title. It
looks up the loaded `xboxkrnl.exe` and `xam.xex` modules and inspects their
XEX2 export tables without changing them.

For each module it:
- reads the XEX header base from the loaded module entry;
- reads the export-table virtual address from XEX security info;
- validates the export table's signature and declared extent against the
  module image range;
- records the table's first ordinal and slot count;
- distinguishes occupied slots, zero-offset slots, and candidate ordinals
  outside the export-table range;
- cross-checks each occupied candidate against `XexGetProcedureAddress`.

It also checks kernel ordinals `0x00C4` and `0x00C7` as infrastructure
candidates for querying/changing page protection, checks XAM ordinal `0x03EF`
(`RtlSetLastError`) for overlapped-message completion, reports the XAM export
pages' current protection flags, and runs the candidate shim self-tests plus
the synthetic export-slot overlay self-test. All tests operate
on local data; the probe does not patch the live kernel or XAM modules, change
NAND, or modify game files.

Results are written as CRLF-terminated text records to the USB log file. The
probe no longer imports or calls XAM notification or debug-output APIs.

## Manifest and identity limits

The probe now checks the exact unique import ordinals from the committed
manifest at data/fh1_import_manifest.json:

- 239 unique xboxkrnl.exe ordinals
- 182 unique xam.xex ordinals
- 421 unique ordinals across the three audited FH1 modules

The manifest records the exact imported ordinals and source module hashes.
It contains no game code. The names shown in research documents are labels
from public later-build Xenia export maps; they are not a verified retail-9199
export-name map. An occupied slot proves only that a value is present, not
that it is the expected API or ABI. An empty/out-of-range slot is an import
availability issue, but does not by itself prove the code path is reached
during a particular game session.


