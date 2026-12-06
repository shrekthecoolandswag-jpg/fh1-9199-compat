#ifndef FH1_COMPAT_INSTALLER_H
#define FH1_COMPAT_INSTALLER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FH1_INSTALL_MAX_PATCHES 16u
#define FH1_INSTALL_MAX_PAGES 64u
#define FH1_INSTALL_PAGE_SIZE 0x1000u
#define FH1_INSTALL_PAGE_READWRITE 0x04u

typedef enum FH1_INSTALL_STATUS {
    FH1_INSTALL_OK = 0,
    FH1_INSTALL_PROVISIONAL_MANIFEST,
    FH1_INSTALL_INVALID_ARGUMENT,
    FH1_INSTALL_BAD_EXPORT_TABLE,
    FH1_INSTALL_MISSING_KERNEL_IMPORT,
    FH1_INSTALL_MISSING_XAM_IMPORT,
    FH1_INSTALL_UNSUPPORTED_MISSING_IMPORT,
    FH1_INSTALL_SUPPORT_API_MISSING,
    FH1_INSTALL_TOO_MANY_PATCHES,
    FH1_INSTALL_PROTECTION_FAILED,
    FH1_INSTALL_PATCH_FAILED,
    FH1_INSTALL_PROTECTION_RESTORE_FAILED,
    FH1_INSTALL_ROLLBACK_FAILED
} FH1_INSTALL_STATUS;

typedef enum FH1_INSTALL_PATCH_KIND {
    FH1_INSTALL_FILL_EMPTY = 1,
    FH1_INSTALL_REPLACE_EXISTING = 2
} FH1_INSTALL_PATCH_KIND;

typedef struct FH1_INSTALL_TARGETS {
    uint32_t xam_nui_get_device_status;
    uint32_t xam_xstudio_request;
    uint32_t xam_voice_is_active_process;
    uint32_t xam_voice_create;
    uint32_t xam_voice_headset_present;
    uint32_t xam_voice_close;
    uint32_t xmsg_in_process_call;
    uint32_t xmsg_system_process_call;
    uint32_t xmsg_start_io_request;
    uint32_t xmsg_start_io_request_ex;
} FH1_INSTALL_TARGETS;

typedef struct FH1_INSTALL_PATCH {
    uint16_t ordinal;
    uint16_t kind;
    uint32_t target_address;
    uint32_t previous_value;
} FH1_INSTALL_PATCH;

typedef struct FH1_INSTALL_PLAN {
    uint32_t xam_image_base;
    uint32_t xam_slot_count;
    uint32_t xam_base_ordinal;
    uint32_t xam_table_size;
    uint32_t original_xmsg_in_process_call;
    uint32_t original_xmsg_system_process_call;
    uint32_t original_xmsg_start_io_request;
    uint32_t original_xmsg_start_io_request_ex;
    uint32_t original_xmsg_complete_io_request;
    uint32_t original_rtl_set_last_error;
    uint32_t patch_count;
    FH1_INSTALL_PATCH patches[FH1_INSTALL_MAX_PATCHES];
} FH1_INSTALL_PLAN;

typedef struct FH1_INSTALL_RESULT {
    FH1_INSTALL_STATUS status;
    uint32_t patched_count;
    uint32_t restored_page_count;
    uint32_t original_xmsg_in_process_call;
    uint32_t original_xmsg_system_process_call;
    uint32_t original_xmsg_start_io_request;
    uint32_t original_xmsg_start_io_request_ex;
    uint32_t original_xmsg_complete_io_request;
    uint32_t original_rtl_set_last_error;
} FH1_INSTALL_RESULT;

typedef uint32_t (*FH1_QUERY_ADDRESS_PROTECT)(void *address);
typedef void (*FH1_SET_ADDRESS_PROTECT)(void *address, uint32_t size,
                                        uint32_t protection);

/* Builds a fail-closed plan. It never writes to the export tables. */
FH1_INSTALL_STATUS FH1BuildXamShimInstallPlan(
    const void *kernel_table, size_t kernel_table_size,
    const void *xam_table, size_t xam_table_size,
    const uint16_t *kernel_imports, size_t kernel_import_count,
    const uint16_t *xam_imports, size_t xam_import_count,
    int manifest_is_exact, const FH1_INSTALL_TARGETS *targets,
    FH1_INSTALL_PLAN *plan);

/* Applies a validated plan to the XAM export table, restoring page
 * protections and rolling back slot values if an intermediate write fails. */
FH1_INSTALL_RESULT FH1ApplyXamShimInstallPlan(
    void *xam_table, size_t xam_table_size, const FH1_INSTALL_PLAN *plan,
    FH1_QUERY_ADDRESS_PROTECT query_protect,
    FH1_SET_ADDRESS_PROTECT set_protect);


/* Resident-plugin entry point for the pre-import phase. The caller must have
 * already located the loaded kernel/XAM export tables and must invoke this
 * before the title loader resolves any FH1 imports. The wrapper module must
 * remain loaded for the lifetime of the patched exports. */
FH1_INSTALL_STATUS FH1InstallBeforeImportResolution(
    const void *kernel_table, size_t kernel_table_size,
    void *xam_table, size_t xam_table_size,
    const uint16_t *kernel_imports, size_t kernel_import_count,
    const uint16_t *xam_imports, size_t xam_import_count,
    int manifest_is_exact, const FH1_INSTALL_TARGETS *targets,
    FH1_QUERY_ADDRESS_PROTECT query_protect,
    FH1_SET_ADDRESS_PROTECT set_protect,
    FH1_INSTALL_RESULT *result);

/* Verifies every wrapper target is aligned and inside the resident module image. */
int FH1ValidateTargetsResidentInRange(const FH1_INSTALL_TARGETS *targets,
                                     uint32_t image_base, uint32_t image_size);

/* Returns addresses of this module's forwarding wrappers. The module must be
 * loaded in a system address range above the XAM image base and remain resident
 * for as long as any patched export can be called. Caller must verify this. */
void FH1GetDefaultShimTargets(FH1_INSTALL_TARGETS *targets);

#ifdef __cplusplus
}
#endif

#endif
