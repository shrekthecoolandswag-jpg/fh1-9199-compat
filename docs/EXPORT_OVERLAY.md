# XEX export-table inspection and slot overlay

## Purpose

The XEX2 security-information block contains a virtual address for the module's
export table. Given a loaded XEX header base, FH1GetXexExportTableAddress
validates the XEX2 header and security-info size, then reads that export-table
address. FH1GetXexExportTableInfo validates the three-word export-table
signature and reports the image base, first ordinal, slot count, and zero-slot
count.

Xenia's XEX loader source reads the table's imagebaseaddr, count, base, and
ordOffset[] fields, subtracts base from the requested ordinal, bounds-checks
the resulting index, then reconstructs the target as:

    target = ordOffset[index] + (imagebaseaddr << 16)

The repository provides two narrowly scoped table-edit helpers:

- `FH1PatchEmptyXexExportSlot` fills an existing zero slot after validating the
table signature, image-base encoding, ordinal range, table size, and zero
state.
- `FH1ReplaceXexExportSlot` replaces an occupied slot and returns its previous
relative offset so a future wrapper can chain to the original implementation.

Both write the relative target offset using explicit big-endian byte operations.
Neither helper changes memory protection or installs itself into a live module.

The helpers have host unit tests covering empty-slot insertion, occupied-slot
replacement, out-of-range ordinals, invalid table bounds, and malformed
headers. The standalone Xbox 360 probe also exercises the empty-slot writer
against a synthetic in-memory table; it does not modify the live XAM module.

## Important limits

This is a low-level building block, not an installed compatibility layer.

It does not:
- locate the loaded XEX header base from a module entry (the caller supplies it);
- add ordinals beyond the table's existing range;
- locate or patch a real XAM table automatically;
- preserve wrapper chains or synchronize concurrent callers;
- change the export table's module ID or version;
- change memory protection for a live system module;
- change memory protection for a live system module;
- install a hook before the title's imports are resolved;
- establish that a zero slot exists for any FH1-required ordinal;
- prove that retail 9199 uses precisely the same code path as the reference
  XEX loader implementation.

The runtime probe checks that the export-table pointer and its declared slots
fall inside the loaded module image before reading them. The slot writer itself
requires a writable mapped buffer and must only be used before the loader
resolves the importing title's ordinal. A zero slot is treated as a placeholder
only by this helper; its meaning must be confirmed against the target module
and loader before patching a real table.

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
