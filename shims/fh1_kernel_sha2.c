#include "fh1_kernel_sha2.h"

static void zero_bytes(void *destination, size_t count) {
    uint8_t *out = (uint8_t *)destination;
    for (size_t i = 0; i < count; ++i) out[i] = 0;
}

static void copy_bytes(void *destination, const void *source, size_t count) {
    uint8_t *out = (uint8_t *)destination;
    const uint8_t *in = (const uint8_t *)source;
    for (size_t i = 0; i < count; ++i) out[i] = in[i];
}

static uint32_t load_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint64_t load_be64(const uint8_t *p) {
    return ((uint64_t)load_be32(p) << 32) | load_be32(p + 4);
}

static void store_be32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

static void store_be64(uint8_t *p, uint64_t value) {
    store_be32(p, (uint32_t)(value >> 32));
    store_be32(p + 4, (uint32_t)value);
}

static uint32_t rotr32(uint32_t value, unsigned int shift) {
    return (value >> shift) | (value << (32u - shift));
}

static uint64_t rotr64(uint64_t value, unsigned int shift) {
    return (value >> shift) | (value << (64u - shift));
}

static const uint32_t k_sha256[64] = {
    0x428A2F98u, 0x71374491u, 0xB5C0FBCFu, 0xE9B5DBA5u,
    0x3956C25Bu, 0x59F111F1u, 0x923F82A4u, 0xAB1C5ED5u,
    0xD807AA98u, 0x12835B01u, 0x243185BEu, 0x550C7DC3u,
    0x72BE5D74u, 0x80DEB1FEu, 0x9BDC06A7u, 0xC19BF174u,
    0xE49B69C1u, 0xEFBE4786u, 0x0FC19DC6u, 0x240CA1CCu,
    0x2DE92C6Fu, 0x4A7484AAu, 0x5CB0A9DCu, 0x76F988DAu,
    0x983E5152u, 0xA831C66Du, 0xB00327C8u, 0xBF597FC7u,
    0xC6E00BF3u, 0xD5A79147u, 0x06CA6351u, 0x14292967u,
    0x27B70A85u, 0x2E1B2138u, 0x4D2C6DFCu, 0x53380D13u,
    0x650A7354u, 0x766A0ABBu, 0x81C2C92Eu, 0x92722C85u,
    0xA2BFE8A1u, 0xA81A664Bu, 0xC24B8B70u, 0xC76C51A3u,
    0xD192E819u, 0xD6990624u, 0xF40E3585u, 0x106AA070u,
    0x19A4C116u, 0x1E376C08u, 0x2748774Cu, 0x34B0BCB5u,
    0x391C0CB3u, 0x4ED8AA4Au, 0x5B9CCA4Fu, 0x682E6FF3u,
    0x748F82EEu, 0x78A5636Fu, 0x84C87814u, 0x8CC70208u,
    0x90BEFFFAu, 0xA4506CEBu, 0xBEF9A3F7u, 0xC67178F2u
};

static const uint64_t k_sha512[80] = {
    UINT64_C(0x428A2F98D728AE22), UINT64_C(0x7137449123EF65CD),
    UINT64_C(0xB5C0FBCFEC4D3B2F), UINT64_C(0xE9B5DBA58189DBBC),
    UINT64_C(0x3956C25BF348B538), UINT64_C(0x59F111F1B605D019),
    UINT64_C(0x923F82A4AF194F9B), UINT64_C(0xAB1C5ED5DA6D8118),
    UINT64_C(0xD807AA98A3030242), UINT64_C(0x12835B0145706FBE),
    UINT64_C(0x243185BE4EE4B28C), UINT64_C(0x550C7DC3D5FFB4E2),
    UINT64_C(0x72BE5D74F27B896F), UINT64_C(0x80DEB1FE3B1696B1),
    UINT64_C(0x9BDC06A725C71235), UINT64_C(0xC19BF174CF692694),
    UINT64_C(0xE49B69C19EF14AD2), UINT64_C(0xEFBE4786384F25E3),
    UINT64_C(0x0FC19DC68B8CD5B5), UINT64_C(0x240CA1CC77AC9C65),
    UINT64_C(0x2DE92C6F592B0275), UINT64_C(0x4A7484AA6EA6E483),
    UINT64_C(0x5CB0A9DCBD41FBD4), UINT64_C(0x76F988DA831153B5),
    UINT64_C(0x983E5152EE66DFAB), UINT64_C(0xA831C66D2DB43210),
    UINT64_C(0xB00327C898FB213F), UINT64_C(0xBF597FC7BEEF0EE4),
    UINT64_C(0xC6E00BF33DA88FC2), UINT64_C(0xD5A79147930AA725),
    UINT64_C(0x06CA6351E003826F), UINT64_C(0x142929670A0E6E70),
    UINT64_C(0x27B70A8546D22FFC), UINT64_C(0x2E1B21385C26C926),
    UINT64_C(0x4D2C6DFC5AC42AED), UINT64_C(0x53380D139D95B3DF),
    UINT64_C(0x650A73548BAF63DE), UINT64_C(0x766A0ABB3C77B2A8),
    UINT64_C(0x81C2C92E47EDAEE6), UINT64_C(0x92722C851482353B),
    UINT64_C(0xA2BFE8A14CF10364), UINT64_C(0xA81A664BBC423001),
    UINT64_C(0xC24B8B70D0F89791), UINT64_C(0xC76C51A30654BE30),
    UINT64_C(0xD192E819D6EF5218), UINT64_C(0xD69906245565A910),
    UINT64_C(0xF40E35855771202A), UINT64_C(0x106AA07032BBD1B8),
    UINT64_C(0x19A4C116B8D2D0C8), UINT64_C(0x1E376C085141AB53),
    UINT64_C(0x2748774CDF8EEB99), UINT64_C(0x34B0BCB5E19B48A8),
    UINT64_C(0x391C0CB3C5C95A63), UINT64_C(0x4ED8AA4AE3418ACB),
    UINT64_C(0x5B9CCA4F7763E373), UINT64_C(0x682E6FF3D6B2B8A3),
    UINT64_C(0x748F82EE5DEFB2FC), UINT64_C(0x78A5636F43172F60),
    UINT64_C(0x84C87814A1F0AB72), UINT64_C(0x8CC702081A6439EC),
    UINT64_C(0x90BEFFFA23631E28), UINT64_C(0xA4506CEBDE82BDE9),
    UINT64_C(0xBEF9A3F7B2C67915), UINT64_C(0xC67178F2E372532B),
    UINT64_C(0xCA273ECEEA26619C), UINT64_C(0xD186B8C721C0C207),
    UINT64_C(0xEADA7DD6CDE0EB1E), UINT64_C(0xF57D4F7FEE6ED178),
    UINT64_C(0x06F067AA72176FBA), UINT64_C(0x0A637DC5A2C898A6),
    UINT64_C(0x113F9804BEF90DAE), UINT64_C(0x1B710B35131C471B),
    UINT64_C(0x28DB77F523047D84), UINT64_C(0x32CAAB7B40C72493),
    UINT64_C(0x3C9EBE0A15C9BEBC), UINT64_C(0x431D67C49C100D4C),
    UINT64_C(0x4CC5D4BECB3E42B6), UINT64_C(0x597F299CFC657E2A),
    UINT64_C(0x5FCB6FAB3AD6FAEC), UINT64_C(0x6C44198C4A475817)
};

static void sha256_compress(uint32_t h[8], const uint8_t block[64]) {
    uint32_t w[64];
    for (unsigned int i = 0; i < 16; ++i) w[i] = load_be32(block + i * 4u);
    for (unsigned int i = 16; i < 64; ++i) {
        uint32_t x = w[i - 15], y = w[i - 2];
        uint32_t s0 = rotr32(x, 7) ^ rotr32(x, 18) ^ (x >> 3);
        uint32_t s1 = rotr32(y, 17) ^ rotr32(y, 19) ^ (y >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    uint32_t a=h[0], b=h[1], c=h[2], d=h[3];
    uint32_t e=h[4], f=h[5], g=h[6], z=h[7];
    for (unsigned int i = 0; i < 64; ++i) {
        uint32_t s1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = z + s1 + ch + k_sha256[i] + w[i];
        uint32_t s0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = s0 + maj;
        z=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d;
    h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=z;
}

static void sha512_compress(uint64_t h[8], const uint8_t block[128]) {
    uint64_t w[80];
    for (unsigned int i = 0; i < 16; ++i) w[i] = load_be64(block + i * 8u);
    for (unsigned int i = 16; i < 80; ++i) {
        uint64_t x = w[i - 15], y = w[i - 2];
        uint64_t s0 = rotr64(x, 1) ^ rotr64(x, 8) ^ (x >> 7);
        uint64_t s1 = rotr64(y, 19) ^ rotr64(y, 61) ^ (y >> 6);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    uint64_t a=h[0], b=h[1], c=h[2], d=h[3];
    uint64_t e=h[4], f=h[5], g=h[6], z=h[7];
    for (unsigned int i = 0; i < 80; ++i) {
        uint64_t s1 = rotr64(e, 14) ^ rotr64(e, 18) ^ rotr64(e, 41);
        uint64_t ch = (e & f) ^ (~e & g);
        uint64_t t1 = z + s1 + ch + k_sha512[i] + w[i];
        uint64_t s0 = rotr64(a, 28) ^ rotr64(a, 34) ^ rotr64(a, 39);
        uint64_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint64_t t2 = s0 + maj;
        z=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d;
    h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=z;
}

static void sha256_load_state(const FH1_SHA256_STATE *state, uint32_t h[8]) {
    for (unsigned int i = 0; i < 8; ++i)
        h[i] = load_be32(state->state_be + i * 4u);
}

static void sha256_store_state(FH1_SHA256_STATE *state, const uint32_t h[8]) {
    for (unsigned int i = 0; i < 8; ++i)
        store_be32(state->state_be + i * 4u, h[i]);
}

static void sha512_load_state(const FH1_SHA512_STATE *state, uint64_t h[8]) {
    for (unsigned int i = 0; i < 8; ++i)
        h[i] = load_be64(state->state_be + i * 8u);
}

static void sha512_store_state(FH1_SHA512_STATE *state, const uint64_t h[8]) {
    for (unsigned int i = 0; i < 8; ++i)
        store_be64(state->state_be + i * 8u, h[i]);
}

void FH1Shim_XeCryptSha256Init(FH1_SHA256_STATE *state) {
    static const uint32_t iv[8] = {
        0x6A09E667u, 0xBB67AE85u, 0x3C6EF372u, 0xA54FF53Au,
        0x510E527Fu, 0x9B05688Cu, 0x1F83D9ABu, 0x5BE0CD19u
    };
    if (!state) return;
    zero_bytes(state, sizeof(*state));
    sha256_store_state(state, iv);
}

void FH1Shim_XeCryptSha256Update(FH1_SHA256_STATE *state,
                                const void *input, uint32_t input_size) {
    if (!state || (!input && input_size)) return;
    const uint8_t *bytes = (const uint8_t *)input;
    uint32_t count = load_be32(state->count_be);
    uint32_t used = count & 63u;
    uint32_t h[8];
    sha256_load_state(state, h);

    if (used && input_size) {
        uint32_t take = 64u - used;
        if (take > input_size) take = input_size;
        copy_bytes(state->buffer + used, bytes, take);
        used += take;
        bytes += take;
        input_size -= take;
        if (used == 64u) {
            sha256_compress(h, state->buffer);
            used = 0;
        }
    }
    while (input_size >= 64u) {
        sha256_compress(h, bytes);
        bytes += 64u;
        input_size -= 64u;
    }
    if (input_size) {
        copy_bytes(state->buffer + used, bytes, input_size);
        used += input_size;
    }
    for (uint32_t i = used; i < 64u; ++i) state->buffer[i] = 0;
    store_be32(state->count_be, count + (uint32_t)(bytes - (const uint8_t *)input) + input_size);
    sha256_store_state(state, h);
}

static void sha256_final_digest(const FH1_SHA256_STATE *state, uint8_t digest[32]) {
    uint32_t h[8];
    uint8_t block[64];
    uint32_t count = load_be32(state->count_be);
    uint32_t used = count & 63u;
    sha256_load_state(state, h);
    zero_bytes(block, sizeof(block));
    copy_bytes(block, state->buffer, used);
    block[used++] = 0x80;
    if (used > 56u) {
        sha256_compress(h, block);
        zero_bytes(block, sizeof(block));
    }
    store_be64(block + 56, (uint64_t)count * 8u);
    sha256_compress(h, block);
    for (unsigned int i = 0; i < 8; ++i) store_be32(digest + i * 4u, h[i]);
}

void FH1Shim_XeCryptSha256Final(FH1_SHA256_STATE *state,
                               void *output, uint32_t output_size) {
    uint8_t digest[32];
    if (!state) return;
    sha256_final_digest(state, digest);
    uint32_t count = output_size < 32u ? output_size : 32u;
    if (output && count) copy_bytes(output, digest, count);
    copy_bytes(state->buffer, digest, sizeof(digest));
}

static void sha512_init(FH1_SHA512_STATE *state, const uint64_t iv[8]) {
    if (!state) return;
    zero_bytes(state, sizeof(*state));
    sha512_store_state(state, iv);
}

void FH1Shim_XeCryptSha384Init(FH1_SHA512_STATE *state) {
    static const uint64_t iv[8] = {
        UINT64_C(0xCBBB9D5DC1059ED8), UINT64_C(0x629A292A367CD507),
        UINT64_C(0x9159015A3070DD17), UINT64_C(0x152FECD8F70E5939),
        UINT64_C(0x67332667FFC00B31), UINT64_C(0x8EB44A8768581511),
        UINT64_C(0xDB0C2E0D64F98FA7), UINT64_C(0x47B5481DBEFA4FA4)
    };
    sha512_init(state, iv);
}

void FH1Shim_XeCryptSha512Init(FH1_SHA512_STATE *state) {
    static const uint64_t iv[8] = {
        UINT64_C(0x6A09E667F3BCC908), UINT64_C(0xBB67AE8584CAA73B),
        UINT64_C(0x3C6EF372FE94F82B), UINT64_C(0xA54FF53A5F1D36F1),
        UINT64_C(0x510E527FADE682D1), UINT64_C(0x9B05688C2B3E6C1F),
        UINT64_C(0x1F83D9ABFB41BD6B), UINT64_C(0x5BE0CD19137E2179)
    };
    sha512_init(state, iv);
}

void FH1Shim_XeCryptSha512Update(FH1_SHA512_STATE *state,
                                const void *input, uint32_t input_size) {
    if (!state || (!input && input_size)) return;
    const uint8_t *bytes = (const uint8_t *)input;
    uint64_t count = load_be64(state->count_be);
    uint32_t used = (uint32_t)(count & 127u);
    uint64_t h[8];
    sha512_load_state(state, h);

    if (used && input_size) {
        uint32_t take = 128u - used;
        if (take > input_size) take = input_size;
        copy_bytes(state->buffer + used, bytes, take);
        used += take;
        bytes += take;
        input_size -= take;
        if (used == 128u) {
            sha512_compress(h, state->buffer);
            used = 0;
        }
    }
    while (input_size >= 128u) {
        sha512_compress(h, bytes);
        bytes += 128u;
        input_size -= 128u;
    }
    if (input_size) {
        copy_bytes(state->buffer + used, bytes, input_size);
        used += input_size;
    }
    for (uint32_t i = used; i < 128u; ++i) state->buffer[i] = 0;
    uint64_t processed = count + (uint64_t)(bytes - (const uint8_t *)input) + input_size;
    store_be64(state->count_be, processed);
    sha512_store_state(state, h);
}

static void sha512_final_digest(const FH1_SHA512_STATE *state,
                                uint8_t digest[64]) {
    uint64_t h[8];
    uint8_t block[128];
    uint64_t count = load_be64(state->count_be);
    uint32_t used = (uint32_t)(count & 127u);
    sha512_load_state(state, h);
    zero_bytes(block, sizeof(block));
    copy_bytes(block, state->buffer, used);
    block[used++] = 0x80;
    if (used > 112u) {
        sha512_compress(h, block);
        zero_bytes(block, sizeof(block));
    }
    store_be64(block + 112, count >> 61);
    store_be64(block + 120, count << 3);
    sha512_compress(h, block);
    for (unsigned int i = 0; i < 8; ++i) store_be64(digest + i * 8u, h[i]);
}

static void sha512_final(FH1_SHA512_STATE *state, void *output,
                         uint32_t output_size, uint32_t digest_size) {
    uint8_t digest[64];
    if (!state) return;
    sha512_final_digest(state, digest);
    uint32_t count = output_size < digest_size ? output_size : digest_size;
    if (output && count) copy_bytes(output, digest, count);
    copy_bytes(state->buffer, digest, digest_size);
}

void FH1Shim_XeCryptSha384Update(FH1_SHA512_STATE *state,
                                const void *input, uint32_t input_size) {
    FH1Shim_XeCryptSha512Update(state, input, input_size);
}

void FH1Shim_XeCryptSha384Final(FH1_SHA512_STATE *state,
                               void *output, uint32_t output_size) {
    sha512_final(state, output, output_size, 48u);
}

void FH1Shim_XeCryptSha512Final(FH1_SHA512_STATE *state,
                               void *output, uint32_t output_size) {
    sha512_final(state, output, output_size, 64u);
}
