#include "fh1_xex_export_overlay.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}
static uint32_t get32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}
static void make_table(uint8_t *table, size_t size) {
    memset(table, 0, size);
    put32(table + 0x00, 0x48000000);
    put32(table + 0x04, 0x00485645);
    put32(table + 0x08, 0x48000000);
    put32(table + 0x20, 0x00008200); /* image base 0x82000000 */
    put32(table + 0x24, 3);
    put32(table + 0x28, 0x01F4);     /* first ordinal */
    put32(table + 0x2C, 0x00001000); /* existing export */
}


static void test_xex_header_locator(void) {
    uint8_t header[0x240] = {0};
    uint32_t table_va = 0;

    put32(header + 0x00, 0x58455832); /* XEX2 */
    put32(header + 0x08, 0x00000240); /* loaded header allocation size */
    put32(header + 0x10, 0x00000040); /* security-info offset */
    put32(header + 0x40, 0x00000184); /* security-info size */
    put32(header + 0x40 + 0x160, 0x82003000);
    assert(FH1GetXexExportTableAddress(header, &table_va) == FH1_EXPORT_PATCH_OK);
    assert(table_va == 0x82003000);

    put32(header, 0);
    assert(FH1GetXexExportTableAddress(header, &table_va) == FH1_EXPORT_PATCH_BAD_XEX_HEADER);
    put32(header, 0x58455832);
    put32(header + 0x40, 0x00000100);
    assert(FH1GetXexExportTableAddress(header, &table_va) == FH1_EXPORT_PATCH_BAD_SECURITY_INFO);
    put32(header + 0x40, 0x00000184);
    put32(header + 0x40 + 0x160, 0);
    assert(FH1GetXexExportTableAddress(header, &table_va) == FH1_EXPORT_PATCH_NO_EXPORT_TABLE);
    put32(header + 0x10, 0x00000200);
    assert(FH1GetXexExportTableAddress(header, &table_va) == FH1_EXPORT_PATCH_BAD_SECURITY_INFO);
}

static void test_loaded_module_bounds(void) {
    uint8_t entry[FH1_LDR_ENTRY_MIN_SIZE] = {0};
    uint8_t header[0x240] = {0};
    uint32_t header_address = 0, image_base = 0, image_size = 0;
    uint32_t table_va = 0, available = 0;

    put32(entry + 0x1C, 0x82000000); /* LDR_DATA_TABLE_ENTRY.ImageBase */
    put32(entry + 0x20, 0x00010000); /* SizeOfNtImage */
    put32(entry + 0x58, 0x90001000); /* XexHeaderBase */
    assert(FH1GetLoadedModuleImageInfo(entry, sizeof(entry), &header_address,
        &image_base, &image_size) == FH1_EXPORT_PATCH_OK);
    assert(header_address == 0x90001000);
    assert(image_base == 0x82000000 && image_size == 0x10000);

    assert(FH1GetLoadedModuleImageInfo(entry, 0x58, &header_address,
        &image_base, &image_size) == FH1_EXPORT_PATCH_INVALID_ARGUMENT);
    put32(entry + 0x20, 0);
    assert(FH1GetLoadedModuleImageInfo(entry, sizeof(entry), &header_address,
        &image_base, &image_size) == FH1_EXPORT_PATCH_INVALID_TABLE);
    put32(entry + 0x20, 0x10000);
    put32(entry + 0x58, 0);
    assert(FH1GetLoadedModuleImageInfo(entry, sizeof(entry), &header_address,
        &image_base, &image_size) == FH1_EXPORT_PATCH_INVALID_TABLE);

    put32(header + 0x00, 0x58455832);
    put32(header + 0x08, 0x240);
    put32(header + 0x10, 0x40);
    put32(header + 0x40, 0x184);
    put32(header + 0x40 + 0x160, 0x82003000);
    assert(FH1GetModuleExportTableBounds(header, 0x82000000, 0x10000,
        &table_va, &available) == FH1_EXPORT_PATCH_OK);
    assert(table_va == 0x82003000 && available == 0xD000);

    put32(header + 0x40 + 0x160, 0x8200FFF0);
    assert(FH1GetModuleExportTableBounds(header, 0x82000000, 0x10000,
        &table_va, &available) == FH1_EXPORT_PATCH_INVALID_TABLE);
    put32(header + 0x40 + 0x160, 0x81003000);
    assert(FH1GetModuleExportTableBounds(header, 0x82000000, 0x10000,
        &table_va, &available) == FH1_EXPORT_PATCH_INVALID_TABLE);
}

static void test_export_table_info(void) {
    uint8_t table[0x38];
    uint32_t image_base = 0, count = 0, base = 0, empty = 0;
    make_table(table, sizeof(table));
    assert(FH1GetXexExportTableInfo(table, sizeof(table), &image_base,
        &count, &base, &empty) == FH1_EXPORT_PATCH_OK);
    assert(image_base == 0x82000000);
    assert(count == 3 && base == 0x01F4 && empty == 2);
    assert(FH1GetXexExportTableInfo(table, 0x30, &image_base,
        &count, &base, &empty) == FH1_EXPORT_PATCH_TABLE_TOO_SMALL);
    put32(table + 0x28, 0x10000);
    assert(FH1GetXexExportTableInfo(table, sizeof(table), &image_base,
        &count, &base, &empty) == FH1_EXPORT_PATCH_INVALID_TABLE);
}


static void test_batch_installer(void) {
    uint8_t table[0x38];
    FH1_SHIM_EXPORT exports[] = {
        {0x01F4, 0x90002000}, /* occupied slot: preserve */
        {0x01F5, 0x90001000}, /* empty slot: install */
        {0x01F7, 0x90003000}, /* outside declared range */
    };
    FH1_SHIM_INSTALL_REPORT report = {0, 0, 0, 0};

    make_table(table, sizeof(table));
    assert(FH1InstallEmptyXexExportSlots(table, sizeof(table), 0x82000000,
        exports, sizeof(exports) / sizeof(exports[0]), &report) == FH1_EXPORT_PATCH_OK);
    assert(report.installed == 1);
    assert(report.already_present == 1);
    assert(report.out_of_range == 1);
    assert(report.rejected == 0);
    assert(get32(table + 0x2C) == 0x00001000);
    assert(get32(table + 0x30) == 0x0E001000);

    report = (FH1_SHIM_INSTALL_REPORT){0, 0, 0, 0};
    assert(FH1InstallEmptyXexExportSlots(table, sizeof(table), 0x82000000,
        exports, 2, &report) == FH1_EXPORT_PATCH_OK);
    assert(report.installed == 0 && report.already_present == 2);
}


static void test_extended_export_table_builder(void) {
    uint8_t source[0x38];
    uint8_t source_copy[0x38];
    uint8_t destination[0x40];
    uint8_t second_destination[0x40];
    uint8_t overlap_buffer[0x40];
    FH1_SHIM_EXPORT exports[] = {
        {0x01F5, 0x90001000}, /* existing empty slot */
        {0x01F8, 0x90002000}, /* newly extended slot */
    };
    FH1_SHIM_INSTALL_REPORT report = {0, 0, 0, 0};

    make_table(source, sizeof(source));
    memcpy(source_copy, source, sizeof(source));
    memset(destination, 0xA5, sizeof(destination));
    assert(FH1BuildExtendedXexExportTable(
        source, sizeof(source), destination, sizeof(destination),
        0x82000000, 5, exports, 2, &report) == FH1_EXPORT_PATCH_OK);
    assert(memcmp(source, source_copy, sizeof(source)) == 0);
    assert(get32(destination + 0x24) == 5);
    assert(get32(destination + 0x2C) == 0x00001000);
    assert(get32(destination + 0x30) == 0x0E001000);
    assert(get32(destination + 0x34) == 0);
    assert(get32(destination + 0x38) == 0);
    assert(get32(destination + 0x3C) == 0x0E002000);
    assert(report.installed == 2 && report.already_present == 0);
    assert(report.rejected == 0);

    report = (FH1_SHIM_INSTALL_REPORT){0, 0, 0, 0};
    assert(FH1BuildExtendedXexExportTable(
        destination, sizeof(destination), second_destination,
        sizeof(second_destination), 0x82000000, 5, exports, 2,
        &report) == FH1_EXPORT_PATCH_OK);
    assert(report.installed == 0 && report.already_present == 2);

    {
        FH1_SHIM_EXPORT conflict = {0x01F4, 0x90003000};
        memset(second_destination, 0x5A, sizeof(second_destination));
        assert(FH1BuildExtendedXexExportTable(
            source, sizeof(source), second_destination,
            sizeof(second_destination), 0x82000000, 5, &conflict, 1,
            NULL) == FH1_EXPORT_PATCH_SLOT_OCCUPIED);
        for (size_t i = 0; i < sizeof(second_destination); ++i)
            assert(second_destination[i] == 0x5A);
    }
    {
        FH1_SHIM_EXPORT outside = {0x01F9, 0x90003000};
        assert(FH1BuildExtendedXexExportTable(
            source, sizeof(source), second_destination,
            sizeof(second_destination), 0x82000000, 5, &outside, 1,
            NULL) == FH1_EXPORT_PATCH_ORDINAL_OUT_OF_RANGE);
    }
    assert(FH1BuildExtendedXexExportTable(
        source, sizeof(source), second_destination, sizeof(second_destination),
        0x82000000, 2, exports, 2, NULL) == FH1_EXPORT_PATCH_INVALID_TABLE);
    assert(FH1BuildExtendedXexExportTable(
        source, sizeof(source), second_destination, 0x3F,
        0x82000000, 5, exports, 2, NULL) == FH1_EXPORT_PATCH_TABLE_TOO_SMALL);
    make_table(overlap_buffer, sizeof(overlap_buffer));
    assert(FH1BuildExtendedXexExportTable(
        overlap_buffer, sizeof(source), overlap_buffer, sizeof(overlap_buffer),
        0x82000000, 5, exports, 2, NULL) == FH1_EXPORT_PATCH_INVALID_ARGUMENT);
}

static void test_export_table_pointer_redirect(void) {
    uint8_t header[0x240] = {0};
    uint32_t previous = 0;

    put32(header + 0x00, 0x58455832);
    put32(header + 0x08, 0x00000240);
    put32(header + 0x10, 0x00000040);
    put32(header + 0x40, 0x00000184);
    put32(header + 0x40 + 0x160, 0x82003000);

    assert(FH1RedirectXexExportTablePointer(
        header, 0x82003000, 0x90001000, &previous) == FH1_EXPORT_PATCH_OK);
    assert(previous == 0x82003000);
    assert(get32(header + 0x40 + 0x160) == 0x90001000);

    previous = 0;
    assert(FH1RedirectXexExportTablePointer(
        header, 0x82003000, 0x90002000, &previous) ==
        FH1_EXPORT_PATCH_SLOT_OCCUPIED);
    assert(previous == 0x90001000);
    assert(get32(header + 0x40 + 0x160) == 0x90001000);

    assert(FH1RedirectXexExportTablePointer(
        header, 0x90001000, 0x90002002, NULL) ==
        FH1_EXPORT_PATCH_INVALID_ARGUMENT);
    assert(FH1RedirectXexExportTablePointer(
        NULL, 0x82003000, 0x90001000, NULL) ==
        FH1_EXPORT_PATCH_INVALID_ARGUMENT);
}


static void test_kernel_table_extension_to_855(void) {
    enum { SOURCE_SIZE = 0xCA0, EXTENDED_SIZE = 0xD88 };
    uint8_t source[SOURCE_SIZE];
    uint8_t source_copy[SOURCE_SIZE];
    uint8_t extended[EXTENDED_SIZE];
    FH1_SHIM_EXPORT exports[] = {
        {781, 0x90003000}, /* existing empty kernel slot */
        {799, 0x90001000}, /* first out-of-range FH1 kernel import */
        {855, 0x90002000}, /* highest FH1 kernel import */
    };
    FH1_SHIM_INSTALL_REPORT report = {0, 0, 0, 0};

    memset(source, 0, sizeof(source));
    put32(source + 0x00, 0x48000000);
    put32(source + 0x04, 0x00485645);
    put32(source + 0x08, 0x48000000);
    put32(source + 0x20, 0x00008000);
    put32(source + 0x24, 797);
    put32(source + 0x28, 1);
    put32(source + 0x2C, 0x00001000);
    memcpy(source_copy, source, sizeof(source));
    memset(extended, 0xA5, sizeof(extended));

    assert(FH1BuildExtendedXexExportTable(
        source, sizeof(source), extended, sizeof(extended),
        0x80000000, 855, exports, 3, &report) == FH1_EXPORT_PATCH_OK);
    assert(memcmp(source, source_copy, sizeof(source)) == 0);
    assert(get32(extended + 0x24) == 855);
    assert(get32(extended + 0x2C) == 0x00001000);
    assert(get32(extended + 0x2C + (781 - 1) * 4) == 0x10003000);
    assert(get32(extended + 0x2C + (799 - 1) * 4) == 0x10001000);
    assert(get32(extended + 0x2C + (855 - 1) * 4) == 0x10002000);
    assert(report.installed == 3 && report.already_present == 0);
    assert(report.rejected == 0);
}

int main(void) {
    test_xex_header_locator();
    test_loaded_module_bounds();
    test_export_table_info();
    test_batch_installer();
    test_extended_export_table_builder();
    test_export_table_pointer_redirect();
    test_kernel_table_extension_to_855();
    uint8_t table[0x38];
    uint32_t previous = 0xFFFFFFFF;

    make_table(table, sizeof(table));
    assert(FH1PatchEmptyXexExportSlot(table, sizeof(table), 0x01F5,
        0x90001000, &previous) == FH1_EXPORT_PATCH_OK);
    assert(previous == 0);
    assert(get32(table + 0x30) == 0x0E001000);
    assert(get32(table + 0x2C) == 0x00001000);

    previous = 0;
    assert(FH1PatchEmptyXexExportSlot(table, sizeof(table), 0x01F5,
        0x90002000, &previous) == FH1_EXPORT_PATCH_SLOT_OCCUPIED);
    assert(previous == 0x0E001000);
    assert(get32(table + 0x30) == 0x0E001000);

    assert(FH1PatchEmptyXexExportSlot(table, sizeof(table), 0x01F7,
        0x90003000, NULL) == FH1_EXPORT_PATCH_ORDINAL_OUT_OF_RANGE);
    make_table(table, sizeof(table));
    assert(FH1PatchEmptyXexExportSlot(table, sizeof(table), 0x01F5,
        0x81000000, NULL) == FH1_EXPORT_PATCH_INVALID_TARGET);
    assert(FH1ReplaceXexExportSlot(table, sizeof(table), 0x01F4,
        0x81000000, NULL) == FH1_EXPORT_PATCH_INVALID_TARGET);

    make_table(table, sizeof(table));
    previous = 0;
    assert(FH1ReplaceXexExportSlot(table, sizeof(table), 0x01F4,
        0x90004000, &previous) == FH1_EXPORT_PATCH_OK);
    assert(previous == 0x00001000);
    assert(get32(table + 0x2C) == 0x0E004000);
    previous = 0xFFFFFFFF;
    assert(FH1ReplaceXexExportSlot(table, sizeof(table), 0x01F5,
        0x90005000, &previous) == FH1_EXPORT_PATCH_SLOT_EMPTY);
    assert(previous == 0);
    assert(get32(table + 0x30) == 0);
    assert(FH1PatchEmptyXexExportSlot(table, 0x30, 0x01F5,
        0x90001000, NULL) == FH1_EXPORT_PATCH_TABLE_TOO_SMALL);

    put32(table, 0);
    assert(FH1PatchEmptyXexExportSlot(table, sizeof(table), 0x01F5,
        0x90001000, NULL) == FH1_EXPORT_PATCH_BAD_EXPORT_TABLE);
    put32(table, 0x48000000);
    assert(FH1PatchEmptyXexExportSlot(table, sizeof(table), 0x01F5,
        0x90001002, NULL) == FH1_EXPORT_PATCH_INVALID_ARGUMENT);

    make_table(table, sizeof(table));
    put32(table + 0x28, 0x10000);
    assert(FH1PatchEmptyXexExportSlot(table, sizeof(table), 0x01F5,
        0x90001000, NULL) == FH1_EXPORT_PATCH_INVALID_TABLE);

    puts("XEX export overlay unit tests passed");
    return 0;
}
