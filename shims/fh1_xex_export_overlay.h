#ifndef FH1_XEX_EXPORT_OVERLAY_H
#define FH1_XEX_EXPORT_OVERLAY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FH1_SHIM_EXPORT {
    uint16_t ordinal;
    uint32_t target_address;
} FH1_SHIM_EXPORT;

typedef struct FH1_SHIM_INSTALL_REPORT {
    uint32_t installed;
    uint32_t already_present;
    uint32_t out_of_range;
    uint32_t rejected;
} FH1_SHIM_INSTALL_REPORT;

typedef enum FH1_EXPORT_PATCH_RESULT {
    FH1_EXPORT_PATCH_OK = 0,
    FH1_EXPORT_PATCH_INVALID_ARGUMENT,
    FH1_EXPORT_PATCH_BAD_MAGIC,
    FH1_EXPORT_PATCH_INVALID_TABLE,
    FH1_EXPORT_PATCH_TABLE_TOO_SMALL,
    FH1_EXPORT_PATCH_ORDINAL_OUT_OF_RANGE,
    FH1_EXPORT_PATCH_SLOT_OCCUPIED,
    FH1_EXPORT_PATCH_SLOT_EMPTY,
    FH1_EXPORT_PATCH_INVALID_TARGET,
    FH1_EXPORT_PATCH_BAD_XEX_HEADER,
    FH1_EXPORT_PATCH_BAD_SECURITY_INFO,
    FH1_EXPORT_PATCH_NO_EXPORT_TABLE,
    FH1_EXPORT_PATCH_BAD_EXPORT_TABLE
} FH1_EXPORT_PATCH_RESULT;

/* LDR_DATA_TABLE_ENTRY fields used by the system-module resolver. These
 * offsets match the pinned Xenon Forge Xbox 360 SDK definition:
 * ImageBase=0x1C, SizeOfNtImage=0x20, XexHeaderBase=0x58. */
#define FH1_LDR_ENTRY_MIN_SIZE 0x5Cu
FH1_EXPORT_PATCH_RESULT FH1GetLoadedModuleImageInfo(
    const void *loader_entry, size_t loader_entry_size,
    uint32_t *xex_header_address, uint32_t *image_base,
    uint32_t *image_size);

/* Validate that the export-table VA in a loaded XEX header is wholly within
 * the module image. Returns the readable byte count from the table VA to the
 * end of the image; it does not dereference or modify the table. */
FH1_EXPORT_PATCH_RESULT FH1GetModuleExportTableBounds(
    const void *xex_header, uint32_t image_base, uint32_t image_size,
    uint32_t *table_virtual_address, uint32_t *available_size);

/* Read the export-table virtual address from a loaded XEX header's security
 * information. The XEX header and security info are big-endian. */
FH1_EXPORT_PATCH_RESULT FH1GetXexExportTableAddress(
    const void *xex_header, uint32_t *table_virtual_address);

/* Decode the export table's base ordinal, slot count, image base, and empty
 * slot count. available_size must be the readable bytes remaining from table. */
FH1_EXPORT_PATCH_RESULT FH1GetXexExportTableInfo(
    const void *table, size_t available_size,
    uint32_t *image_base, uint32_t *slot_count,
    uint32_t *base_ordinal, uint32_t *empty_slots);

/*
 * Fill an existing zero slot in a mapped XEX export table with a function
 * address. The caller must supply a writable table buffer and must arrange
 * that this runs before the loader resolves the importing title's ordinal.
 *
 * This does not grow the export table, change its module ID/version, or install
 * a loader hook. It only edits a validated in-range empty ordinal slot.
 */
/*
 * Build a resident copy of an export table, optionally extending its slot
 * count. The source table is never modified. target_slot_count is the number
 * of ordinal slots, beginning at the source table's base ordinal. Export
 * targets are relative to module_image_base, even when the new table buffer
 * itself resides in another resident module.
 */
FH1_EXPORT_PATCH_RESULT FH1BuildExtendedXexExportTable(
    const void *source_table, size_t source_table_size,
    void *destination_table, size_t destination_table_size,
    uint32_t module_image_base, uint32_t target_slot_count,
    const FH1_SHIM_EXPORT *exports, size_t export_count,
    FH1_SHIM_INSTALL_REPORT *report);

/*
 * Redirect the XEX security-info export-table pointer to a caller-owned table.
 * This only updates the pointer field; it does not change page protection or
 * prove that a retail loader accepts a table outside the module image.
 */
FH1_EXPORT_PATCH_RESULT FH1RedirectXexExportTablePointer(
    void *xex_header, uint32_t expected_old_table_va,
    uint32_t new_table_va, uint32_t *previous_table_va);

FH1_EXPORT_PATCH_RESULT FH1InstallEmptyXexExportSlots(
    void *table, size_t table_size, uint32_t module_image_base,
    const FH1_SHIM_EXPORT *exports, size_t export_count,
    FH1_SHIM_INSTALL_REPORT *report);

FH1_EXPORT_PATCH_RESULT FH1PatchEmptyXexExportSlot(
    void *table, size_t table_size, uint16_t ordinal,
    uint32_t target_address, uint32_t *previous_value);

/* Replace an occupied slot and return its prior relative offset. This is for
 * deliberate wrapper interception; callers must preserve and chain to the
 * original address where appropriate. It does not change memory protection. */
FH1_EXPORT_PATCH_RESULT FH1ReplaceXexExportSlot(
    void *table, size_t table_size, uint16_t ordinal,
    uint32_t target_address, uint32_t *previous_value);

/* Restore or set a slot to a previously captured relative offset. */
FH1_EXPORT_PATCH_RESULT FH1SetXexExportSlotValue(
    void *table, size_t table_size, uint16_t ordinal, uint32_t relative_value);

#ifdef __cplusplus
}
#endif

#endif
