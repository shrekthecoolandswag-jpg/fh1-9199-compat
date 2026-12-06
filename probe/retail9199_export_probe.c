/*
 * Read-only Xbox 360 retail-9199 export-presence probe for FH1 research.
 *
 * This is a standalone title, not a system plugin. It asks the running kernel's
 * XexGetProcedureAddress for a curated list of later-build candidate ordinals
 * in xboxkrnl.exe and xam.xex, then displays missing candidates as notifications.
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

typedef uint32_t u32;
typedef uint16_t u16;
typedef PLDR_DATA_TABLE_ENTRY MODULE_HANDLE;
typedef void (*XNotifyQueueUI_t)(u32 type, u32 user, uint64_t areas,
                                 const u16 *text, void *context);

#define ORD_XNotifyQueueUI 656
#define NOTIFY_TYPE 14
#define NOTIFY_USER_ANY 0xff
#define NOTIFY_AREAS 1
#define NOTIFY_SLOTS 16
#define TEXT_UNITS 96

static volatile u32 g_probe_status[8] = {
    0x46483931, /* "FH91" */
    0, 0, 0, 0, 0, 0, 0
};
static u16 g_notify_text[NOTIFY_SLOTS][TEXT_UNITS];
static unsigned int g_notify_count;
static XNotifyQueueUI_t g_notify;

/*
 * The low ordinals below are FH1-related API candidates, mapped through the
 * public Xenia export-name tables. That mapping is NOT a 9199 export inventory
 * and may differ from the exact game import table. Higher ordinals are broader
 * later-build candidates; see docs/FH1_IMPORT_CANDIDATES.md.
 */
static const u16 kernel_candidates[] = {
    /* FH1 code paths / module loading */
    0x009B, /* KeSetCurrentStackPointers */
    0x00AD, /* KeTimeStampBundle */
    0x00BB, /* MmCreateKernelStack */
    0x00BC, /* MmDeleteKernelStack */
    0x0199, /* XexLoadImage */
    0x01A1, /* XexUnloadImage */
    0x01F3, /* XAudioRegisterRenderDriverClient */
    0x01F5, /* XAudioSubmitRenderDriverFrame */
    /* Broader later-build candidates */
    0x30D, 0x310, 0x311, 0x312, 0x314, 0x315, 0x316, 0x317, 0x318,
    0x31F, 0x323, 0x324, 0x332, 0x333, 0x334, 0x335,
    0x34D, 0x350, 0x351, 0x353, 0x355, 0x357
};
static const u16 xam_candidates[] = {
    /* FH1 code paths / facade APIs */
    0x01F4, /* XMsgInProcessCall */
    0x01F5, /* XMsgCompleteIORequest */
    0x01F6, /* XMsgSystemProcessCall */
    0x01F7, /* XMsgStartIORequest */
    0x01F8, /* XMsgCancelIORequest */
    0x01FC, /* XMsgStartIORequestEx */
    0x0318, /* XamVoiceGetMicArrayStatus */
    0x03CB, /* XGetAVPack */
    0x0686, /* XamXStudioRequest */
    0x0885, /* XamNuiGetDeviceStatus */
    /* Broader later-build candidates */
    0x48E, 0x490, 0x46B, 0x470, 0x477, 0x47A, 0x482, 0x483, 0x484, 0x485,
    0x497, 0x4A5, 0x7E1, 0x849, 0x84A, 0x863, 0x865,
    0x869, 0x86A, 0x86B, 0x86C, 0x86D, 0x870, 0x873, 0x880,
    0x881, 0x883, 0x895, 0x8DD
};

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
    if (!g_notify || slot >= NOTIFY_SLOTS) return;
    unsigned int i = 0;
    while (text[i] && i + 1 < TEXT_UNITS) {
        g_notify_text[slot][i] = (u16)(unsigned char)text[i];
        i++;
    }
    g_notify_text[slot][i] = 0;
    g_notify(NOTIFY_TYPE, NOTIFY_USER_ANY, NOTIFY_AREAS,
             g_notify_text[slot], 0);
    DbgPrint("fh1probe: %s\n", text);
}

static unsigned int probe_list(MODULE_HANDLE module, const char *label,
                               const u16 *ordinals, unsigned int count)
{
    unsigned int missing[64];
    unsigned int missing_count = 0;
    unsigned int present_count = 0;

    for (unsigned int i = 0; i < count; i++) {
        void *address = 0;
        XexGetProcedureAddress(module, ordinals[i], &address);
        if (address) {
            present_count++;
        } else if (missing_count < sizeof(missing) / sizeof(missing[0])) {
            missing[missing_count++] = ordinals[i];
        }
    }

    char line[96];
    unsigned int n = 0;
    for (unsigned int i = 0; label[i] && n < 80; i++)
        append_char(line, &n, label[i]);
    append_char(line, &n, ' ');
    append_char(line, &n, 'p');
    append_char(line, &n, 'r');
    append_char(line, &n, 'e');
    append_char(line, &n, 's');
    append_char(line, &n, ' ');
    append_char(line, &n, (char)('0' + (present_count / 10) % 10));
    append_char(line, &n, (char)('0' + present_count % 10));
    append_char(line, &n, '/');
    append_char(line, &n, (char)('0' + (count / 10) % 10));
    append_char(line, &n, (char)('0' + count % 10));
    append_char(line, &n, ' ');
    append_char(line, &n, 'm');
    append_char(line, &n, 'i');
    append_char(line, &n, 's');
    append_char(line, &n, 's');
    append_char(line, &n, ':');
    append_char(line, &n, ' ');
    if (!missing_count) {
        const char *ok = "none";
        for (unsigned int i = 0; ok[i] && n < 80; i++) append_char(line, &n, ok[i]);
        line[n] = 0;
        queue_ascii(line);
    } else {
        for (unsigned int i = 0; i < missing_count; i += 7) {
            n = 0;
            for (unsigned int j = 0; label[j] && n < 80; j++) append_char(line, &n, label[j]);
            append_char(line, &n, ' ');
            append_char(line, &n, 'm');
            append_char(line, &n, 'i');
            append_char(line, &n, 's');
            append_char(line, &n, 's');
            append_char(line, &n, ':');
            append_char(line, &n, ' ');
            unsigned int end = i + 7 < missing_count ? i + 7 : missing_count;
            for (unsigned int j = i; j < end; j++) {
                if (j != i) append_char(line, &n, ' ');
                append_hex(line, &n, (u16)missing[j]);
            }
            line[n] = 0;
            queue_ascii(line);
        }
    }
    return present_count;
}

int main(void)
{
    MODULE_HANDLE kernel = 0, xam = 0;
    void *notify_address = 0;
    long kernel_status, xam_status;

    g_probe_status[1] = 1;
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

    queue_ascii("FH1 9199 export probe starting");
    g_probe_status[2] = probe_list(kernel, "KRNL", kernel_candidates,
                                   sizeof(kernel_candidates) / sizeof(kernel_candidates[0]));
    g_probe_status[3] = probe_list(xam, "XAM", xam_candidates,
                                   sizeof(xam_candidates) / sizeof(xam_candidates[0]));
    g_probe_status[4] = g_notify_count;
    g_probe_status[5] = 0x444F4E45; /* "DONE" */
    queue_ascii("FH1 probe complete; candidate-only results");
    return 0;
}
