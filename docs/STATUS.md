# FH1 9199 compatibility status

Last updated: 2026-12-07

## Overall state

**Research and diagnostics only — no installable patch.**

The project has completed a substantial offline import audit and now has
read-only USB-logging diagnostics. It does **not** yet contain a verified,
installable FH1 compatibility patch. No console test is requested or planned.

The existing DashLaunch adapter plugin at
Usb:\Apps\xadapter\xa.xex and launch.ini remain untouched. The installer
activation gate remains disabled, and the per-ordinal XAM identity allowlist
remains empty.

## Exact FH1 import manifest

The committed file data/fh1_import_manifest.json records the exact unique
import ordinals decoded from the three supplied FH1 modules. It contains
metadata and ordinal lists only, not copyrighted game code.

| Module | Size | SHA-256 |
|---|---:|---|
| default.xex | 20,856,832 | 4de2ff6545088cbabc4e18080a67a85eaafccb292b6cbda3630fcf53e5c8c2ca |
| XMediaFacade_default.xex | 2,662,400 | df4d92608fd16e696a3d46c56a7f5077fec56218aecdb196de991c151bac208 |
| SpeechFacade_default.xex | 2,138,112 | a14a6ade33ec967aeef2a28fffc496fbbca05de1f1d94ae8c342cf3f3819b3ca |

The manifest contains 421 import records across the three modules:
- 239 unique xboxkrnl ordinals
- 182 unique XAM ordinals

These are exact for the supplied files. They have not been independently
matched against the user's physical disc revision. The generated
probe/fh1_import_candidates.h now uses this exact union, with
FH1_IMPORT_MANIFEST_EXACT set to 1. Static CI regenerates the header from the
committed manifest and compares it byte-for-byte.

## 9199 export availability

Offline reconstruction found:

- xboxkrnl 9199: ordinal base 1, 797 slots, 788 populated, 9 empty.
- XAM 9199 reconstruction (provisional): ordinal base 1, 2,890 slots,
  1,027 populated, 1,863 empty in the currently recorded inventory.
- The kernel comparison flags 22 FH1 imports without populated matching slots.
  The provisional XAM comparison flags 32 more, but those XAM results are not
  approved as established absences.

The kernel export table is ordinal-only. A populated slot is not proof of API
identity, signature, calling convention, or behavior. Public Xenia names are
candidate labels, not a retail-9199 export map.

**XAM evidence warning:** the recorded XAM inventory source hash
`e494d428d2e4246a2cf4790b3ff5a331685dffec5dfa30465fb5a5e062fa904f` has no
committed derivation tying it to the supplied base XAM XEX (SHA-256
`b735585475af402b96f3617322d64444ddecd841352cbaafa32da647c40871f4`). The
supplied XEX declares normal encryption and LZX compression, but the retail-key first-block decryption tested so far did not match its
header SHA-1. The archived decoder also tries the devkit XEX2 key, but that
fallback has not been checked against this file. Xenia's reference framing
confirms that the digest covers the entire decrypted block, including its
24-byte descriptor. The archived LZX path was tested only with a synthetic
stream. Therefore the 32 XAM ordinals below are provisional comparison
results, not confirmed missing exports. Do not use them to approve shims or
enable the installer until the source image, key selection, and real-file
decode are reproduced.

The 32 candidate XAM ordinals flagged by the provisional comparison are:
685, 792, 854, 1131, 1136, 1143, 1146, 1154, 1155, 1156, 1157, 1166,
1168, 1175, 1189, 1670, 2017, 2121, 2122, 2147, 2149, 2153, 2154, 2157,
2160, 2163, 2176, 2177, 2179, 2181, 2197, 2269.

The 22 unavailable kernel ordinals comprise six empty slots
(781, 784, 785, 786, 788, 789) and sixteen ordinals outside the table
(799, 800, 801, 802, 803, 804, 818, 820, 821, 844, 845, 848, 849, 851,
853, 855).

A separate populated-slot concern exists at kernel ordinal 792 (`0x0318`).
The supplied FH1 manifest includes this kernel ordinal. A reported static
disassembly of the 9199 image at RVA `0x000E6598` says the slot returns the
constant `0x80132B7C`, while FH1's callsite analysis associates the import with
the SHA-384-final branch of its hash dispatch. This is a **suspect
present-but-incompatible export**, not one of the 22 absent slots. The
name-to-ordinal identity and ABI still require independent confirmation; if
confirmed, it may need an occupied-slot replacement rather than an empty-slot
fill.

## Preferred integration research: pre-title kernel/XAM export-table overlay

Pinned public DashLaunch source indicates its startup code calls XAM APIs
before loading configured plugins. Its first-run path loads those plugins
before calling the saved original loader for the dashboard. This makes a
resident plugin's process-attach routine a plausible place to prepare the
already-loaded XAM export table before FH1 is later launched.

This remains a possible integration route for confirmed missing XAM imports
and six in-range missing kernel imports. The current 32 XAM candidates are not
confirmed missing imports because their source inventory is provisional. It may avoid a second detour on
DashLaunch's private XexpLoadImage hook. The other 16 kernel imports are
outside the reconstructed export-table range and cannot be handled by the
current bounded slot writer. It is not yet proven that:
- the installed DashLaunch binary matches the reviewed source ordering;
- the live XAM export table can be safely made writable;
- the plugin's wrapper code can remain resident and be represented by a valid
  XAM-relative export address;
- an additional resident module can be loaded while preserving the existing
  adapter plugin and launch.ini.

A host-tested copy-and-extend helper can build a resident kernel table with
855 slots and a guarded helper can redirect the XEX security-info pointer to
caller-owned storage. This is only a data-structure prototype: the retail
loader's acceptance of an external table pointer, header-page writability,
and resident-module lifetime are unverified. The startup plugin does not call
either helper.

No kernel or XAM export slots are currently written. No second loader detour is planned.
See docs/PREIMPORT_LOADER_HOOK_RESEARCH.md.

## Read-only diagnostics

### Standalone export probe

- Uses the exact 421-ordinal manifest.
- Uses NtCreateFile, NtWriteFile, and NtClose to write to the native first
  USB mass-storage path \Device\Mass0\fh1_9199_probe.log.
- Opens in append mode so it can follow the startup plugin's log.
- The exact mapping from Mass0 to the user's Usb: alias has not been validated.
- The diagnostic XEX is built and parsed in CI only; it is not published as a
  downloadable artifact and must not be run on the console.

### DashLaunch startup diagnostic

- On process attach, looks up xboxkrnl.exe and xam.xex, then reads both loader
  entries, XEX headers, and live export tables.
- Logs each image base/size, export-table address, base ordinal, slot count,
  total empty slots, and live state of all 22 FH1 kernel plus 32 FH1 XAM import
  ordinals flagged by the offline inventories; the 32 XAM states are provisional.
- It reads loader-entry fields, XEX security metadata, and export-table memory
  directly. Those structure offsets and pointer assumptions have not been
  validated on the user's installed console build. It deliberately does not
  call the candidate MmQueryAddressProtect kernel export because its identity
  is not independently verified for retail 9199.
- It does not write export slots, change page protection, or install shims.
- It truncates the USB log at startup; the standalone probe appends afterward.
- It separately counts log-open and log-write failures and exposes both
  counters through diagnostic status exports. Those counters report local
  I/O outcomes only; they do not prove the device path maps to Usb:.
- It is a read-only diagnostic scaffold, not an installable compatibility
  plugin. The 22 missing kernel imports will require a separately verified
  resolution path; the XAM overlay alone cannot supply them. No downloadable XEX artifact is published.

## CI evidence

- Exact-manifest standalone probe build and import audit passed in
  [workflow 47741374909](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47741374909).
  Probe XEX SHA-256:
  `b20809fd02a995217010c023e8848fc562e898d5f49eab260ed76f6b85c8f929`.
  The build parser validated six imports and confirmed the NtClose,
  NtCreateFile, and NtWriteFile kernel imports.
- The compatibility C library and read-only kernel/XAM startup diagnostic
  cross-compiled successfully in
  [workflow 47741374854](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47741374854).
  C source files were compiled as PowerPC objects; they are not linked into
  the separate Rust diagnostic plugin. The corrected workflow is now running to verify each named
  object instead of copying an unrelated archive. Plugin XEX SHA-256:
  `6c54e23e1bd051572256eec93d9a0a575898755ba2e0b3da1d9108cc29a01cd6`.
  That historical build included a read-only call to the candidate
  MmQueryAddressProtect export. The call has since been removed because its
  identity is not independently verified for retail 9199; the current startup
  diagnostic does not query or change page protections.
- Static source-contract and manifest tests passed in
  [workflow 47741920466](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47741920466).
- The current-source compatibility framework and read-only startup diagnostic
  cross-compiled successfully in [workflow 47821048926](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47821048926).
  Its host stage passed the fail-closed installer test, XAM shim tests,
  export-overlay tests, and SHA-2 known-answer tests. The PowerPC C objects are
  not linked into the separate Rust diagnostic plugin XEX. No downloadable
  XEX artifacts are published.
- These workflows keep diagnostic binaries inside CI; no downloadable XEX
  artifacts are published.

All CI results are host-side checks. None establishes console runtime safety
or FH1 compatibility.

## Remaining work before a patch exists

1. Confirm the supplied module hashes match the user's disc revision.
2. Reproduce the XAM 9199 export inventory from a traceable source image and
   validated XEX decode. Then resolve identities/ABIs for confirmed absent
   imports and determine which are actually reached by FH1.
3. Prove the retail loader accepts a resident copy-and-redirect table, verify
   XEX-header/page protection and a safe write/restore method using verified
   9199 APIs, and validate resident-module lifetime.
4. Prove the resident plugin's lifetime and a loading method compatible with
   the requirement to leave the existing adapter plugin and launch.ini
   unchanged.
5. Implement only individually verified shims, then build the gated installer.
6. Validate the final patch without repeating the failed probe attempts.

The old fixed-address loader patch source, generator, and tests have been
removed. The legacy notification probe has been replaced by USB file logging.
Neither diagnostic is a compatibility patch, and neither is an instruction
to run anything on the console.
