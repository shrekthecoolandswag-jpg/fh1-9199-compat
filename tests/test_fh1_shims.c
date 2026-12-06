#include "fh1_xam_shims.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static unsigned g_original_calls;
static unsigned g_completion_calls;
static void *g_completed_overlapped;
static uint32_t g_completed_result;
static uint32_t g_last_error;

static uint32_t original_system(uint32_t app, uint32_t message, void *buffer, uint32_t size) {
    (void)app; (void)message; (void)buffer; (void)size;
    ++g_original_calls;
    return 0x12345678u;
}
static uint32_t original_inproc(uint32_t app, uint32_t message, void *arg1, void *arg2) {
    (void)app; (void)message; (void)arg1; (void)arg2;
    ++g_original_calls;
    return 0x12345679u;
}
static uint32_t original_start(uint32_t app, uint32_t message, void *overlapped,
                               void *buffer, uint32_t size) {
    (void)app; (void)message; (void)overlapped; (void)buffer; (void)size;
    ++g_original_calls;
    return 0x1234567Au;
}
static uint32_t original_start_ex(uint32_t app, uint32_t message, void *overlapped,
                                  void *buffer, uint32_t size, uint32_t unknown) {
    (void)app; (void)message; (void)overlapped; (void)buffer; (void)size; (void)unknown;
    ++g_original_calls;
    return 0x1234567Bu;
}
static void complete_overlapped(void *overlapped, uint32_t result) {
    ++g_completion_calls;
    g_completed_overlapped = overlapped;
    g_completed_result = result;
}
static void set_last_error(uint32_t error) {
    g_last_error = error;
}

static void test_no_device_shims(void) {
    FH1_NUI_DEVICE_STATUS status = {1, 2, 3, 4, 5, 6};
    assert(FH1Shim_XamNuiGetDeviceStatus(&status) == FH1_NUI_NO_DEVICE_RESULT);
    assert(status.unknown0 == 0 && status.unknown1 == 0 && status.unknown2 == 0);
    assert(status.status == 0 && status.unknown4 == 0 && status.unknown5 == 0);

    uint32_t output = 0xA5A5A5A5u;
    assert(FH1Shim_XamXStudioRequest(FH1_XSTUDIO_REQUEST_NUI, &output) ==
           FH1_XSTUDIO_REQUEST_NUI);
    assert(output == 0xA5A5A5A5u);
}


static void test_voice_no_device_stubs(void) {
    void *voice = (void *)(uintptr_t)0x1234;
    assert(FH1Shim_XamVoiceIsActiveProcess() == 0);
    assert(FH1Shim_XamVoiceCreate(0, 0xF, &voice) == FH1_ERROR_ACCESS_DENIED);
    assert(voice == 0);
    assert(FH1Shim_XamVoiceClose(0) == 0);
    assert(FH1Shim_XamVoiceHeadsetPresent(0) == 0);
}

static void test_xmsg_dispatch(void) {
    g_original_calls = 0;
    assert(FH1Shim_XMsgSystemProcessCall(original_system, FH1_XAM_APP_ID,
        FH1_XAM_MSG_GAMES_USED, 0, 0) == 0);
    assert(g_original_calls == 0);
    assert(FH1Shim_XMsgSystemProcessCall(original_system, 1, 2, 0, 0) == 0x12345678u);
    assert(g_original_calls == 1);

    assert(FH1Shim_XMsgInProcessCall(original_inproc, FH1_XAM_APP_ID,
        FH1_XAM_MSG_GAMES_USED, 0, 0) == 0);
    assert(g_original_calls == 1);
    assert(FH1Shim_XMsgInProcessCall(original_inproc, 1, 2, 0, 0) == 0x12345679u);
    assert(g_original_calls == 2);
}

static void test_xmsg_overlapped(void) {
    int overlapped_token = 42;
    g_original_calls = 0;
    g_completion_calls = 0;
    g_last_error = 0xFFFFFFFFu;

    assert(FH1Shim_XMsgStartIORequest(original_start, complete_overlapped,
        set_last_error, FH1_XAM_APP_ID, FH1_XAM_MSG_GAMES_USED,
        0, 0, 0) == 0);
    assert(g_completion_calls == 0 && g_last_error == 0);

    assert(FH1Shim_XMsgStartIORequest(original_start, complete_overlapped,
        set_last_error, FH1_XAM_APP_ID, FH1_XAM_MSG_GAMES_USED,
        &overlapped_token, 0, 0) == FH1_ERROR_IO_PENDING);
    assert(g_completion_calls == 1);
    assert(g_completed_overlapped == &overlapped_token && g_completed_result == 0);
    assert(g_last_error == 0 && g_original_calls == 0);

    assert(FH1Shim_XMsgStartIORequest(original_start, complete_overlapped,
        set_last_error, 1, 2, 0, 0, 0) == 0x1234567Au);
    assert(g_original_calls == 1);

    assert(FH1Shim_XMsgStartIORequestEx(original_start_ex, complete_overlapped,
        set_last_error, FH1_XAM_APP_ID, FH1_XAM_MSG_GAMES_USED,
        &overlapped_token, 0, 0, 0) == FH1_ERROR_IO_PENDING);
    assert(g_completion_calls == 2 && g_original_calls == 1);

    assert(FH1Shim_XMsgStartIORequestEx(original_start_ex, complete_overlapped,
        set_last_error, 1, 2, 0, 0, 0, 7) == 0x1234567Bu);
    assert(g_original_calls == 2);
}

int main(void) {
    test_no_device_shims();
    test_voice_no_device_stubs();
    test_xmsg_dispatch();
    test_xmsg_overlapped();
    puts("FH1 shim unit tests passed");
    return 0;
}
