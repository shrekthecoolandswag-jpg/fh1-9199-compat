#include "fh1_compat_installer.h"
#include "fh1_xex_export_overlay.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define KERNEL_BASE 0x82000000u
#define XAM_BASE 0x90000000u
#define KERNEL_FIRST 0x00C4u
#define XAM_FIRST 0x01F4u
#define XAM_COUNT (0x03EFu - XAM_FIRST + 1u)
#define TABLE_BYTES(n) (0x2Cu + (n) * 4u)

static uint8_t kernel_table[TABLE_BYTES(4u)];
static uint8_t xam_table[TABLE_BYTES(XAM_COUNT)] __attribute__((aligned(4096)));
static uint32_t current_protection = 0x02u;
static int fail_query_protection;
static int fail_write_protection;
static int fail_restore_protection;

static void put_be32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static uint32_t get_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static void init_table(uint8_t *table, uint32_t count,
                       uint32_t first, uint32_t image_base) {
    memset(table, 0, TABLE_BYTES(count));
    put_be32(table + 0x00, 0x48000000u);
    put_be32(table + 0x04, 0x00485645u);
    put_be32(table + 0x08, 0x48000000u);
    put_be32(table + 0x20, image_base >> 16);
    put_be32(table + 0x24, count);
    put_be32(table + 0x28, first);
}

static void set_slot(uint8_t *table, uint32_t first,
                     uint16_t ordinal, uint32_t value) {
    put_be32(table + 0x2C + ((uint32_t)ordinal - first) * 4u, value);
}

static uint32_t query_protection(void *address) {
    (void)address;
    return fail_query_protection ? 0u : current_protection;
}

static void set_protection(void *address, uint32_t size, uint32_t protection) {
    (void)address;
    assert(size == FH1_INSTALL_PAGE_SIZE);
    if (protection == FH1_INSTALL_PAGE_READWRITE && fail_write_protection) return;
    if (protection != FH1_INSTALL_PAGE_READWRITE && fail_restore_protection) return;
    current_protection = protection;
}

static void init_fixture(void) {
    init_table(kernel_table, 4u, KERNEL_FIRST, KERNEL_BASE);
    set_slot(kernel_table, KERNEL_FIRST, 0x00C4u, 0x1000u);
    set_slot(kernel_table, KERNEL_FIRST, 0x00C7u, 0x2000u);

    init_table(xam_table, XAM_COUNT, XAM_FIRST, XAM_BASE);
    set_slot(xam_table, XAM_FIRST, 0x01F4u, 0x3000u);
    set_slot(xam_table, XAM_FIRST, 0x01F5u, 0x4000u);
    set_slot(xam_table, XAM_FIRST, 0x03EFu, 0x5000u);
    current_protection = 0x02u;
    fail_query_protection = 0;
    fail_write_protection = 0;
    fail_restore_protection = 0;
}

static FH1_INSTALL_STATUS build_plan(FH1_INSTALL_PLAN *plan,
                                     uint32_t target, int exact) {
    const uint16_t xam_imports[] = {0x01F4u};
    FH1_INSTALL_TARGETS targets;
    memset(&targets, 0, sizeof(targets));
    targets.xmsg_in_process_call = target;
    return FH1BuildXamShimInstallPlan(
        kernel_table, sizeof(kernel_table), xam_table, sizeof(xam_table),
        NULL, 0, xam_imports, 1, exact, &targets, plan);
}

static void test_provisional_manifest_rejected(void) {
    FH1_INSTALL_PLAN plan;
    init_fixture();
    assert(build_plan(&plan, XAM_BASE + 0x10000u, 0) ==
           FH1_INSTALL_PROVISIONAL_MANIFEST);
}

static void test_resident_external_target_and_below_base_rejection(void) {
    FH1_INSTALL_PLAN plan;
    init_fixture();
    assert(build_plan(&plan, 0x91001000u, 1) == FH1_INSTALL_OK);
    assert(build_plan(&plan, XAM_BASE - 4u, 1) ==
           FH1_INSTALL_UNSUPPORTED_MISSING_IMPORT);
}

static void test_wrapper_targets_must_be_resident_and_aligned(void) {
    FH1_INSTALL_TARGETS targets;
    targets = (FH1_INSTALL_TARGETS){
        0x91C00100u, 0x91C00104u, 0x91C00108u, 0x91C0010Cu,
        0x91C00110u, 0x91C00114u, 0x91C00118u, 0x91C0011Cu,
        0x91C00120u, 0x91C00124u
    };
    assert(FH1ValidateTargetsResidentInRange(
        &targets, 0x91C00000u, 0x10000u));
    targets.xam_voice_create = 0x91D00000u;
    assert(!FH1ValidateTargetsResidentInRange(
        &targets, 0x91C00000u, 0x10000u));
    targets.xam_voice_create = 0x91C00103u;
    assert(!FH1ValidateTargetsResidentInRange(
        &targets, 0x91C00000u, 0x10000u));
    targets.xam_voice_create = 0u;
    assert(!FH1ValidateTargetsResidentInRange(
        &targets, 0x91C00000u, 0x10000u));
    assert(!FH1ValidateTargetsResidentInRange(
        &targets, 0xFFFFF000u, 0x2000u));
}

static void test_duplicate_import_ordinals_rejected(void) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_TARGETS targets;
    const uint16_t imports[] = {0x01F4u, 0x01F4u};
    init_fixture();
    memset(&targets, 0, sizeof(targets));
    targets.xmsg_in_process_call = 0x91001000u;
    assert(FH1BuildXamShimInstallPlan(
        kernel_table, sizeof(kernel_table), xam_table, sizeof(xam_table),
        NULL, 0, imports, 2, 1, &targets, &plan) ==
        FH1_INSTALL_INVALID_ARGUMENT);
}

static void test_empty_slot_fill_plan(void) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_TARGETS targets;
    const uint16_t imports[] = {0x030Cu};
    init_fixture();
    memset(&targets, 0, sizeof(targets));
    targets.xam_voice_create = 0x91002000u;
    assert(FH1BuildXamShimInstallPlan(
        kernel_table, sizeof(kernel_table), xam_table, sizeof(xam_table),
        NULL, 0, imports, 1, 1, &targets, &plan) == FH1_INSTALL_OK);
    assert(plan.patch_count == 1u);
    assert(plan.patches[0].kind == FH1_INSTALL_FILL_EMPTY);
    assert(plan.patches[0].previous_value == 0u);
}

static void test_apply_and_restore_protection(void) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_RESULT result;
    init_fixture();
    assert(build_plan(&plan, XAM_BASE + 0x10000u, 1) == FH1_INSTALL_OK);
    assert(plan.patch_count == 1u);
    assert(plan.patches[0].kind == FH1_INSTALL_REPLACE_EXISTING);
    assert(plan.patches[0].previous_value == 0x3000u);

    result = FH1ApplyXamShimInstallPlan(
        xam_table, sizeof(xam_table), &plan,
        query_protection, set_protection);
    assert(result.status == FH1_INSTALL_OK);
    assert(result.patched_count == 1u);
    assert(result.restored_page_count >= 1u);
    assert(current_protection == 0x02u);
    assert(get_be32(xam_table + 0x2C) == 0x10000u);
}

static void test_missing_protection_query_fails_without_writes(void) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_RESULT result;
    init_fixture();
    assert(build_plan(&plan, 0x90010000u, 1) == FH1_INSTALL_OK);
    fail_query_protection = 1;
    result = FH1ApplyXamShimInstallPlan(
        xam_table, sizeof(xam_table), &plan,
        query_protection, set_protection);
    assert(result.status == FH1_INSTALL_PROTECTION_FAILED);
    assert(result.patched_count == 0u);
    assert(get_be32(xam_table + 0x2C) == 0x3000u);
}

static void test_page_write_enable_failure_fails_without_slot_changes(void) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_RESULT result;
    init_fixture();
    assert(build_plan(&plan, 0x90010000u, 1) == FH1_INSTALL_OK);
    fail_write_protection = 1;
    result = FH1ApplyXamShimInstallPlan(
        xam_table, sizeof(xam_table), &plan,
        query_protection, set_protection);
    assert(result.status == FH1_INSTALL_PROTECTION_FAILED);
    assert(result.patched_count == 0u);
    assert(current_protection == 0x02u);
    assert(get_be32(xam_table + 0x2C) == 0x3000u);
}

static void test_page_restore_failure_is_reported(void) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_RESULT result;
    init_fixture();
    assert(build_plan(&plan, 0x90010000u, 1) == FH1_INSTALL_OK);
    fail_restore_protection = 1;
    result = FH1ApplyXamShimInstallPlan(
        xam_table, sizeof(xam_table), &plan,
        query_protection, set_protection);
    assert(result.status == FH1_INSTALL_PROTECTION_RESTORE_FAILED);
    assert(result.patched_count == 1u);
    assert(current_protection == FH1_INSTALL_PAGE_READWRITE);
    assert(get_be32(xam_table + 0x2C) == 0x10000u);
}

static void test_preimport_entrypoint_applies_plan(void) {
    FH1_INSTALL_RESULT result;
    FH1_INSTALL_TARGETS targets;
    const uint16_t imports[] = {0x01F4u};
    init_fixture();
    memset(&targets, 0, sizeof(targets));
    targets.xmsg_in_process_call = 0x91001000u;
    assert(FH1InstallBeforeImportResolution(
        kernel_table, sizeof(kernel_table), xam_table, sizeof(xam_table),
        NULL, 0, imports, 1, 1, &targets,
        query_protection, set_protection, &result) == FH1_INSTALL_OK);
    assert(result.status == FH1_INSTALL_OK);
    assert(result.patched_count == 1u);
    assert(get_be32(xam_table + 0x2C) == 0x01001000u);
    assert(current_protection == 0x02u);
}

static void test_invalid_patch_kind_rejected_before_protection_change(void) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_RESULT result;
    init_fixture();
    assert(build_plan(&plan, 0x91001000u, 1) == FH1_INSTALL_OK);
    plan.patches[0].kind = 99u;
    result = FH1ApplyXamShimInstallPlan(
        xam_table, sizeof(xam_table), &plan,
        query_protection, set_protection);
    assert(result.status == FH1_INSTALL_PATCH_FAILED);
    assert(result.restored_page_count == 0u);
    assert(current_protection == 0x02u);
    assert(get_be32(xam_table + 0x2C) == 0x3000u);
}

static void test_tampered_plan_target_rejected_and_rolled_back(void) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_RESULT result;
    init_fixture();
    assert(build_plan(&plan, XAM_BASE + 0x10000u, 1) == FH1_INSTALL_OK);
    plan.patches[0].target_address = XAM_BASE - 4u;
    result = FH1ApplyXamShimInstallPlan(
        xam_table, sizeof(xam_table), &plan,
        query_protection, set_protection);
    assert(result.status == FH1_INSTALL_PATCH_FAILED);
    assert(result.patched_count == 0u);
    assert(current_protection == 0x02u);
    assert(get_be32(xam_table + 0x2C) == 0x3000u);
}

int main(void) {
    test_provisional_manifest_rejected();
    test_resident_external_target_and_below_base_rejection();
    test_wrapper_targets_must_be_resident_and_aligned();
    test_duplicate_import_ordinals_rejected();
    test_empty_slot_fill_plan();
    test_apply_and_restore_protection();
    test_missing_protection_query_fails_without_writes();
    test_page_write_enable_failure_fails_without_slot_changes();
    test_page_restore_failure_is_reported();
    test_preimport_entrypoint_applies_plan();
    test_invalid_patch_kind_rejected_before_protection_change();
    test_tampered_plan_target_rejected_and_rolled_back();
    puts("FH1 installer host tests passed");
    return 0;
}
