#include "usb_log.h"
#include <xbox360/xboxkrnl.h>

static HANDLE g_log_handle;
static int g_log_append;

static int open_log(int append) {
    static CHAR path[] = "\\Device\\Mass0\\fh1_9199_probe.log";
    ANSI_STRING name = {
        (USHORT)(sizeof(path) - 1u),
        (USHORT)sizeof(path),
        path
    };
    OBJECT_ATTRIBUTES attributes = {
        0,
        &name,
        OBJ_CASE_INSENSITIVE
    };
    IO_STATUS_BLOCK io = {0};
    NTSTATUS status;

    if (g_log_handle) return 1;

    status = NtCreateFile(
        &g_log_handle,
        SYNCHRONIZE | GENERIC_WRITE,
        &attributes,
        &io,
        0,
        FILE_ATTRIBUTE_NORMAL,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        append ? FILE_OPEN_IF : FILE_OVERWRITE_IF,
        FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE);

    if (status < 0 || !g_log_handle) {
        g_log_handle = 0;
        return 0;
    }
    g_log_append = append;
    return 1;
}

int FH1UsbLogOpen(void) {
    return open_log(0);
}

int FH1UsbLogOpenAppend(void) {
    return open_log(1);
}

int FH1UsbLogWrite(const char *line) {
    CHAR buffer[128];
    ULONG length = 0;
    IO_STATUS_BLOCK io = {0};
    NTSTATUS status;
    LARGE_INTEGER end_of_file;
    PLARGE_INTEGER byte_offset = 0;

    if (!g_log_handle || !line) return 0;
    while (line[length] && length < sizeof(buffer) - 3u) {
        buffer[length] = line[length];
        ++length;
    }
    if (line[length] != '\0') return 0;
    buffer[length++] = '\r';
    buffer[length++] = '\n';

    if (g_log_append) {
        end_of_file.QuadPart = -1;
        byte_offset = &end_of_file;
    }
    status = NtWriteFile(g_log_handle, 0, 0, 0, &io, buffer, length, byte_offset);
    return status >= 0 && io.Information == length;
}

void FH1UsbLogClose(void) {
    if (g_log_handle) {
        NtClose(g_log_handle);
        g_log_handle = 0;
        g_log_append = 0;
    }
}
