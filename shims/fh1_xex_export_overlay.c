#include "fh1_xex_export_overlay.h"

#define XEX_EXPORT_MAGIC_0 0x48000000u
#define XEX_EXPORT_MAGIC_1 0x00485645u
#define XEX_EXPORT_MAGIC_2 0x48000000u
#define XEX_EXPORT_HEADER_SIZE 0x2Cu

static uint32_t read_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) |
           (uint32_t)p[3];
}

static void write_be32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

FH1_EXPORT_PATCH_RESULT FH1PatchEmptyXexExportSlot(
    void *table, size_t table_size, uint16_t ordinal,
    uint32_t target_address, uint32_t *previous_value) {
    uint8_t *bytes = (uint8_t *)table;
    uint32_t image_base, count, base, index, current, relative;

    if (!table || table_size < XEX_EXPORT_HEADER_SIZE || !target_address ||
        (target_address & 3u)) {
        return FH1_EXPORT_PATCH_INVALID_ARGUMENT;
    }

    if (read_be32(bytes + 0x00) != XEX_EXPORT_MAGIC_0 ||
        read_be32(bytes + 0x04) != XEX_EXPORT_MAGIC_1 ||
        read_be32(bytes + 0x08) != XEX_EXPORT_MAGIC_2) {
        return FH1_EXPORT_PATCH_BAD_MAGIC;
    }

    image_base = read_be32(bytes + 0x20) << 16;
    count = read_be32(bytes + 0x24);
    base = read_be32(bytes + 0x28);

    if (count > (uint32_t)((table_size - XEX_EXPORT_HEADER_SIZE) / 4u)) {
        return FH1_EXPORT_PATCH_TABLE_TOO_SMALL;
    }
    if ((uint32_t)ordinal < base) {
        return FH1_EXPORT_PATCH_ORDINAL_OUT_OF_RANGE;
    }

    index = (uint32_t)ordinal - base;
    if (index >= count) {
        return FH1_EXPORT_PATCH_ORDINAL_OUT_OF_RANGE;
    }

    current = read_be32(bytes + XEX_EXPORT_HEADER_SIZE + index * 4u);
    if (previous_value) {
        *previous_value = current;
    }
    if (current != 0) {
        return FH1_EXPORT_PATCH_SLOT_OCCUPIED;
    }

    /*
     * XexGetProcedureAddress reconstructs the address as
     * ordOffset[index] + (imagebaseaddr << 16). Unsigned 32-bit subtraction
     * preserves that reconstruction even when the target is outside XAM's
     * own image, provided the caller uses the same 32-bit address space.
     */
    relative = target_address - image_base;
    if (!relative) {
        return FH1_EXPORT_PATCH_INVALID_TARGET;
    }

    write_be32(bytes + XEX_EXPORT_HEADER_SIZE + index * 4u, relative);
    return FH1_EXPORT_PATCH_OK;
}
