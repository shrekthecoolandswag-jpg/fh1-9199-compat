/*
 * Resident FH1 compatibility system module.
 *
 * The module is loaded in the system process and starts a system worker from
 * DllMain. The worker locates the already-loaded kernel/XAM modules and, only
 * when the generated FH1 import manifest is exact, installs the shim overlay
 * before a title is launched. The system module must remain loaded.
 */
#include <stdint.h>
#include <stddef.h>
#include <xbox360/xboxkrnl.h>
#include <xbox360/xam.h>

#include "fh1_compat_installer.h"
#include "fh1_xex_export_overlay.h"
#include "fh1_import_candidates.h"

#define ORD_MM_QUERY_ADDRESS_PROTECT 0x00C4u
#define ORD_MM_SET_ADDRESS_PROTECT   0x00C7u

typedef uint32_t (*FH1_MM_QUERY_PROTECT_FN)(void *address);
typedef void (*FH1_MM_SET_PROTECT_FN)(void *address, uint32_t size,
                                      uint32_t protection);

static FH1_MM_QUERY_PROTECT_FN g_query_protect;
static FH1_MM_SET_PROTECT_FN g_set_protect;

static uint32_t query_protect(void *address) {
    return g_query_protect ? g_query_protect(address) : 0;
}

static void set_protect(void *address, uint32_t size, uint32_t protection) {
    if (g_set_protect) g_set_protect(address, size, protection);
}

static int module_export_table(PLDR_DATA_TABLE_ENTRY module,
                               void **table, size_t *table_size) {
    uint32_t image_base, image_end, table_va, export_image_base;
    uint32_t slot_count;
    if (!module || !module->ImageBase || !module->XexHeaderBase ||
        !table || !table_size) return 0;

    image_base = (uint32_t)(uintptr_t)module->ImageBase;
    image_end = image_base + module->SizeOfNtImage;
    if (image_end < image_base || module->SizeOfNtImage < 0x2Cu)
        return 0;

    if (FH1GetXexExportTableAddress(module->XexHeaderBase, &table_va) !=
        FH1_EXPORT_PATCH_OK || table_va < image_base ||
        table_va > image_end - 0x2Cu) return 0;

    if (FH1GetXexExportTableInfo((const void *)(uintptr_t)table_va,
            image_end - table_va, &export_image_base, &slot_count,
            NULL, NULL) != FH1_EXPORT_PATCH_OK ||
        export_image_base != image_base ||
        slot_count > (image_end - table_va - 0x2Cu) / 4u) return 0;

    *table = (void *)(uintptr_t)table_va;
    *table_size = image_end - table_va;
    return 1;
}

static int targets_resident_in_module(PLDR_DATA_TABLE_ENTRY module,
                                      const FH1_INSTALL_TARGETS *targets) {
    uint32_t image_base, image_end;
    const uint32_t *addresses = (const uint32_t *)targets;
    if (!module || !module->ImageBase || !targets) return 0;
    image_base = (uint32_t)(uintptr_t)module->ImageBase;
    image_end = image_base + module->SizeOfNtImage;
    if (image_end <= image_base) return 0;
    for (size_t i = 0; i < sizeof(*targets) / sizeof(uint32_t); ++i) {
        if (!addresses[i] || (addresses[i] & 3u) ||
            addresses[i] < image_base || addresses[i] >= image_end) return 0;
    }
    return 1;
}

static void fh1_compat_worker(void *context) {
    PLDR_DATA_TABLE_ENTRY self = (PLDR_DATA_TABLE_ENTRY)context;
    PLDR_DATA_TABLE_ENTRY kernel = NULL;
    PLDR_DATA_TABLE_ENTRY xam = NULL;
    void *kernel_table = NULL;
    void *xam_table = NULL;
    void *query_address = NULL;
    void *set_address = NULL;
    size_t kernel_table_size = 0;
    size_t xam_table_size = 0;
    FH1_INSTALL_TARGETS targets;
    FH1_INSTALL_RESULT result;
    FH1_INSTALL_STATUS status;

    (void)context;
    DbgPrint("fh1compat: resident system worker started\n");

#if !FH1_IMPORT_MANIFEST_EXACT
    DbgPrint("fh1compat: exact FH1 import manifest missing; installer remains disarmed\n");
    return;
#endif

    if (XexGetModuleHandle("xboxkrnl.exe", &kernel) < 0 || !kernel ||
        XexGetModuleHandle("xam.xex", &xam) < 0 || !xam) {
        DbgPrint("fh1compat: kernel/XAM module lookup failed\n");
        return;
    }

    if (!module_export_table(kernel, &kernel_table, &kernel_table_size) ||
        !module_export_table(xam, &xam_table, &xam_table_size)) {
        DbgPrint("fh1compat: export table validation failed\n");
        return;
    }

    if (XexGetProcedureAddress(kernel, ORD_MM_QUERY_ADDRESS_PROTECT,
                               &query_address) < 0 || !query_address ||
        XexGetProcedureAddress(kernel, ORD_MM_SET_ADDRESS_PROTECT,
                               &set_address) < 0 || !set_address) {
        DbgPrint("fh1compat: page-protection support unavailable\n");
        return;
    }

    g_query_protect = (FH1_MM_QUERY_PROTECT_FN)query_address;
    g_set_protect = (FH1_MM_SET_PROTECT_FN)set_address;
    FH1GetDefaultShimTargets(&targets);
    if (!targets_resident_in_module(self, &targets)) {
        DbgPrint("fh1compat: wrapper targets are not resident in this module\\n");
        return;
    }

    status = FH1InstallBeforeImportResolution(
        kernel_table, kernel_table_size, xam_table, xam_table_size,
        fh1_kernel_candidates, FH1_KERNEL_CANDIDATES_COUNT,
        fh1_xam_candidates, FH1_XAM_CANDIDATES_COUNT,
        FH1_IMPORT_MANIFEST_EXACT, &targets,
        query_protect, set_protect, &result);

    DbgPrint("fh1compat: pre-import installer status=%u patched=%u restored=%u\n",
             (unsigned)status, (unsigned)result.patched_count,
             (unsigned)result.restored_page_count);
}

BOOL DllMain(HANDLE module, DWORD reason, PVOID reserved) {
    HANDLE worker = NULL;
    NTSTATUS status;
    (void)reserved;

    if (reason != DLL_PROCESS_ATTACH) return TRUE;

    /* Avoid module lookup and export-table work in the loader's attach path. */
    status = ExCreateThread(&worker, 0x10000u, NULL, NULL,
                            fh1_compat_worker, module, EX_CREATE_FLAG_SYSTEM);
    if (!NT_SUCCESS(status) || !worker) {
        DbgPrint("fh1compat: failed to start system worker status=%08X\n",
                 (unsigned)status);
        return FALSE;
    }
    NtClose(worker);
    return TRUE;
}
