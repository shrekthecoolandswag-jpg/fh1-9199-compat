#ifndef FH1_XEX_EXPORT_OVERLAY_H
#define FH1_XEX_EXPORT_OVERLAY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum FH1_EXPORT_PATCH_RESULT {
    FH1_EXPORT_PATCH_OK = 0,
    FH1_EXPORT_PATCH_INVALID_ARGUMENT,
    FH1_EXPORT_PATCH_BAD_MAGIC,
    FH1_EXPORT_PATCH_TABLE_TOO_SMALL,
    FH1_EXPORT_PATCH_ORDINAL_OUT_OF_RANGE,
    FH1_EXPORT_PATCH_SLOT_OCCUPIED,
    FH1_EXPORT_PATCH_INVALID_TARGET
} FH1_EXPORT_PATCH_RESULT;

/*
 * Fill an existing zero slot in a mapped XEX export table with a function
 * address. The caller must supply a writable table buffer and must arrange
 * that this runs before the loader resolves the importing title's ordinal.
 *
 * This does not grow the export table, change its module ID/version, locate
 * the XEX header's security-info export-table pointer, or install a loader
 * hook. It only edits a validated in-range empty ordinal slot.
 *
 * XEX export-table fields are big-endian. The function uses byte-wise access
 * so host-side tests and the big-endian Xbox 360 build share the same logic.
 */
FH1_EXPORT_PATCH_RESULT FH1PatchEmptyXexExportSlot(
    void *table, size_t table_size, uint16_t ordinal,
    uint32_t target_address, uint32_t *previous_value);

#ifdef __cplusplus
}
#endif

#endif
