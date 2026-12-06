#include "fh1_xam_shims.h"
#include <stddef.h>

_Static_assert(sizeof(FH1_NUI_DEVICE_STATUS) == 24,
               "FH1 NUI device status must remain 24 bytes");
_Static_assert(offsetof(FH1_NUI_DEVICE_STATUS, status) == 12,
               "FH1 NUI status field offset must remain 12");

static int is_fh1_games_used_message(uint32_t app, uint32_t message) {
    return app == FH1_XAM_APP_ID && message == FH1_XAM_MSG_GAMES_USED;
}

uint32_t FH1Shim_XamNuiGetDeviceStatus(FH1_NUI_DEVICE_STATUS *status) {
    if (status) {
        status->unknown0 = 0;
        status->unknown1 = 0;
        status->unknown2 = 0;
        status->status = 0;
        status->unknown4 = 0;
        status->unknown5 = 0;
    }
    return FH1_NUI_NO_DEVICE_RESULT;
}

uint32_t FH1Shim_XamXStudioRequest(uint32_t request, void *output) {
    (void)output;
    /* FH1's no-device path leaves the polled request unanswered. */
    return request;
}


uint32_t FH1Shim_XamVoiceIsActiveProcess(void) {
    /* Xenia's no-voice implementation short-circuits voice initialization. */
    return 0;
}

uint32_t FH1Shim_XamVoiceCreate(uint32_t unknown0, uint32_t unknown1,
                                void **voice_out) {
    (void)unknown0;
    (void)unknown1;
    if (voice_out) {
        *voice_out = 0;
    }
    return FH1_ERROR_ACCESS_DENIED;
}

uint32_t FH1Shim_XamVoiceClose(void *voice) {
    (void)voice;
    return 0;
}

uint32_t FH1Shim_XamVoiceHeadsetPresent(void *voice) {
    (void)voice;
    return 0;
}

uint32_t FH1Shim_XMsgSystemProcessCall(
    FH1_XMsgSystemProcessCallFn original,
    uint32_t app, uint32_t message, void *buffer, uint32_t size) {
    if (is_fh1_games_used_message(app, message)) {
        return 0;
    }
    return original ? original(app, message, buffer, size)
                    : FH1_ERROR_NOT_IMPLEMENTED;
}

uint32_t FH1Shim_XMsgInProcessCall(
    FH1_XMsgInProcessCallFn original,
    uint32_t app, uint32_t message, void *arg1, void *arg2) {
    if (is_fh1_games_used_message(app, message)) {
        return 0;
    }
    return original ? original(app, message, arg1, arg2)
                    : FH1_ERROR_NOT_IMPLEMENTED;
}

static uint32_t start_io_request_result(
    FH1_CompleteOverlappedFn complete,
    FH1_SetLastErrorFn set_last_error,
    void *overlapped) {
    if (overlapped) {
        if (!complete) {
            return FH1_ERROR_NOT_IMPLEMENTED;
        }
        complete(overlapped, 0);
        if (set_last_error) {
            set_last_error(0);
        }
        return FH1_ERROR_IO_PENDING;
    }
    if (set_last_error) {
        set_last_error(0);
    }
    return 0;
}

uint32_t FH1Shim_XMsgStartIORequest(
    FH1_XMsgStartIORequestFn original,
    FH1_CompleteOverlappedFn complete,
    FH1_SetLastErrorFn set_last_error,
    uint32_t app, uint32_t message, void *overlapped,
    void *buffer, uint32_t buffer_size) {
    if (is_fh1_games_used_message(app, message)) {
        return start_io_request_result(complete, set_last_error, overlapped);
    }
    return original ? original(app, message, overlapped, buffer, buffer_size)
                    : FH1_ERROR_NOT_IMPLEMENTED;
}

uint32_t FH1Shim_XMsgStartIORequestEx(
    FH1_XMsgStartIORequestExFn original,
    FH1_CompleteOverlappedFn complete,
    FH1_SetLastErrorFn set_last_error,
    uint32_t app, uint32_t message, void *overlapped,
    void *buffer, uint32_t buffer_size, uint32_t unknown) {
    if (is_fh1_games_used_message(app, message)) {
        return start_io_request_result(complete, set_last_error, overlapped);
    }
    return original ? original(app, message, overlapped, buffer, buffer_size, unknown)
                    : FH1_ERROR_NOT_IMPLEMENTED;
}
