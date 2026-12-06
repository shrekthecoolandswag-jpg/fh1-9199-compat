# Bounded XEX export-table slot overlay

## Purpose

The XEX export table is an ordinal-indexed array of offsets. Xenia's XEX loader
source reads the table's imagebaseaddr, count, base, and ordOffset[] fields,
subtracts base from the requested ordinal, bounds-checks the resulting index,
then reconstructs the target as:

    target = ordOffset[index] + (imagebaseaddr << 16)

The repository's FH1PatchEmptyXexExportSlot helper implements a narrowly
scoped edit of one existing table slot. It:
- validates the three export-table magic words;
- validates that the declared slot count fits inside the supplied buffer;
- checks that the requested ordinal is inside the existing [base, base+count)
  range;
- refuses to overwrite a nonzero slot;
- writes the 32-bit relative offset for the requested function address using
  explicit big-endian byte operations.

The helper is host-testable and is cross-compiled into the standalone probe.
The probe exercises it only against a synthetic in-memory table; it does not
modify the live XAM module.

## Important limits

This is a low-level building block, not an installed compatibility layer.

It does not:
- locate the export table in a loaded XAM module;
- update the XEX security-info pointer or any cached loader metadata;
- add ordinals beyond the table's existing range;
- change the export table's module ID or version;
- install a hook before the title's imports are resolved;
- establish that a zero slot exists for any FH1-required ordinal;
- prove that retail 9199 uses precisely the same code path as the reference
  XEX loader implementation.

The exact retail-9199 table pointer and loader timing must be established before
this helper can safely be used against a live system module. A zero slot is
treated as a placeholder only by this helper; its meaning must be confirmed
against the target module and loader before patching a real table.

## Source

The structure and lookup formula are cross-checked against:
- Xenia's xex2_export_table definition:
  https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/kernel/util/xex2_info.h
- Xenia's ordinal lookup:
  https://github.com/xenia-project/xenia/blob/95a5c3ee250f80c3b9d139658649d9ffb6db3eec/src/xenia/cpu/xex_module.cc
- The three-word export-table magic values documented by xbox-reversing:
  https://github.com/emoose/xbox-reversing/blob/5f85b9ec8c771577532ca1cfa20c691e9033f2c2/xbox360.py
