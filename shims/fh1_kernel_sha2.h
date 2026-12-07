#ifndef FH1_KERNEL_SHA2_H
#define FH1_KERNEL_SHA2_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Candidate XeCrypt state layouts from public XDK/XeCore headers.
 * The fields are byte arrays so the big-endian guest memory layout is
 * identical in host-side tests and on the Xbox 360 target.
 */
typedef struct FH1_SHA256_STATE {
    uint8_t count_be[4];
    uint8_t state_be[32];
    uint8_t buffer[64];
} FH1_SHA256_STATE;

typedef struct FH1_SHA512_STATE {
    uint8_t count_be[8];
    uint8_t state_be[64];
    uint8_t buffer[128];
} FH1_SHA512_STATE;

void FH1Shim_XeCryptSha256Init(FH1_SHA256_STATE *state);
void FH1Shim_XeCryptSha256Update(FH1_SHA256_STATE *state,
                                const void *input, uint32_t input_size);
void FH1Shim_XeCryptSha256Final(FH1_SHA256_STATE *state,
                               void *output, uint32_t output_size);

void FH1Shim_XeCryptSha384Init(FH1_SHA512_STATE *state);
void FH1Shim_XeCryptSha384Update(FH1_SHA512_STATE *state,
                                const void *input, uint32_t input_size);
/* Candidate helper for imported kernel ordinal 0x0318. The 9199 slot's
 * reported implementation is suspect; identity, ABI, and runtime need remain
 * unverified. This helper is not wired into the installer. */
void FH1Shim_XeCryptSha384Final(FH1_SHA512_STATE *state,
                               void *output, uint32_t output_size);

void FH1Shim_XeCryptSha512Init(FH1_SHA512_STATE *state);
void FH1Shim_XeCryptSha512Update(FH1_SHA512_STATE *state,
                                const void *input, uint32_t input_size);
void FH1Shim_XeCryptSha512Final(FH1_SHA512_STATE *state,
                               void *output, uint32_t output_size);

#ifdef __cplusplus
}
#endif

#endif
