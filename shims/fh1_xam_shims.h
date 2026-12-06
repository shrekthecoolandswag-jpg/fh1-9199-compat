#ifndef FH1_XAM_SHIMS_H
#define FH1_XAM_SHIMS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FH1_XAM_APP_ID 0x000000FEu
#define FH1_XAM_MSG_GAMES_USED 0x0002B003u
#define FH1_XSTUDIO_REQUEST_NUI 0x00001003u
#define FH1_NUI_NO_DEVICE_RESULT 0xC0050006u
#define FH1_ERROR_ACCESS_DENIED 0x80070005u
#define FH1_ERROR_NOT_IMPLEMENTED 0x80004001u
#define FH1_ERROR_IO_PENDING 0x000003E5u

typedef struct FH1_NUI_DEVICE_STATUS {
    uint32_t unknown0;
    uint32_t unknown1;
    uint32_t unknown2;
    uint32_t status;
    uint32_t unknown4;
    uint32_t unknown5;
} FH1_NUI_DEVICE_STATUS;

typedef uint32_t (*FH1_XMsgSystemProcessCallFn)(
    uint32_t app, uint32_t message, void *buffer, uint32_t size);
typedef uint32_t (*FH1_XMsgInProcessCallFn)(
    uint32_t app, uint32_t message, void *arg1, void *arg2);
typedef uint32_t (*FH1_XMsgStartIORequestFn)(
    uint32_t app, uint32_t message, void *overlapped,
    void *buffer, uint32_t buffer_size);
typedef uint32_t (*FH1_XMsgStartIORequestExFn)(
    uint32_t app, uint32_t message, void *overlapped,
    void *buffer, uint32_t buffer_size, uint32_t unknown);
typedef void (*FH1_CompleteOverlappedFn)(void *overlapped, uint32_t result);
typedef void (*FH1_SetLastErrorFn)(uint32_t error);

uint32_t FH1Shim_XamNuiGetDeviceStatus(FH1_NUI_DEVICE_STATUS *status);
uint32_t FH1Shim_XamXStudioRequest(uint32_t request, void *output);
uint32_t FH1Shim_XamVoiceIsActiveProcess(void);
uint32_t FH1Shim_XamVoiceCreate(uint32_t unknown0, uint32_t unknown1, void **voice_out);
uint32_t FH1Shim_XamVoiceClose(void *voice);
uint32_t FH1Shim_XamVoiceHeadsetPresent(void *voice);

uint32_t FH1Shim_XMsgSystemProcessCall(
    FH1_XMsgSystemProcessCallFn original,
    uint32_t app, uint32_t message, void *buffer, uint32_t size);
uint32_t FH1Shim_XMsgInProcessCall(
    FH1_XMsgInProcessCallFn original,
    uint32_t app, uint32_t message, void *arg1, void *arg2);
uint32_t FH1Shim_XMsgStartIORequest(
    FH1_XMsgStartIORequestFn original,
    FH1_CompleteOverlappedFn complete,
    FH1_SetLastErrorFn set_last_error,
    uint32_t app, uint32_t message, void *overlapped,
    void *buffer, uint32_t buffer_size);
uint32_t FH1Shim_XMsgStartIORequestEx(
    FH1_XMsgStartIORequestExFn original,
    FH1_CompleteOverlappedFn complete,
    FH1_SetLastErrorFn set_last_error,
    uint32_t app, uint32_t message, void *overlapped,
    void *buffer, uint32_t buffer_size, uint32_t unknown);

#ifdef __cplusplus
}
#endif

#endif
