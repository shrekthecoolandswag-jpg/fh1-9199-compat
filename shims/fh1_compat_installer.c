#include "fh1_compat_installer.h"
#include "fh1_xam_shims.h"
#include "fh1_xex_export_overlay.h"

/* Build this as a resident system-range plugin before the title is loaded.
 * Export entries store XAM-base-relative offsets, so wrapper addresses must
 * be above the XAM base and the owning plugin must remain loaded. */

#define XEX_EXPORT_HEADER_SIZE 0x2Cu
#define ORD_MMQ_ADDRESS_PROTECT 0x00C4u
#define ORD_MMS_ADDRESS_PROTECT 0x00C7u
#define ORD_XMSG_COMPLETE_IO_REQUEST 0x01F5u
#define ORD_RTL_SET_LAST_ERROR 0x03EFu

typedef uint32_t (*FH1_XMsgCompleteIORequestFn)(
    void *overlapped, uint32_t result, uint32_t extended_error, uint32_t length);
typedef void (*FH1_RtlSetLastErrorFn)(uint32_t error);

static FH1_XMsgSystemProcessCallFn g_original_xmsg_system_process_call;
static FH1_XMsgInProcessCallFn g_original_xmsg_in_process_call;
static FH1_XMsgStartIORequestFn g_original_xmsg_start_io_request;
static FH1_XMsgStartIORequestExFn g_original_xmsg_start_io_request_ex;
static FH1_XMsgCompleteIORequestFn g_original_xmsg_complete_io_request;
static FH1_RtlSetLastErrorFn g_original_rtl_set_last_error;

static uint32_t read_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) |
           (uint32_t)p[3];
}

static int get_slot_value(const void *table, size_t table_size,
                          uint32_t base, uint32_t count,
                          uint16_t ordinal, uint32_t *value) {
    uint32_t index;
    const uint8_t *bytes = (const uint8_t *)table;

    if (!table || !value || (uint32_t)ordinal < base) return 0;
    index = (uint32_t)ordinal - base;
    if (index >= count ||
        count > (table_size - XEX_EXPORT_HEADER_SIZE) / 4u) return 0;
    *value = read_be32(bytes + XEX_EXPORT_HEADER_SIZE + index * 4u);
    return 1;
}

static int append_patch(FH1_INSTALL_PLAN *plan, uint16_t ordinal,
                        uint16_t kind, uint32_t target, uint32_t previous) {
    FH1_INSTALL_PATCH *patch;
    if (plan->patch_count >= FH1_INSTALL_MAX_PATCHES) return 0;
    patch = &plan->patches[plan->patch_count++];
    patch->ordinal = ordinal;
    patch->kind = kind;
    patch->target_address = target;
    patch->previous_value = previous;
    return 1;
}

static uint32_t shim_target_for_ordinal(const FH1_INSTALL_TARGETS *t,
                                        uint16_t ordinal) {
    switch (ordinal) {
    case 0x0885: return t->xam_nui_get_device_status;
    case 0x0686: return t->xam_xstudio_request;
    case 0x0497: return t->xam_voice_is_active_process;
    case 0x030C: return t->xam_voice_create;
    case 0x030D: return t->xam_voice_headset_present;
    case 0x030F: return t->xam_voice_close;
    case 0x01F4: return t->xmsg_in_process_call;
    case 0x01F6: return t->xmsg_system_process_call;
    case 0x01F7: return t->xmsg_start_io_request;
    case 0x01FC: return t->xmsg_start_io_request_ex;
    default: return 0;
    }
}

static int is_xmsg_wrapper(uint16_t ordinal) {
    return ordinal == 0x01F4 || ordinal == 0x01F6 ||
           ordinal == 0x01F7 || ordinal == 0x01FC;
}

static int require_export(const void *table, size_t table_size,
                          uint32_t base, uint32_t count, uint16_t ordinal,
                          uint32_t *value) {
    return get_slot_value(table, table_size, base, count, ordinal, value) &&
           *value != 0;
}

FH1_INSTALL_STATUS FH1BuildXamShimInstallPlan(
    const void *kernel_table, size_t kernel_table_size,
    const void *xam_table, size_t xam_table_size,
    const uint16_t *kernel_imports, size_t kernel_import_count,
    const uint16_t *xam_imports, size_t xam_import_count,
    int manifest_is_exact, const FH1_INSTALL_TARGETS *targets,
    FH1_INSTALL_PLAN *plan) {
    uint32_t kernel_image_base, kernel_count, kernel_base, kernel_empty;
    uint32_t xam_image_base, xam_count, xam_base, xam_empty;
    uint32_t value;

    if (!manifest_is_exact) return FH1_INSTALL_PROVISIONAL_MANIFEST;
    if (!kernel_table || !xam_table || !targets || !plan ||
        (kernel_import_count && !kernel_imports) ||
        (xam_import_count && !xam_imports)) {
        return FH1_INSTALL_INVALID_ARGUMENT;
    }

    for (size_t i = 0; i < sizeof(*plan); ++i) ((uint8_t *)plan)[i] = 0;

    if (FH1GetXexExportTableInfo(kernel_table, kernel_table_size,
            &kernel_image_base, &kernel_count, &kernel_base,
            &kernel_empty) != FH1_EXPORT_PATCH_OK ||
        FH1GetXexExportTableInfo(xam_table, xam_table_size,
            &xam_image_base, &xam_count, &xam_base,
            &xam_empty) != FH1_EXPORT_PATCH_OK) {
        return FH1_INSTALL_BAD_EXPORT_TABLE;
    }

    /* The installer itself needs these kernel memory-protection exports and
     * the two XAM completion helpers used by overlapped XMsg wrappers. */
    if (!require_export(kernel_table, kernel_table_size, kernel_base,
                        kernel_count, ORD_MMQ_ADDRESS_PROTECT, &value) ||
        !require_export(kernel_table, kernel_table_size, kernel_base,
                        kernel_count, ORD_MMS_ADDRESS_PROTECT, &value) ||
        !require_export(xam_table, xam_table_size, xam_base,
                        xam_count, ORD_XMSG_COMPLETE_IO_REQUEST, &value)) {
        return FH1_INSTALL_SUPPORT_API_MISSING;
    }
    plan->original_xmsg_complete_io_request =
        xam_image_base + value;
    if (!require_export(xam_table, xam_table_size, xam_base,
                        xam_count, ORD_RTL_SET_LAST_ERROR, &value)) {
        return FH1_INSTALL_SUPPORT_API_MISSING;
    }
    plan->original_rtl_set_last_error = xam_image_base + value;

    for (size_t i = 0; i < kernel_import_count; ++i) {
        if (!require_export(kernel_table, kernel_table_size, kernel_base,
                            kernel_count, kernel_imports[i], &value)) {
            return FH1_INSTALL_MISSING_KERNEL_IMPORT;
        }
    }

    plan->xam_image_base = xam_image_base;
    plan->xam_slot_count = xam_count;
    plan->xam_base_ordinal = xam_base;
    plan->xam_table_size = XEX_EXPORT_HEADER_SIZE + xam_count * 4u;

    for (size_t i = 0; i < xam_import_count; ++i) {
        uint16_t ordinal = xam_imports[i];
        for (size_t prior = 0; prior < i; ++prior) {
            if (xam_imports[prior] == ordinal) {
                return FH1_INSTALL_INVALID_ARGUMENT;
            }
        }
        uint32_t previous = 0;
        uint32_t target = shim_target_for_ordinal(targets, ordinal);
        int wrapper = is_xmsg_wrapper(ordinal);

        if (!get_slot_value(xam_table, xam_table_size, xam_base,
                            xam_count, ordinal, &previous)) {
            return FH1_INSTALL_MISSING_XAM_IMPORT;
        }

        if (wrapper) {
            if (!previous || !target || (target & 3u) ||
                target <= xam_image_base) {
                return FH1_INSTALL_UNSUPPORTED_MISSING_IMPORT;
            }
            if (!append_patch(plan, ordinal, FH1_INSTALL_REPLACE_EXISTING,
                              target, previous)) {
                return FH1_INSTALL_TOO_MANY_PATCHES;
            }
            switch (ordinal) {
            case 0x01F4:
                plan->original_xmsg_in_process_call = xam_image_base + previous;
                break;
            case 0x01F6:
                plan->original_xmsg_system_process_call = xam_image_base + previous;
                break;
            case 0x01F7:
                plan->original_xmsg_start_io_request = xam_image_base + previous;
                break;
            case 0x01FC:
                plan->original_xmsg_start_io_request_ex = xam_image_base + previous;
                break;
            default:
                break;
            }
            continue;
        }

        if (!previous) {
            if (!target || (target & 3u) ||
                target <= xam_image_base) {
                return FH1_INSTALL_UNSUPPORTED_MISSING_IMPORT;
            }
            if (!append_patch(plan, ordinal, FH1_INSTALL_FILL_EMPTY,
                              target, 0)) {
                return FH1_INSTALL_TOO_MANY_PATCHES;
            }
        }
    }

    return FH1_INSTALL_OK;
}

static void restore_pages(void **pages, const uint32_t *old_protections,
                          size_t changed_pages,
                          FH1_QUERY_ADDRESS_PROTECT query_protect,
                          FH1_SET_ADDRESS_PROTECT set_protect,
                          uint32_t *restored_count, int *restore_failed) {
    while (changed_pages) {
        size_t index = --changed_pages;
        set_protect(pages[index], FH1_INSTALL_PAGE_SIZE, old_protections[index]);
        if (query_protect(pages[index]) != old_protections[index]) {
            *restore_failed = 1;
        } else {
            ++*restored_count;
        }
    }
}

FH1_INSTALL_RESULT FH1ApplyXamShimInstallPlan(
    void *xam_table, size_t xam_table_size, const FH1_INSTALL_PLAN *plan,
    FH1_QUERY_ADDRESS_PROTECT query_protect,
    FH1_SET_ADDRESS_PROTECT set_protect) {
    FH1_INSTALL_RESULT result;
    void *pages[FH1_INSTALL_MAX_PAGES];
    uint32_t old_protections[FH1_INSTALL_MAX_PAGES];
    size_t page_count = 0, changed_pages = 0;
    size_t patched_count = 0;
    uintptr_t table_address, first_page, last_page;
    uint32_t image_base, slot_count, base, empty_slots;
    int restore_failed = 0;
    int rollback_failed = 0;

    for (size_t i = 0; i < sizeof(result); ++i) ((uint8_t *)&result)[i] = 0;
    result.status = FH1_INSTALL_INVALID_ARGUMENT;

    if (!xam_table || !plan || !query_protect || !set_protect ||
        plan->patch_count > FH1_INSTALL_MAX_PATCHES) return result;

    if (FH1GetXexExportTableInfo(xam_table, xam_table_size,
            &image_base, &slot_count, &base, &empty_slots) != FH1_EXPORT_PATCH_OK ||
        image_base != plan->xam_image_base ||
        slot_count != plan->xam_slot_count ||
        base != plan->xam_base_ordinal ||
        plan->xam_table_size != XEX_EXPORT_HEADER_SIZE + slot_count * 4u ||
        plan->xam_table_size > xam_table_size) {
        result.status = FH1_INSTALL_BAD_EXPORT_TABLE;
        return result;
    }

    /* Validate the complete caller-supplied plan before changing page
     * protections. This prevents malformed ordinals or duplicate writes from
     * leaving a partially applied table. */
    for (size_t i = 0; i < plan->patch_count; ++i) {
        const FH1_INSTALL_PATCH *patch = &plan->patches[i];
        uint32_t current;
        if (!get_slot_value(xam_table, xam_table_size, base, slot_count,
                            patch->ordinal, &current) ||
            current != patch->previous_value ||
            (patch->kind == FH1_INSTALL_FILL_EMPTY && current != 0) ||
            (patch->kind == FH1_INSTALL_REPLACE_EXISTING && current == 0) ||
            (patch->kind != FH1_INSTALL_FILL_EMPTY &&
             patch->kind != FH1_INSTALL_REPLACE_EXISTING) ||
            patch->target_address <= image_base ||
            (patch->target_address & 3u)) {
            result.status = FH1_INSTALL_PATCH_FAILED;
            return result;
        }
        for (size_t prior = 0; prior < i; ++prior) {
            if (plan->patches[prior].ordinal == patch->ordinal) {
                result.status = FH1_INSTALL_PATCH_FAILED;
                return result;
            }
        }
    }

    if (!plan->patch_count) {
        result.status = FH1_INSTALL_OK;
        result.original_xmsg_in_process_call = plan->original_xmsg_in_process_call;
        result.original_xmsg_system_process_call = plan->original_xmsg_system_process_call;
        result.original_xmsg_start_io_request = plan->original_xmsg_start_io_request;
        result.original_xmsg_start_io_request_ex = plan->original_xmsg_start_io_request_ex;
        result.original_xmsg_complete_io_request = plan->original_xmsg_complete_io_request;
        result.original_rtl_set_last_error = plan->original_rtl_set_last_error;
        return result;
    }

    table_address = (uintptr_t)xam_table;
    first_page = table_address & ~(uintptr_t)(FH1_INSTALL_PAGE_SIZE - 1u);
    last_page = (table_address + plan->xam_table_size - 1u) &
                ~(uintptr_t)(FH1_INSTALL_PAGE_SIZE - 1u);

    for (uintptr_t page = first_page; page <= last_page; page += FH1_INSTALL_PAGE_SIZE) {
        uint32_t old_protection;
        if (page_count >= FH1_INSTALL_MAX_PAGES) {
            result.status = FH1_INSTALL_PROTECTION_FAILED;
            return result;
        }
        pages[page_count] = (void *)page;
        old_protection = query_protect(pages[page_count]);
        if (!old_protection) {
            result.status = FH1_INSTALL_PROTECTION_FAILED;
            return result;
        }
        old_protections[page_count] = old_protection;
        ++page_count;
    }

    for (size_t i = 0; i < page_count; ++i) {
        set_protect(pages[i], FH1_INSTALL_PAGE_SIZE, FH1_INSTALL_PAGE_READWRITE);
        /* Include this page in rollback even if the verification query fails:
         * the protection call may have succeeded despite an unexpected value. */
        ++changed_pages;
        if ((query_protect(pages[i]) & 0xFFu) != FH1_INSTALL_PAGE_READWRITE) {
            restore_pages(pages, old_protections, changed_pages,
                          query_protect, set_protect,
                          &result.restored_page_count, &restore_failed);
            result.status = restore_failed ?
                FH1_INSTALL_PROTECTION_RESTORE_FAILED :
                FH1_INSTALL_PROTECTION_FAILED;
            return result;
        }
    }

    g_original_xmsg_in_process_call =
        (FH1_XMsgInProcessCallFn)(uintptr_t)plan->original_xmsg_in_process_call;
    g_original_xmsg_system_process_call =
        (FH1_XMsgSystemProcessCallFn)(uintptr_t)plan->original_xmsg_system_process_call;
    g_original_xmsg_start_io_request =
        (FH1_XMsgStartIORequestFn)(uintptr_t)plan->original_xmsg_start_io_request;
    g_original_xmsg_start_io_request_ex =
        (FH1_XMsgStartIORequestExFn)(uintptr_t)plan->original_xmsg_start_io_request_ex;
    g_original_xmsg_complete_io_request =
        (FH1_XMsgCompleteIORequestFn)(uintptr_t)plan->original_xmsg_complete_io_request;
    g_original_rtl_set_last_error =
        (FH1_RtlSetLastErrorFn)(uintptr_t)plan->original_rtl_set_last_error;

    for (size_t i = 0; i < plan->patch_count; ++i) {
        const FH1_INSTALL_PATCH *patch = &plan->patches[i];
        uint32_t current, relative;
        if (!get_slot_value(xam_table, xam_table_size, base, slot_count,
                            patch->ordinal, &current) ||
            current != patch->previous_value ||
            (patch->kind == FH1_INSTALL_FILL_EMPTY && current != 0) ||
            (patch->kind == FH1_INSTALL_REPLACE_EXISTING && current == 0) ||
            (patch->kind != FH1_INSTALL_FILL_EMPTY &&
             patch->kind != FH1_INSTALL_REPLACE_EXISTING) ||
            (patch->target_address & 3u)) {
            result.status = FH1_INSTALL_PATCH_FAILED;
            break;
        }
        relative = patch->target_address - image_base;
        if (patch->target_address <= image_base ||
            (patch->target_address & 3u) || !relative ||
            FH1SetXexExportSlotValue(xam_table, xam_table_size,
                patch->ordinal, relative) != FH1_EXPORT_PATCH_OK) {
            result.status = FH1_INSTALL_PATCH_FAILED;
            break;
        }
        ++patched_count;
    }

    if (patched_count != plan->patch_count) {
        while (patched_count) {
            const FH1_INSTALL_PATCH *patch = &plan->patches[--patched_count];
            if (FH1SetXexExportSlotValue(xam_table, xam_table_size,
                    patch->ordinal, patch->previous_value) != FH1_EXPORT_PATCH_OK) {
                rollback_failed = 1;
            }
        }
        g_original_xmsg_in_process_call = 0;
        g_original_xmsg_system_process_call = 0;
        g_original_xmsg_start_io_request = 0;
        g_original_xmsg_start_io_request_ex = 0;
        g_original_xmsg_complete_io_request = 0;
        g_original_rtl_set_last_error = 0;
        result.status = rollback_failed ? FH1_INSTALL_ROLLBACK_FAILED :
                                           FH1_INSTALL_PATCH_FAILED;
    } else {
        result.status = FH1_INSTALL_OK;
        result.patched_count = (uint32_t)patched_count;
        result.original_xmsg_in_process_call = plan->original_xmsg_in_process_call;
        result.original_xmsg_system_process_call = plan->original_xmsg_system_process_call;
        result.original_xmsg_start_io_request = plan->original_xmsg_start_io_request;
        result.original_xmsg_start_io_request_ex = plan->original_xmsg_start_io_request_ex;
        result.original_xmsg_complete_io_request = plan->original_xmsg_complete_io_request;
        result.original_rtl_set_last_error = plan->original_rtl_set_last_error;
    }

    restore_pages(pages, old_protections, changed_pages,
                  query_protect, set_protect,
                  &result.restored_page_count, &restore_failed);
    if (restore_failed) result.status = FH1_INSTALL_PROTECTION_RESTORE_FAILED;
    return result;
}

static void complete_overlapped(void *overlapped, uint32_t result) {
    if (g_original_xmsg_complete_io_request) {
        g_original_xmsg_complete_io_request(overlapped, result, 0, 0);
    }
}

static void set_last_error(uint32_t error) {
    if (g_original_rtl_set_last_error) g_original_rtl_set_last_error(error);
}

static uint32_t wrapper_nui_get_device_status(FH1_NUI_DEVICE_STATUS *status) {
    return FH1Shim_XamNuiGetDeviceStatus(status);
}
static uint32_t wrapper_xstudio_request(uint32_t request, void *output) {
    return FH1Shim_XamXStudioRequest(request, output);
}
static uint32_t wrapper_voice_is_active_process(void) {
    return FH1Shim_XamVoiceIsActiveProcess();
}
static uint32_t wrapper_voice_create(uint32_t unknown0, uint32_t unknown1,
                                     void **voice_out) {
    return FH1Shim_XamVoiceCreate(unknown0, unknown1, voice_out);
}
static uint32_t wrapper_voice_headset_present(void *voice) {
    return FH1Shim_XamVoiceHeadsetPresent(voice);
}
static uint32_t wrapper_voice_close(void *voice) {
    return FH1Shim_XamVoiceClose(voice);
}
static uint32_t wrapper_xmsg_in_process_call(uint32_t app, uint32_t message,
                                             void *arg1, void *arg2) {
    return FH1Shim_XMsgInProcessCall(g_original_xmsg_in_process_call,
                                     app, message, arg1, arg2);
}
static uint32_t wrapper_xmsg_system_process_call(uint32_t app, uint32_t message,
                                                  void *buffer, uint32_t size) {
    return FH1Shim_XMsgSystemProcessCall(g_original_xmsg_system_process_call,
                                         app, message, buffer, size);
}
static uint32_t wrapper_xmsg_start_io_request(uint32_t app, uint32_t message,
                                               void *overlapped, void *buffer,
                                               uint32_t buffer_size) {
    return FH1Shim_XMsgStartIORequest(g_original_xmsg_start_io_request,
        complete_overlapped, set_last_error, app, message, overlapped,
        buffer, buffer_size);
}
static uint32_t wrapper_xmsg_start_io_request_ex(uint32_t app, uint32_t message,
                                                  void *overlapped, void *buffer,
                                                  uint32_t buffer_size,
                                                  uint32_t unknown) {
    return FH1Shim_XMsgStartIORequestEx(g_original_xmsg_start_io_request_ex,
        complete_overlapped, set_last_error, app, message, overlapped,
        buffer, buffer_size, unknown);
}

void FH1GetDefaultShimTargets(FH1_INSTALL_TARGETS *targets) {
    if (!targets) return;
    targets->xam_nui_get_device_status =
        (uint32_t)(uintptr_t)&wrapper_nui_get_device_status;
    targets->xam_xstudio_request = (uint32_t)(uintptr_t)&wrapper_xstudio_request;
    targets->xam_voice_is_active_process =
        (uint32_t)(uintptr_t)&wrapper_voice_is_active_process;
    targets->xam_voice_create = (uint32_t)(uintptr_t)&wrapper_voice_create;
    targets->xam_voice_headset_present =
        (uint32_t)(uintptr_t)&wrapper_voice_headset_present;
    targets->xam_voice_close = (uint32_t)(uintptr_t)&wrapper_voice_close;
    targets->xmsg_in_process_call =
        (uint32_t)(uintptr_t)&wrapper_xmsg_in_process_call;
    targets->xmsg_system_process_call =
        (uint32_t)(uintptr_t)&wrapper_xmsg_system_process_call;
    targets->xmsg_start_io_request =
        (uint32_t)(uintptr_t)&wrapper_xmsg_start_io_request;
    targets->xmsg_start_io_request_ex =
        (uint32_t)(uintptr_t)&wrapper_xmsg_start_io_request_ex;
}

FH1_INSTALL_STATUS FH1InstallBeforeImportResolution(
    const void *kernel_table, size_t kernel_table_size,
    void *xam_table, size_t xam_table_size,
    const uint16_t *kernel_imports, size_t kernel_import_count,
    const uint16_t *xam_imports, size_t xam_import_count,
    int manifest_is_exact, const FH1_INSTALL_TARGETS *targets,
    FH1_QUERY_ADDRESS_PROTECT query_protect,
    FH1_SET_ADDRESS_PROTECT set_protect,
    FH1_INSTALL_RESULT *result) {
    FH1_INSTALL_PLAN plan;
    FH1_INSTALL_STATUS status;
    FH1_INSTALL_RESULT local_result;

    status = FH1BuildXamShimInstallPlan(
        kernel_table, kernel_table_size, xam_table, xam_table_size,
        kernel_imports, kernel_import_count, xam_imports, xam_import_count,
        manifest_is_exact, targets, &plan);
    if (status != FH1_INSTALL_OK) {
        if (result) {
            for (size_t i = 0; i < sizeof(*result); ++i) {
                ((uint8_t *)result)[i] = 0;
            }
            result->status = status;
        }
        return status;
    }

    local_result = FH1ApplyXamShimInstallPlan(
        xam_table, xam_table_size, &plan, query_protect, set_protect);
    if (result) *result = local_result;
    return local_result.status;
}

int FH1ValidateTargetsResidentInRange(const FH1_INSTALL_TARGETS *targets,
                                      uint32_t image_base,
                                      uint32_t image_size) {
    uint32_t image_end;
    const uint32_t addresses[] = {
        targets ? targets->xam_nui_get_device_status : 0u,
        targets ? targets->xam_xstudio_request : 0u,
        targets ? targets->xam_voice_is_active_process : 0u,
        targets ? targets->xam_voice_create : 0u,
        targets ? targets->xam_voice_headset_present : 0u,
        targets ? targets->xam_voice_close : 0u,
        targets ? targets->xmsg_in_process_call : 0u,
        targets ? targets->xmsg_system_process_call : 0u,
        targets ? targets->xmsg_start_io_request : 0u,
        targets ? targets->xmsg_start_io_request_ex : 0u
    };
    if (!targets || !image_base || !image_size) return 0;
    image_end = image_base + image_size;
    if (image_end <= image_base) return 0;
    for (size_t i = 0; i < sizeof(addresses) / sizeof(addresses[0]); ++i) {
        if (!addresses[i] || (addresses[i] & 3u) ||
            addresses[i] < image_base || addresses[i] >= image_end) return 0;
    }
    return 1;
}
