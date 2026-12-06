/*
 * Read-only Xbox 360 retail-9199 export-presence probe for FH1 research.
 *
 * This is a standalone title, not a system plugin. It reads the loaded XEX2
 * export tables for xboxkrnl.exe and xam.xex, then checks the ordinal list in
 * fh1_import_candidates.h. The committed list is provisional; the local audit
 * generator can replace it with exact imports from the user's disc modules.
 *
 * IMPORTANT: candidate ordinals are not yet a verified import manifest from the
 * user's disc. Presence here does not prove FH1 imports or calls an API. Absence
 * here is runtime evidence for this exact console's loaded system modules.
 *
 * The probe does not patch memory, change NAND, alter XEX files, or upload data.
 */
#include <stdint.h>
#include <stddef.h>
#include <xbox360/xboxkrnl.h>
#include <xbox360/xam.h>
#include "fh1_xam_shims.h"
#include "fh1_xex_export_overlay.h"
#include "fh1_import_candidates.h"

typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
typedef PLDR_DATA_TABLE_ENTRY MODULE_HANDLE;
typedef void (*XNotifyQueueUI_t)(u32 type, u32 user, uint64_t areas,
                                 const u16 *text, void *context);

#define ORD_XNotifyQueueUI 656
#define NOTIFY_TYPE 14
#define NOTIFY_USER_ANY 0xff
#define NOTIFY_AREAS 1
#define NOTIFY_SLOTS 96
#define TEXT_UNITS 96

static volatile u32 g_probe_status[8] = {
    0x46483931, /* "FH91" */
    0, 0, 0, 0, 0, 0, 0
};
static u16 g_notify_text[NOTIFY_SLOTS][TEXT_UNITS];
static unsigned int g_notify_count;
static XNotifyQueueUI_t g_notify;

/* Persistent USB report: use native Xbox kernel file I/O, not hosted stdio. */
static HANDLE g_log_handle;
static int g_log_failed;
static const char g_log_path[] = "\\??\\Usb:\\fh1_9199_probe.log";

static int probe_log_open(void)
{
    STRING name;
    OBJECT_ATTRIBUTES attributes = {0};
    IO_STATUS_BLOCK iosb;
    NTSTATUS status;

    name.Length = (USHORT)(sizeof(g_log_path) - 1);
    name.MaximumLength = name.Length;
    name.Buffer = (PCHAR)g_log_path;
    attributes.RootDirectory = 0;
    attributes.ObjectName = &name;
    attributes.Attributes = OBJ_CASE_INSENSITIVE;

    status = NtCreateFile(&g_log_handle,
        GENERIC_WRITE | SYNCHRONIZE,
        &attributes, &iosb, 0,
        FILE_ATTRIBUTE_NORMAL,
        FILE_SHARE_READ,
        FILE_OVERWRITE_IF,
        FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE);
    if (status < 0 || !g_log_handle) {
        g_log_handle = 0;
        DbgPrint("fh1probe: USB log open failed status=%08X\\n", (u32)status);
        return 0;
    }
    return 1;
}

static void probe_log_write(const char *text)
{
    IO_STATUS_BLOCK iosb;
    char line[TEXT_UNITS + 2];
    unsigned int i = 0;
    unsigned int length;

    if (!g_log_handle || g_log_failed) return;
    while (text[i] && i < TEXT_UNITS) {
        line[i] = text[i];
        i++;
    }
    line[i++] = '\\r';
    line[i++] = '\\n';
    length = i;
    if (NtWriteFile(g_log_handle, 0, 0, 0, &iosb,
                    line, length, 0) < 0 ||
        iosb.Information != length) {
        g_log_failed = 1;
        DbgPrint("fh1probe: USB log write failed status=%08X info=%08X\\n",
                 (u32)iosb.Status, (u32)iosb.Information);
    }
}

static void probe_log_close(void)
{
    if (g_log_handle) {
        IO_STATUS_BLOCK flush_iosb = {0};
        NTSTATUS flush_status = NtFlushBuffersFile(g_log_handle, &flush_iosb);
        if (flush_status < 0) {
            g_log_failed = 1;
            DbgPrint("fh1probe: USB log flush failed status=%08X\\n",
                     (u32)flush_status);
        }
        NtClose(g_log_handle);
        g_log_handle = 0;
    }
}

/*
 * The low ordinals below are FH1-related API candidates, mapped through the
 * public Xenia export-name tables. That mapping is NOT a 9199 export inventory
 * and may differ from the exact game import table. Higher ordinals are broader
 * later-build candidates; see docs/FH1_IMPORT_CANDIDATES.md.
 */


static const u16 kernel_support_candidates[] = { 0x00C4, 0x00C7 };
static const u16 xam_support_candidates[] = { 0x01F5, 0x03EF };

static unsigned int g_shim_completion_count;
static void *g_shim_completed_overlapped;
static u32 g_shim_completion_result;
static u32 g_shim_last_error;

static u32 shim_original_system(u32 app, u32 message, void *buffer, u32 size)
{
    (void)app; (void)message; (void)buffer; (void)size;
    return 0x12345678;
}
static u32 shim_original_inproc(u32 app, u32 message, void *arg1, void *arg2)
{
    (void)app; (void)message; (void)arg1; (void)arg2;
    return 0x12345679;
}
static u32 shim_original_start(u32 app, u32 message, void *overlapped,
                               void *buffer, u32 size)
{
    (void)app; (void)message; (void)overlapped; (void)buffer; (void)size;
    return 0x1234567A;
}
static u32 shim_original_start_ex(u32 app, u32 message, void *overlapped,
                                  void *buffer, u32 size, u32 unknown)
{
    (void)app; (void)message; (void)overlapped; (void)buffer; (void)size; (void)unknown;
    return 0x1234567B;
}
static void shim_complete(void *overlapped, u32 result)
{
    g_shim_completion_count++;
    g_shim_completed_overlapped = overlapped;
    g_shim_completion_result = result;
}
static void shim_set_last_error(u32 error)
{
    g_shim_last_error = error;
}


static u32 test_read_be32(const u8 *p)
{
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) |
           ((u32)p[2] << 8) | (u32)p[3];
}
static void test_write_be32(u8 *p, u32 value)
{
    p[0] = (u8)(value >> 24);
    p[1] = (u8)(value >> 16);
    p[2] = (u8)(value >> 8);
    p[3] = (u8)value;
}
static int run_export_overlay_selftest(void)
{
    u8 table[0x38];
    volatile u8 *zero_table = table;
    u32 previous = 0xFFFFFFFF;
    for (unsigned int i = 0; i < sizeof(table); ++i)
        zero_table[i] = 0;
    test_write_be32(table + 0x00, 0x48000000);
    test_write_be32(table + 0x04, 0x00485645);
    test_write_be32(table + 0x08, 0x48000000);
    test_write_be32(table + 0x20, 0x00008200);
    test_write_be32(table + 0x24, 3);
    test_write_be32(table + 0x28, 0x01F4);
    test_write_be32(table + 0x2C, 0x00001000);
    test_write_be32(table + 0x30, 0);
    test_write_be32(table + 0x34, 0);
    if (FH1PatchEmptyXexExportSlot(table, sizeof(table), 0x01F5,
                                  0x90001000, &previous) != FH1_EXPORT_PATCH_OK)
        return 0;
    if (previous != 0 || test_read_be32(table + 0x30) != 0x0E001000)
        return 0;
    if (FH1PatchEmptyXexExportSlot(table, sizeof(table), 0x01F5,
                                  0x90002000, &previous) != FH1_EXPORT_PATCH_SLOT_OCCUPIED)
        return 0;
    if (previous != 0x0E001000)
        return 0;
    if (FH1PatchEmptyXexExportSlot(table, sizeof(table), 0x01F7,
                                  0x90003000, &previous) != FH1_EXPORT_PATCH_ORDINAL_OUT_OF_RANGE)
        return 0;
    {
        FH1_SHIM_EXPORT exports[] = {
            {0x01F4, 0x90002000},
            {0x01F5, 0x90001000},
            {0x01F7, 0x90003000}
        };
        FH1_SHIM_INSTALL_REPORT report = {0, 0, 0, 0};
        for (unsigned int i = 0; i < sizeof(table); ++i)
            zero_table[i] = 0;
        test_write_be32(table + 0x00, 0x48000000);
        test_write_be32(table + 0x04, 0x00485645);
        test_write_be32(table + 0x08, 0x48000000);
        test_write_be32(table + 0x20, 0x00008200);
        test_write_be32(table + 0x24, 3);
        test_write_be32(table + 0x28, 0x01F4);
        test_write_be32(table + 0x2C, 0x00001000);
        if (FH1InstallEmptyXexExportSlots(table, sizeof(table), 0x82000000,
            exports, sizeof(exports) / sizeof(exports[0]), &report) != FH1_EXPORT_PATCH_OK)
            return 0;
        if (report.installed != 1 || report.already_present != 1 ||
            report.out_of_range != 1 || report.rejected != 0 ||
            test_read_be32(table + 0x30) != 0x0E001000)
            return 0;
    }
    return 1;
}

static int run_shim_selftest(void)
{
    FH1_NUI_DEVICE_STATUS status = {1, 2, 3, 4, 5, 6};
    u32 output_sentinel = 0xA5A5A5A5;
    int overlapped_token = 7;

    if (FH1Shim_XamNuiGetDeviceStatus(&status) != FH1_NUI_NO_DEVICE_RESULT)
        return 0;
    if (status.unknown0 || status.unknown1 || status.unknown2 ||
        status.status || status.unknown4 || status.unknown5)
        return 0;
    if (FH1Shim_XamXStudioRequest(FH1_XSTUDIO_REQUEST_NUI, &output_sentinel) !=
        FH1_XSTUDIO_REQUEST_NUI || output_sentinel != 0xA5A5A5A5)
        return 0;
    {
        void *voice = (void *)0x1234;
        if (FH1Shim_XamVoiceIsActiveProcess() != 0 ||
            FH1Shim_XamVoiceCreate(0, 0xF, &voice) != FH1_ERROR_ACCESS_DENIED ||
            voice != 0 || FH1Shim_XamVoiceClose(0) != 0 ||
            FH1Shim_XamVoiceHeadsetPresent(0) != 0)
            return 0;
    }

    if (FH1Shim_XMsgSystemProcessCall(shim_original_system, FH1_XAM_APP_ID,
        FH1_XAM_MSG_GAMES_USED, 0, 0) != 0)
        return 0;
    if (FH1Shim_XMsgSystemProcessCall(shim_original_system, 1, 2, 0, 0) !=
        0x12345678)
        return 0;
    if (FH1Shim_XMsgInProcessCall(shim_original_inproc, FH1_XAM_APP_ID,
        FH1_XAM_MSG_GAMES_USED, 0, 0) != 0)
        return 0;
    if (FH1Shim_XMsgInProcessCall(shim_original_inproc, 1, 2, 0, 0) !=
        0x12345679)
        return 0;

    g_shim_completion_count = 0;
    g_shim_completed_overlapped = 0;
    g_shim_completion_result = 0xFFFFFFFF;
    g_shim_last_error = 0xFFFFFFFF;
    if (FH1Shim_XMsgStartIORequest(shim_original_start, shim_complete,
        shim_set_last_error, FH1_XAM_APP_ID, FH1_XAM_MSG_GAMES_USED,
        &overlapped_token, 0, 0) != FH1_ERROR_IO_PENDING)
        return 0;
    if (g_shim_completion_count != 1 ||
        g_shim_completed_overlapped != &overlapped_token ||
        g_shim_completion_result != 0 || g_shim_last_error != 0)
        return 0;
    if (FH1Shim_XMsgStartIORequestEx(shim_original_start_ex, shim_complete,
        shim_set_last_error, FH1_XAM_APP_ID, FH1_XAM_MSG_GAMES_USED,
        &overlapped_token, 0, 0, 0) != FH1_ERROR_IO_PENDING)
        return 0;
    if (g_shim_completion_count != 2 || g_shim_last_error != 0)
        return 0;
    if (FH1Shim_XMsgStartIORequest(shim_original_start, shim_complete,
        shim_set_last_error, 1, 2, 0, 0, 0) != 0x1234567A)
        return 0;
    if (FH1Shim_XMsgStartIORequestEx(shim_original_start_ex, shim_complete,
        shim_set_last_error, 1, 2, 0, 0, 0, 7) != 0x1234567B)
        return 0;

    return 1;
}



static void append_char(char *out, unsigned int *n, char c)
{
    if (*n < 80) out[(*n)++] = c;
}
static void append_hex(char *out, unsigned int *n, u16 value)
{
    static const char digits[] = "0123456789ABCDEF";
    append_char(out, n, '0'); append_char(out, n, 'x');
    append_char(out, n, digits[(value >> 12) & 15]);
    append_char(out, n, digits[(value >> 8) & 15]);
    append_char(out, n, digits[(value >> 4) & 15]);
    append_char(out, n, digits[value & 15]);
}
static void queue_ascii(const char *text)
{
    unsigned int slot = g_notify_count++;
    unsigned int i = 0;

    DbgPrint("fh1probe: %s\\n", text);
    probe_log_write(text);

    if (!g_notify || slot >= NOTIFY_SLOTS) return;
    while (text[i] && i + 1 < TEXT_UNITS) {
        g_notify_text[slot][i] = (u16)(unsigned char)text[i];
        i++;
    }
    g_notify_text[slot][i] = 0;
    g_notify(NOTIFY_TYPE, NOTIFY_USER_ANY, NOTIFY_AREAS,
             g_notify_text[slot], 0);
}

static void append_hex32(char *out, unsigned int *n, u32 value)
{
    static const char digits[] = "0123456789ABCDEF";
    append_char(out, n, '0'); append_char(out, n, 'x');
    for (int shift = 28; shift >= 0; shift -= 4)
        append_char(out, n, digits[(value >> shift) & 15]);
}

static void report_module_layout(MODULE_HANDLE module, const char *label)
{
    char line[96];
    unsigned int n = 0;
    for (unsigned int i = 0; label[i] && n < 80; i++)
        append_char(line, &n, label[i]);
    append_char(line, &n, ' ');
    append_char(line, &n, 'n'); append_char(line, &n, 't');
    append_char(line, &n, 'b'); append_char(line, &n, 'a');
    append_char(line, &n, 's'); append_char(line, &n, 'e');
    append_char(line, &n, '=');
    append_hex32(line, &n, (u32)module->NtHeadersBase);
    append_char(line, &n, ' ');
    append_char(line, &n, 's'); append_char(line, &n, 'i');
    append_char(line, &n, 'z'); append_char(line, &n, 'e');
    append_char(line, &n, '=');
    append_hex32(line, &n, module->SizeOfNtImage);
    append_char(line, &n, ' ');
    append_char(line, &n, 'x'); append_char(line, &n, 'e');
    append_char(line, &n, 'x'); append_char(line, &n, '=');
    append_hex32(line, &n, (u32)module->XexHeaderBase);
    line[n] = 0;
    queue_ascii(line);
}


typedef struct FH1_EXPORT_VIEW {
    const volatile u8 *table;
    u32 image_base;
    u32 first_ordinal;
    u32 count;
    u32 table_va;
} FH1_EXPORT_VIEW;

static u32 read_be32_volatile(const volatile u8 *p)
{
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) |
           ((u32)p[2] << 8) | (u32)p[3];
}


static int get_export_view(MODULE_HANDLE module, FH1_EXPORT_VIEW *view)
{
    u32 export_table_va;
    u32 image_start = (u32)module->ImageBase;
    u32 image_end = image_start + module->SizeOfNtImage;
    u32 image_base, count, base;
    FH1_EXPORT_PATCH_RESULT result;

    if (!module->XexHeaderBase || !view || image_end < image_start ||
        image_end - image_start < 0x2C)
        return 0;

    result = FH1GetXexExportTableAddress(module->XexHeaderBase,
                                         &export_table_va);
    if (result != FH1_EXPORT_PATCH_OK ||
        export_table_va < image_start ||
        export_table_va > image_end - 0x2C)
        return 0;

    result = FH1GetXexExportTableInfo(
        (const void *)export_table_va, image_end - export_table_va,
        &image_base, &count, &base, 0);
    if (result != FH1_EXPORT_PATCH_OK || image_base != image_start)
        return 0;

    view->table = (const volatile u8 *)export_table_va;
    view->table_va = export_table_va;
    view->image_base = image_base;
    view->first_ordinal = base;
    view->count = count;
    return 1;
}

typedef u32 (*MmQueryAddressProtect_t)(void *base_address);

static void report_xam_export_page_protection(MODULE_HANDLE kernel, MODULE_HANDLE xam)
{
    FH1_EXPORT_VIEW view;
    void *resolved = 0;
    MmQueryAddressProtect_t query;
    u32 table_size, first_page, last_page, first_protect, last_protect;
    char line[96];
    unsigned int n = 0;

    if (!get_export_view(xam, &view)) {
        queue_ascii("XAM export protection: table unavailable");
        return;
    }
    if (XexGetProcedureAddress(kernel, 0x00C4, &resolved) < 0 || !resolved) {
        queue_ascii("MmQueryAddressProtect unavailable");
        return;
    }

    query = (MmQueryAddressProtect_t)resolved;
    table_size = 0x2C + view.count * 4;
    first_page = view.table_va & ~0xFFFu;
    last_page = (view.table_va + table_size - 1) & ~0xFFFu;
    first_protect = query((void *)(uintptr_t)first_page);
    last_protect = query((void *)(uintptr_t)last_page);

    append_char(line, &n, 'X'); append_char(line, &n, 'A');
    append_char(line, &n, 'M'); append_char(line, &n, ' ');
    append_char(line, &n, 'p'); append_char(line, &n, 'r');
    append_char(line, &n, 'o'); append_char(line, &n, 't');
    append_char(line, &n, '=');
    append_hex32(line, &n, first_protect);
    if (last_page != first_page) {
        append_char(line, &n, '/');
        append_hex32(line, &n, last_protect);
    }
    line[n] = 0;
    queue_ascii(line);
}

static unsigned int probe_list(MODULE_HANDLE module, const char *label,
                               const u16 *ordinals, unsigned int count)
{
    unsigned int missing[1024];
    unsigned int missing_count = 0;
    unsigned int present_count = 0;
    unsigned int empty_count = 0;
    unsigned int range_count = 0;
    unsigned int mismatch_count = 0;
    FH1_EXPORT_VIEW view;

    if (!get_export_view(module, &view)) {
        char unavailable[96];
        unsigned int n = 0;
        for (unsigned int i = 0; label[i] && n < 80; i++)
            append_char(unavailable, &n, label[i]);
        append_char(unavailable, &n, ' ');
        append_char(unavailable, &n, 'e');
        append_char(unavailable, &n, 'x');
        append_char(unavailable, &n, 'p');
        append_char(unavailable, &n, 'o');
        append_char(unavailable, &n, 'r');
        append_char(unavailable, &n, 't');
        append_char(unavailable, &n, ' ');
        append_char(unavailable, &n, 't');
        append_char(unavailable, &n, 'a');
        append_char(unavailable, &n, 'b');
        append_char(unavailable, &n, 'l');
        append_char(unavailable, &n, 'e');
        append_char(unavailable, &n, ' ');
        append_char(unavailable, &n, 'u');
        append_char(unavailable, &n, 'n');
        append_char(unavailable, &n, 'a');
        append_char(unavailable, &n, 'v');
        append_char(unavailable, &n, 'a');
        append_char(unavailable, &n, 'i');
        append_char(unavailable, &n, 'l');
        append_char(unavailable, &n, 'a');
        append_char(unavailable, &n, 'b');
        append_char(unavailable, &n, 'l');
        append_char(unavailable, &n, 'e');
        unavailable[n] = 0;
        queue_ascii(unavailable);
        return 0;
    }

    for (unsigned int i = 0; i < count; i++) {
        u32 ordinal = ordinals[i];
        u32 slot_offset;
        void *resolved = 0;
        if (ordinal < view.first_ordinal ||
            ordinal >= view.first_ordinal + view.count) {
            range_count++;
            if (missing_count < sizeof(missing) / sizeof(missing[0]))
                missing[missing_count++] = ordinal;
            continue;
        }
        slot_offset = read_be32_volatile(
            view.table + 0x2C + (ordinal - view.first_ordinal) * 4);
        if (!slot_offset) {
            empty_count++;
            if (missing_count < sizeof(missing) / sizeof(missing[0]))
                missing[missing_count++] = ordinal;
            continue;
        }
        present_count++;
        XexGetProcedureAddress(module, ordinal, &resolved);
        if ((u32)resolved != view.image_base + slot_offset)
            mismatch_count++;
    }

    {
        char line[96];
        unsigned int n = 0;
        for (unsigned int i = 0; label[i] && n < 80; i++)
            append_char(line, &n, label[i]);
        append_char(line, &n, ' ');
        append_char(line, &n, 'b');
        append_char(line, &n, '=');
        append_hex32(line, &n, view.first_ordinal);
        append_char(line, &n, ' ');
        append_char(line, &n, 'n');
        append_char(line, &n, '=');
        append_hex32(line, &n, view.count);
        append_char(line, &n, ' ');
        append_char(line, &n, 'q');
        append_char(line, &n, '=');
        append_hex32(line, &n, count);
        append_char(line, &n, ' ');
        append_char(line, &n, 'p');
        append_char(line, &n, '=');
        append_hex32(line, &n, present_count);
        append_char(line, &n, ' ');
        append_char(line, &n, 'z');
        append_char(line, &n, '=');
        append_hex32(line, &n, empty_count);
        append_char(line, &n, ' ');
        append_char(line, &n, 'r');
        append_char(line, &n, 'a');
        append_char(line, &n, 'n');
        append_char(line, &n, 'g');
        append_char(line, &n, 'e');
        append_char(line, &n, '=');
        append_hex32(line, &n, range_count);
        append_char(line, &n, ' ');
        append_char(line, &n, 'm');
        append_char(line, &n, 'i');
        append_char(line, &n, 's');
        append_char(line, &n, 'm');
        append_char(line, &n, 'a');
        append_char(line, &n, 't');
        append_char(line, &n, 'c');
        append_char(line, &n, 'h');
        append_char(line, &n, '=');
        append_hex32(line, &n, mismatch_count);
        line[n] = 0;
        queue_ascii(line);
    }

    for (unsigned int i = 0; i < missing_count; i += 10) {
        char line[96];
        unsigned int n = 0;
        unsigned int end = i + 10 < missing_count ? i + 10 : missing_count;
        for (unsigned int j = 0; label[j] && n < 80; j++)
            append_char(line, &n, label[j]);
        append_char(line, &n, ' ');
        append_char(line, &n, 'm');
        append_char(line, &n, 'i');
        append_char(line, &n, 's');
        append_char(line, &n, 's');
        append_char(line, &n, ':');
        append_char(line, &n, ' ');
        for (unsigned int j = i; j < end; j++) {
            if (j != i) append_char(line, &n, ' ');
            append_hex(line, &n, (u16)missing[j]);
        }
        line[n] = 0;
        queue_ascii(line);
    }
    return present_count;
}

int main(void)
{
    MODULE_HANDLE kernel = 0, xam = 0;
    void *notify_address = 0;
    long kernel_status, xam_status;

    g_probe_status[1] = 1;
    probe_log_open();
    queue_ascii("FH1 9199 export probe starting");
    queue_ascii("USB log target: Usb:\\fh1_9199_probe.log");
    kernel_status = XexGetModuleHandle("xboxkrnl.exe", &kernel);
    xam_status = XexGetModuleHandle("xam.xex", &xam);
    if (kernel_status < 0 || !kernel || xam_status < 0 || !xam) {
        DbgPrint("fh1probe: module lookup failed kernel=%08X xam=%08X\n",
                 (u32)kernel_status, (u32)xam_status);
        return 1;
    }

    XexGetProcedureAddress(xam, ORD_XNotifyQueueUI, &notify_address);
    g_notify = (XNotifyQueueUI_t)notify_address;
    if (!g_notify) {
        DbgPrint("fh1probe: XNotifyQueueUI ordinal 656 unavailable\n");
        return 2;
    }

    queue_ascii(FH1_IMPORT_MANIFEST_EXACT ? "FH1 manifest: exact local XEX audit" : "FH1 manifest: provisional candidates");
    report_module_layout(kernel, "KRNL");
    report_module_layout(xam, "XAM");
    queue_ascii(run_shim_selftest() ? "FH1 shim self-test: PASS" : "FH1 shim self-test: FAIL");
    queue_ascii(run_export_overlay_selftest() ? "Export overlay self-test: PASS" : "Export overlay self-test: FAIL");
    g_probe_status[2] = probe_list(kernel, "KRNL", fh1_kernel_candidates,
                                   FH1_KERNEL_CANDIDATES_COUNT);
    g_probe_status[3] = probe_list(xam, "XAM", fh1_xam_candidates,
                                   FH1_XAM_CANDIDATES_COUNT);
    probe_list(kernel, "KRNL support", kernel_support_candidates,
               sizeof(kernel_support_candidates) / sizeof(kernel_support_candidates[0]));
    probe_list(xam, "XAM support", xam_support_candidates,
               sizeof(xam_support_candidates) / sizeof(xam_support_candidates[0]));
    report_xam_export_page_protection(kernel, xam);
    g_probe_status[4] = g_notify_count;
    g_probe_status[5] = 0x444F4E45; /* "DONE" */
    queue_ascii(FH1_IMPORT_MANIFEST_EXACT ? "FH1 probe complete; exact imports" : "FH1 probe complete; candidate-only results");
    queue_ascii(g_log_failed ? "USB LOG ERROR: write failed" : "USB LOG COMPLETE: Usb:\\fh1_9199_probe.log");
    probe_log_close();
    return 0;
}
