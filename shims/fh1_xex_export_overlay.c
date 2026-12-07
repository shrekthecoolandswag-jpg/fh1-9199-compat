#include "fh1_xex_export_overlay.h"

#define XEX2_MAGIC 0x58455832u
#define XEX_SECURITY_EXPORT_TABLE_OFFSET 0x160u
#define XEX_SECURITY_MIN_SIZE 0x164u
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
#if defined(__powerpc__) || defined(__PPC__) || defined(__ppc__)
    /* Export slots are naturally aligned; a single 32-bit store avoids a
     * transient partially-written pointer while the loader reads the table. */
    *(volatile uint32_t *)p = value;
#else
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
#endif
}

FH1_EXPORT_PATCH_RESULT FH1GetLoadedModuleImageInfo(
    const void *loader_entry, size_t loader_entry_size,
    uint32_t *xex_header_address, uint32_t *image_base,
    uint32_t *image_size) {
    const uint8_t *entry = (const uint8_t *)loader_entry;
    uint32_t header_address, base, size;
    uint64_t image_end;

    if (!entry || loader_entry_size < FH1_LDR_ENTRY_MIN_SIZE ||
        !xex_header_address || !image_base || !image_size) {
        return FH1_EXPORT_PATCH_INVALID_ARGUMENT;
    }

    /* LDR_DATA_TABLE_ENTRY is a big-endian 32-bit kernel structure. */
    base = read_be32(entry + 0x1Cu);
    size = read_be32(entry + 0x20u);
    header_address = read_be32(entry + 0x58u);
    image_end = (uint64_t)base + (uint64_t)size;

    if (!header_address || (header_address & 3u) || !base || !size ||
        image_end > 0x100000000ull) {
        return FH1_EXPORT_PATCH_INVALID_TABLE;
    }

    *xex_header_address = header_address;
    *image_base = base;
    *image_size = size;
    return FH1_EXPORT_PATCH_OK;
}

FH1_EXPORT_PATCH_RESULT FH1GetModuleExportTableBounds(
    const void *xex_header, uint32_t image_base, uint32_t image_size,
    uint32_t *table_virtual_address, uint32_t *available_size) {
    uint32_t table_va = 0;
    uint64_t image_end;
    FH1_EXPORT_PATCH_RESULT result;

    if (!xex_header || !image_base || !image_size ||
        !table_virtual_address || !available_size) {
        return FH1_EXPORT_PATCH_INVALID_ARGUMENT;
    }

    result = FH1GetXexExportTableAddress(xex_header, &table_va);
    if (result != FH1_EXPORT_PATCH_OK) return result;

    image_end = (uint64_t)image_base + (uint64_t)image_size;
    if (image_end > 0x100000000ull || table_va < image_base ||
        (uint64_t)table_va + XEX_EXPORT_HEADER_SIZE > image_end) {
        return FH1_EXPORT_PATCH_INVALID_TABLE;
    }

    *table_virtual_address = table_va;
    *available_size = (uint32_t)(image_end - table_va);
    return FH1_EXPORT_PATCH_OK;
}

FH1_EXPORT_PATCH_RESULT FH1GetXexExportTableAddress(
    const void *xex_header, uint32_t *table_virtual_address) {
    const uint8_t *header = (const uint8_t *)xex_header;
    uint32_t header_size, security_offset, security_size, table_va;

    if (!header || !table_virtual_address) {
        return FH1_EXPORT_PATCH_INVALID_ARGUMENT;
    }
    if (read_be32(header) != XEX2_MAGIC) {
        return FH1_EXPORT_PATCH_BAD_XEX_HEADER;
    }

    header_size = read_be32(header + 0x08);
    security_offset = read_be32(header + 0x10);
    /* Security info is part of the loaded XEX header allocation. */
    if (header_size < 0x18 || header_size > 0x01000000u ||
        security_offset < 0x18 || security_offset > header_size ||
        (security_offset & 3u)) {
        return FH1_EXPORT_PATCH_BAD_XEX_HEADER;
    }

    security_size = read_be32(header + security_offset);
    if (security_size < XEX_SECURITY_MIN_SIZE ||
        security_size > header_size - security_offset) {
        return FH1_EXPORT_PATCH_BAD_SECURITY_INFO;
    }

    table_va = read_be32(header + security_offset +
                         XEX_SECURITY_EXPORT_TABLE_OFFSET);
    if (!table_va) {
        return FH1_EXPORT_PATCH_NO_EXPORT_TABLE;
    }

    *table_virtual_address = table_va;
    return FH1_EXPORT_PATCH_OK;
}

FH1_EXPORT_PATCH_RESULT FH1GetXexExportTableInfo(
    const void *table, size_t available_size,
    uint32_t *image_base, uint32_t *slot_count,
    uint32_t *base_ordinal, uint32_t *empty_slots) {
    const uint8_t *bytes = (const uint8_t *)table;
    uint32_t count, base, imagebase_word, empty = 0;

    if (!bytes || available_size < XEX_EXPORT_HEADER_SIZE) {
        return FH1_EXPORT_PATCH_INVALID_ARGUMENT;
    }
    if (read_be32(bytes + 0x00) != XEX_EXPORT_MAGIC_0 ||
        read_be32(bytes + 0x04) != XEX_EXPORT_MAGIC_1 ||
        read_be32(bytes + 0x08) != XEX_EXPORT_MAGIC_2) {
        return FH1_EXPORT_PATCH_BAD_EXPORT_TABLE;
    }

    imagebase_word = read_be32(bytes + 0x20);
    count = read_be32(bytes + 0x24);
    base = read_be32(bytes + 0x28);
    if (!imagebase_word || imagebase_word > 0xFFFFu ||
        base > 0xFFFFu || count > 0x10000u - base) {
        return FH1_EXPORT_PATCH_INVALID_TABLE;
    }
    if (count > (available_size - XEX_EXPORT_HEADER_SIZE) / 4u) {
        return FH1_EXPORT_PATCH_TABLE_TOO_SMALL;
    }

    for (uint32_t i = 0; i < count; ++i) {
        if (read_be32(bytes + XEX_EXPORT_HEADER_SIZE + i * 4u) == 0) {
            ++empty;
        }
    }

    if (image_base) {
        *image_base = imagebase_word << 16;
    }
    if (slot_count) {
        *slot_count = count;
    }
    if (base_ordinal) {
        *base_ordinal = base;
    }
    if (empty_slots) {
        *empty_slots = empty;
    }
    return FH1_EXPORT_PATCH_OK;
}


FH1_EXPORT_PATCH_RESULT FH1InstallEmptyXexExportSlots(
    void *table, size_t table_size, uint32_t module_image_base,
    const FH1_SHIM_EXPORT *exports, size_t export_count,
    FH1_SHIM_INSTALL_REPORT *report) {
    uint32_t image_base = 0;
    FH1_SHIM_INSTALL_REPORT local_report = {0, 0, 0, 0};
    FH1_EXPORT_PATCH_RESULT result;

    if (!table || !module_image_base || (export_count && !exports) ||
        export_count > 0x10000u) {
        return FH1_EXPORT_PATCH_INVALID_ARGUMENT;
    }

    result = FH1GetXexExportTableInfo(table, table_size, &image_base,
                                     NULL, NULL, NULL);
    if (result != FH1_EXPORT_PATCH_OK || image_base != module_image_base) {
        return FH1_EXPORT_PATCH_INVALID_TABLE;
    }

    for (size_t i = 0; i < export_count; ++i) {
        uint32_t previous = 0;
        result = FH1PatchEmptyXexExportSlot(
            table, table_size, exports[i].ordinal,
            exports[i].target_address, &previous);
        if (result == FH1_EXPORT_PATCH_OK) {
            local_report.installed++;
        } else if (result == FH1_EXPORT_PATCH_SLOT_OCCUPIED) {
            local_report.already_present++;
        } else if (result == FH1_EXPORT_PATCH_ORDINAL_OUT_OF_RANGE) {
            local_report.out_of_range++;
        } else {
            local_report.rejected++;
            if (report) {
                *report = local_report;
            }
            return result;
        }
    }

    if (report) {
        *report = local_report;
    }
    return FH1_EXPORT_PATCH_OK;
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
        return FH1_EXPORT_PATCH_BAD_EXPORT_TABLE;
    }

    {
        uint32_t imagebase_word = read_be32(bytes + 0x20);
        if (!imagebase_word || imagebase_word > 0xFFFFu) {
            return FH1_EXPORT_PATCH_INVALID_TABLE;
        }
        image_base = imagebase_word << 16;
    }
    count = read_be32(bytes + 0x24);
    base = read_be32(bytes + 0x28);

    if (base > 0xFFFFu || count > 0x10000u - base) {
        return FH1_EXPORT_PATCH_INVALID_TABLE;
    }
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

    if (target_address < image_base) {
        return FH1_EXPORT_PATCH_INVALID_TARGET;
    }
    relative = target_address - image_base;
    if (!relative) {
        return FH1_EXPORT_PATCH_INVALID_TARGET;
    }

    write_be32(bytes + XEX_EXPORT_HEADER_SIZE + index * 4u, relative);
    return FH1_EXPORT_PATCH_OK;
}


FH1_EXPORT_PATCH_RESULT FH1ReplaceXexExportSlot(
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
        return FH1_EXPORT_PATCH_BAD_EXPORT_TABLE;
    }

    {
        uint32_t imagebase_word = read_be32(bytes + 0x20);
        if (!imagebase_word || imagebase_word > 0xFFFFu) {
            return FH1_EXPORT_PATCH_INVALID_TABLE;
        }
        image_base = imagebase_word << 16;
    }
    count = read_be32(bytes + 0x24);
    base = read_be32(bytes + 0x28);
    if (base > 0xFFFFu || count > 0x10000u - base) {
        return FH1_EXPORT_PATCH_INVALID_TABLE;
    }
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
    if (previous_value) *previous_value = current;
    if (!current) return FH1_EXPORT_PATCH_SLOT_EMPTY;

    if (target_address < image_base) return FH1_EXPORT_PATCH_INVALID_TARGET;
    relative = target_address - image_base;
    if (!relative) return FH1_EXPORT_PATCH_INVALID_TARGET;
    write_be32(bytes + XEX_EXPORT_HEADER_SIZE + index * 4u, relative);
    return FH1_EXPORT_PATCH_OK;
}


FH1_EXPORT_PATCH_RESULT FH1SetXexExportSlotValue(
    void *table, size_t table_size, uint16_t ordinal, uint32_t relative_value) {
    uint8_t *bytes = (uint8_t *)table;
    uint32_t count, base, index;

    if (!table || table_size < XEX_EXPORT_HEADER_SIZE) {
        return FH1_EXPORT_PATCH_INVALID_ARGUMENT;
    }
    if (read_be32(bytes + 0x00) != XEX_EXPORT_MAGIC_0 ||
        read_be32(bytes + 0x04) != XEX_EXPORT_MAGIC_1 ||
        read_be32(bytes + 0x08) != XEX_EXPORT_MAGIC_2) {
        return FH1_EXPORT_PATCH_BAD_EXPORT_TABLE;
    }

    count = read_be32(bytes + 0x24);
    base = read_be32(bytes + 0x28);
    if (base > 0xFFFFu || count > 0x10000u - base) {
        return FH1_EXPORT_PATCH_INVALID_TABLE;
    }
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

    write_be32(bytes + XEX_EXPORT_HEADER_SIZE + index * 4u, relative_value);
    return FH1_EXPORT_PATCH_OK;
}


FH1_EXPORT_PATCH_RESULT FH1BuildExtendedXexExportTable(
    const void *source_table, size_t source_table_size,
    void *destination_table, size_t destination_table_size,
    uint32_t module_image_base, uint32_t target_slot_count,
    const FH1_SHIM_EXPORT *exports, size_t export_count,
    FH1_SHIM_INSTALL_REPORT *report) {
    const uint8_t *source = (const uint8_t *)source_table;
    uint8_t *destination = (uint8_t *)destination_table;
    FH1_SHIM_INSTALL_REPORT local_report = {0, 0, 0, 0};
    uint32_t table_image_base = 0, source_slot_count = 0, base_ordinal = 0;
    uint64_t source_bytes, destination_bytes;
    uintptr_t source_start, destination_start;
    FH1_EXPORT_PATCH_RESULT result;

    if (!source || !destination || !module_image_base ||
        (export_count && !exports) || export_count > 0x10000u ||
        ((uintptr_t)source & 3u) || ((uintptr_t)destination & 3u) ||
        !target_slot_count) {
        return FH1_EXPORT_PATCH_INVALID_ARGUMENT;
    }

    result = FH1GetXexExportTableInfo(
        source, source_table_size, &table_image_base,
        &source_slot_count, &base_ordinal, NULL);
    if (result != FH1_EXPORT_PATCH_OK) return result;
    if (table_image_base != module_image_base ||
        target_slot_count < source_slot_count ||
        base_ordinal > 0xFFFFu ||
        target_slot_count > 0x10000u - base_ordinal) {
        return FH1_EXPORT_PATCH_INVALID_TABLE;
    }

    source_bytes = (uint64_t)XEX_EXPORT_HEADER_SIZE +
                   (uint64_t)source_slot_count * 4u;
    destination_bytes = (uint64_t)XEX_EXPORT_HEADER_SIZE +
                        (uint64_t)target_slot_count * 4u;
    if (source_bytes > source_table_size) {
        return FH1_EXPORT_PATCH_TABLE_TOO_SMALL;
    }
    if (destination_bytes > destination_table_size ||
        destination_bytes > 0xFFFFFFFFu) {
        return FH1_EXPORT_PATCH_TABLE_TOO_SMALL;
    }
    source_start = (uintptr_t)source;
    destination_start = (uintptr_t)destination;
    if (source_bytes > (uint64_t)UINTPTR_MAX - source_start ||
        destination_bytes > (uint64_t)UINTPTR_MAX - destination_start) {
        return FH1_EXPORT_PATCH_INVALID_ARGUMENT;
    }
    if (source_start < destination_start + (uintptr_t)destination_bytes &&
        destination_start < source_start + (uintptr_t)source_bytes) {
        return FH1_EXPORT_PATCH_INVALID_ARGUMENT;
    }

    /* Validate every requested slot before touching the destination. */
    for (size_t i = 0; i < export_count; ++i) {
        uint32_t ordinal = exports[i].ordinal;
        uint32_t relative, index, current = 0;

        if (!exports[i].target_address || (exports[i].target_address & 3u) ||
            exports[i].target_address < module_image_base) {
            local_report.rejected++;
            if (report) *report = local_report;
            return FH1_EXPORT_PATCH_INVALID_TARGET;
        }
        relative = exports[i].target_address - module_image_base;
        if (!relative || ordinal < base_ordinal ||
            ordinal >= base_ordinal + target_slot_count) {
            local_report.rejected++;
            if (report) *report = local_report;
            return ordinal < base_ordinal ||
                   ordinal >= base_ordinal + target_slot_count
                ? FH1_EXPORT_PATCH_ORDINAL_OUT_OF_RANGE
                : FH1_EXPORT_PATCH_INVALID_TARGET;
        }

        index = ordinal - base_ordinal;
        if (index < source_slot_count) {
            current = read_be32(source + XEX_EXPORT_HEADER_SIZE + index * 4u);
        }
        if (current && current != relative) {
            local_report.rejected++;
            if (report) *report = local_report;
            return FH1_EXPORT_PATCH_SLOT_OCCUPIED;
        }

        for (size_t j = 0; j < i; ++j) {
            if (exports[j].ordinal == exports[i].ordinal &&
                exports[j].target_address != exports[i].target_address) {
                local_report.rejected++;
                if (report) *report = local_report;
                return FH1_EXPORT_PATCH_SLOT_OCCUPIED;
            }
        }
    }

    for (size_t i = 0; i < (size_t)source_bytes; ++i)
        destination[i] = source[i];
    for (size_t i = (size_t)source_bytes;
         i < (size_t)destination_bytes; ++i)
        destination[i] = 0;
    write_be32(destination + 0x24u, target_slot_count);

    for (size_t i = 0; i < export_count; ++i) {
        uint32_t index = (uint32_t)exports[i].ordinal - base_ordinal;
        uint8_t *slot = destination + XEX_EXPORT_HEADER_SIZE + index * 4u;
        uint32_t current = read_be32(slot);
        uint32_t relative = exports[i].target_address - module_image_base;
        if (current == relative) {
            local_report.already_present++;
        } else {
            write_be32(slot, relative);
            local_report.installed++;
        }
    }

    if (report) *report = local_report;
    return FH1_EXPORT_PATCH_OK;
}

FH1_EXPORT_PATCH_RESULT FH1RedirectXexExportTablePointer(
    void *xex_header, uint32_t expected_old_table_va,
    uint32_t new_table_va, uint32_t *previous_table_va) {
    uint8_t *header = (uint8_t *)xex_header;
    uint32_t current_table_va = 0;
    uint32_t security_offset;

    if (!header || !expected_old_table_va || !new_table_va ||
        (new_table_va & 3u)) {
        return FH1_EXPORT_PATCH_INVALID_ARGUMENT;
    }

    if (FH1GetXexExportTableAddress(
            header, &current_table_va) != FH1_EXPORT_PATCH_OK) {
        return FH1_EXPORT_PATCH_BAD_XEX_HEADER;
    }
    if (previous_table_va) *previous_table_va = current_table_va;
    if (current_table_va != expected_old_table_va) {
        return FH1_EXPORT_PATCH_SLOT_OCCUPIED;
    }

    security_offset = read_be32(header + 0x10u);
    write_be32(header + security_offset +
               XEX_SECURITY_EXPORT_TABLE_OFFSET, new_table_va);
    return FH1_EXPORT_PATCH_OK;
}
