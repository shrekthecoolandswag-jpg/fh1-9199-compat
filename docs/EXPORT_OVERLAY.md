# XEX export-table inspection and resident overlay prototype

## Export-table format

The XEX2 security-information block contains a virtual address for the module's
export table. Given a loaded XEX header base, FH1GetXexExportTableAddress
validates the XEX2 header and security-info size, then reads that address.
FH1GetXexExportTableInfo validates the three-word export-table signature and
reports the image base, first ordinal, slot count, and zero-slot count.

Xenia's XEX loader source reads the table's imagebaseaddr, count, base, and
ordOffset[] fields, subtracts base from the requested ordinal, bounds-checks
the resulting index, then reconstructs the target as:

    target = ordOffset[index] + (imagebaseaddr << 16)

This is a reference implementation, not proof of retail-9199 loader behavior.

## Available host-tested helpers

- `FH1PatchEmptyXexExportSlot` fills an existing zero slot.
- `FH1ReplaceXexExportSlot` replaces an occupied slot and returns its previous
  relative offset.
- `FH1BuildExtendedXexExportTable` copies an existing table into a separate
  caller-owned buffer, increases its slot count if requested, zero-fills the
  new range, and installs only explicitly supplied wrapper addresses. The
  source table remains unchanged, and the source/destination buffers must not
  overlap.
- `FH1RedirectXexExportTablePointer` updates the XEX security-info pointer only
  when it still equals an expected old value. It does not change page
  protection or validate that the retail loader accepts an external table.

The extended builder is intended to prototype a resident copy-and-redirect
overlay. The reconstructed kernel table has 797 slots, while the highest FH1
kernel import ordinal is 855. A copied kernel table would therefore need at
least 855 slots (base ordinal 1) to represent every imported ordinal. The 32
unavailable FH1 XAM imports are already within the reconstructed XAM table's
range; the six unavailable kernel imports in range could also be represented
by ordinary empty-slot fills. The 32 XAM ordinals currently flagged as
unavailable are provisional: the source XAM inventory has not been reproduced
from the supplied base XAM XEX, whose first-block LZX digest check currently
fails. Do not treat those XAM slots as confirmed missing exports.

## Proposed resident copy-and-redirect design

A DashLaunch startup module could, in principle:

1. read and validate the current kernel/XAM export tables;
2. copy each table into suitably aligned storage owned by the resident module;
3. extend the kernel copy to cover ordinal 855 and preserve all existing slots;
4. populate only verified missing-import wrappers;
5. temporarily make the relevant XEX security-info pointer field writable;
6. redirect the module's export-table pointer to the resident copy; and
7. restore the original page protection.

This design could represent the 16 kernel imports currently outside the
reconstructed table range without a second loader detour. It is only a design
hypothesis. Several critical conditions remain unproven:

- the retail 9199 resolver must follow the updated security-info pointer after
  the module has loaded;
- it must accept an export-table pointer outside the module's own image;
- the security-info pointer field must be safely writable and restorable;
- the resident module's table and wrapper code must remain mapped for the
  lifetime of every importing title;
- all wrapper identities, ABIs, and behavior must be independently verified.

The current read-only startup plugin does not build or redirect these tables.
The installer gate remains disabled, and no live export table is modified.

## Important limits

These helpers are building blocks, not an installed compatibility layer. They
do not:
- locate and patch a real kernel/XAM table automatically;
- establish that a zero slot is safe to repurpose;
- prove that retail 9199 uses the same lookup sequence as Xenia;
- prove that retail 9199 accepts a table pointer outside the module image;
- change memory protection for a live system module;
- synchronize concurrent import lookups;
- preserve wrapper chains unless the caller explicitly builds them;
- provide missing API implementations or verified calling conventions.

The read-only runtime diagnostic currently insists that an export-table pointer
and its declared slots lie inside the loaded module image. That is a deliberate
safety boundary for inspection; it is not evidence that the retail loader
requires the same bound. A future redirected-table verifier would need a
separate, explicit bounds contract for the resident buffer.

Host unit tests cover synthetic table copying, extension, pointer redirection,
empty-slot insertion, occupied-slot replacement, out-of-range ordinals,
invalid bounds, and malformed headers. These tests do not establish console
runtime safety. No console test is requested or planned.

## Host validation record

The extended-table builder, pointer-redirect helper, existing slot writers,
read-only plugin, and candidate SHA-2 wrappers cross-compiled in
[workflow 47741374854](https://github.com/shrekthecoolandswag-jpg/fh1-9199-compat/actions/runs/47741374854).
Synthetic host tests passed in the same workflow. The C library target emits
PowerPC object files rather than a standalone archive, and those objects are
not linked into the separate Rust diagnostic plugin. The corrected workflow
now checks each expected object by filename; no downloadable artifact is
published. No console test has been performed or requested.

## Source

The structure and lookup formula are cross-checked against:
- Xenia's XEX2 security-info and export-table definitions:
  https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/kernel/util/xex2_info.h
- Xenia's ordinal lookup:
  https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/cpu/xex_module.cc
- The three-word export-table magic values documented by xbox-reversing:
  https://github.com/emoose/xbox-reversing/blob/5f85b9ec8c771577532ca1cfa20c691e9033f2c2/xbox360.py
- The public LDR_DATA_TABLE_ENTRY layout with ImageBase, SizeOfNtImage, and
  XexHeaderBase fields:
  https://github.com/ClementDreptin/XexUtils/blob/main/src/Kernel.h
