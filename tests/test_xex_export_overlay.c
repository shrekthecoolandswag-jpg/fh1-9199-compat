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

int main(void) {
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
    assert(FH1PatchEmptyXexExportSlot(table, 0x30, 0x01F5,
        0x90001000, NULL) == FH1_EXPORT_PATCH_TABLE_TOO_SMALL);

    put32(table, 0);
    assert(FH1PatchEmptyXexExportSlot(table, sizeof(table), 0x01F5,
        0x90001000, NULL) == FH1_EXPORT_PATCH_BAD_MAGIC);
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
