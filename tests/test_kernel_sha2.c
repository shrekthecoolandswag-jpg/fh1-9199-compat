#include "fh1_kernel_sha2.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static void expect_hex(const uint8_t *actual, const char *expected_hex,
                       size_t byte_count) {
    static const char digits[] = "0123456789abcdef";
    for (size_t i = 0; i < byte_count; ++i) {
        assert(digits[actual[i] >> 4] == expected_hex[i * 2]);
        assert(digits[actual[i] & 15] == expected_hex[i * 2 + 1]);
    }
}

static uint32_t read_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static uint64_t read_be64(const uint8_t *p) {
    return ((uint64_t)read_be32(p) << 32) | read_be32(p + 4);
}

static void test_sha256(void) {
    FH1_SHA256_STATE state;
    uint8_t digest[32];
    uint8_t long_input[200];
    memset(long_input, 'a', sizeof(long_input));
    assert(sizeof(state) == 100);

    FH1Shim_XeCryptSha256Init(&state);
    FH1Shim_XeCryptSha256Update(&state, NULL, 0);
    assert(read_be32(state.count_be) == 0);
    FH1Shim_XeCryptSha256Final(&state, digest, sizeof(digest));
    expect_hex(digest,
        "e3b0c44298fc1c149afbf4c8996fb924"
        "27ae41e4649b934ca495991b7852b855", 32);

    FH1Shim_XeCryptSha256Init(&state);
    FH1Shim_XeCryptSha256Update(&state, "a", 1);
    FH1Shim_XeCryptSha256Update(&state, "b", 1);
    FH1Shim_XeCryptSha256Update(&state, "c", 1);
    assert(read_be32(state.count_be) == 3);
    FH1Shim_XeCryptSha256Final(&state, digest, sizeof(digest));
    expect_hex(digest,
        "ba7816bf8f01cfea414140de5dae2223"
        "b00361a396177a9cb410ff61f20015ad", 32);
    assert(memcmp(state.buffer, digest, 32) == 0);
    assert(read_be32(state.count_be) == 3);

    FH1Shim_XeCryptSha256Init(&state);
    FH1Shim_XeCryptSha256Update(&state, long_input, 63);
    FH1Shim_XeCryptSha256Update(&state, long_input + 63, 64);
    FH1Shim_XeCryptSha256Update(&state, long_input + 127, 73);
    assert(read_be32(state.count_be) == 200);
    FH1Shim_XeCryptSha256Final(&state, digest, sizeof(digest));
    expect_hex(digest,
        "c2a908d98f5df987ade41b5fce213067"
        "efbcc21ef2240212a41e54b5e7c28ae5", 32);

    FH1Shim_XeCryptSha256Init(&state);
    FH1Shim_XeCryptSha256Update(&state, "abc", 3);
    memset(digest, 0xA5, sizeof(digest));
    FH1Shim_XeCryptSha256Final(&state, digest, 16);
    expect_hex(digest, "ba7816bf8f01cfea414140de5dae2223", 16);
    for (size_t i = 16; i < sizeof(digest); ++i) assert(digest[i] == 0xA5);
}

static void test_sha384(void) {
    FH1_SHA512_STATE state;
    uint8_t digest[48];
    uint8_t long_input[200];
    memset(long_input, 'a', sizeof(long_input));
    assert(sizeof(state) == 200);

    FH1Shim_XeCryptSha384Init(&state);
    FH1Shim_XeCryptSha384Update(&state, NULL, 0);
    assert(read_be64(state.count_be) == 0);
    FH1Shim_XeCryptSha384Final(&state, digest, sizeof(digest));
    expect_hex(digest,
        "38b060a751ac96384cd9327eb1b1e36a"
        "21fdb71114be07434c0cc7bf63f6e1da"
        "274edebfe76f65fbd51ad2f14898b95b", 48);

    FH1Shim_XeCryptSha384Init(&state);
    FH1Shim_XeCryptSha384Update(&state, "abc", 3);
    FH1Shim_XeCryptSha384Final(&state, digest, sizeof(digest));
    expect_hex(digest,
        "cb00753f45a35e8bb5a03d699ac65007"
        "272c32ab0eded1631a8b605a43ff5bed"
        "8086072ba1e7cc2358baeca134c825a7", 48);

    FH1Shim_XeCryptSha384Init(&state);
    FH1Shim_XeCryptSha384Update(&state, long_input, 63);
    FH1Shim_XeCryptSha384Update(&state, long_input + 63, 64);
    FH1Shim_XeCryptSha384Update(&state, long_input + 127, 73);
    FH1Shim_XeCryptSha384Final(&state, digest, sizeof(digest));
    expect_hex(digest,
        "0691b6e978614b67d60557b2a2cddd53"
        "406508522efa21c624dbbfa8ab6e726d"
        "5c586b489c7c09f24109a64c10211d48", 48);
}

static void test_sha512(void) {
    FH1_SHA512_STATE state;
    uint8_t digest[64];
    uint8_t long_input[200];
    memset(long_input, 'a', sizeof(long_input));

    FH1Shim_XeCryptSha512Init(&state);
    FH1Shim_XeCryptSha512Update(&state, NULL, 0);
    assert(read_be64(state.count_be) == 0);
    FH1Shim_XeCryptSha512Final(&state, digest, sizeof(digest));
    expect_hex(digest,
        "cf83e1357eefb8bdf1542850d66d8007"
        "d620e4050b5715dc83f4a921d36ce9ce"
        "47d0d13c5d85f2b0ff8318d2877eec2f"
        "63b931bd47417a81a538327af927da3e", 64);

    FH1Shim_XeCryptSha512Init(&state);
    FH1Shim_XeCryptSha512Update(&state, "abc", 3);
    FH1Shim_XeCryptSha512Final(&state, digest, sizeof(digest));
    expect_hex(digest,
        "ddaf35a193617abacc417349ae204131"
        "12e6fa4e89a97ea20a9eeee64b55d39a"
        "2192992a274fc1a836ba3c23a3feebbd"
        "454d4423643ce80e2a9ac94fa54ca49f", 64);

    FH1Shim_XeCryptSha512Init(&state);
    FH1Shim_XeCryptSha512Update(&state, long_input, 63);
    FH1Shim_XeCryptSha512Update(&state, long_input + 63, 64);
    FH1Shim_XeCryptSha512Update(&state, long_input + 127, 73);
    assert(read_be64(state.count_be) == 200);
    FH1Shim_XeCryptSha512Final(&state, digest, sizeof(digest));
    expect_hex(digest,
        "4b11459c33f52a22ee8236782714c150"
        "a3b2c60994e9acee17fe68947a3e6789"
        "f31e7668394592da7bef827cddca88c4"
        "e6f86e4df7ed1ae6cba71f3e98faee9f", 64);
}

int main(void) {
    test_sha256();
    test_sha384();
    test_sha512();
    return 0;
}
