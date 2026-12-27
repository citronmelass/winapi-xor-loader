// test_xor.c — portable XOR core test, no WinAPI.
// Single-byte key 0x42 over 0x90 0x90 0xCC, then the multi-byte key with
// wrap-around via %: data[i] ^= key[i % key_len]. XOR is self-inverse, so
// applying the key twice must return the original bytes.

#include <stdio.h>
#include <string.h>

static const unsigned char SINGLE_BYTE = 0x42;
static const unsigned char SINGLE_IN[] = {0x90, 0x90, 0xCC};
// Multi-byte test keys: KEY_BYTES is a public 3-byte test key; KEY stays the
// ASCII-string-key variant (as in loader.cpp's XOR_KEY). The committed vectors
// use only these public keys — the secret key never enters the test file.
static const unsigned char KEY[] = "deadbeefcafebabe";
static const unsigned char KEY_BYTES[] = {0x01, 0x02, 0x03}; /* public test key */

// XOR core: data[i] ^= key[i % key_len]
static void xor_key(unsigned char* data, size_t len, const unsigned char* key, size_t key_len) {
    for (size_t i = 0; i < len; i++)
        data[i] ^= key[i % key_len];
}

int main(void) {
    unsigned char buffer[32];
    int failures = 0;

    // Single-byte key 0x42
    memcpy(buffer, SINGLE_IN, sizeof(SINGLE_IN));
    xor_key(buffer, sizeof(SINGLE_IN), &SINGLE_BYTE, 1);
    {
        const unsigned char expected[] = {SINGLE_IN[0] ^ SINGLE_BYTE, SINGLE_IN[1] ^ SINGLE_BYTE, SINGLE_IN[2] ^ SINGLE_BYTE};
        for (size_t i = 0; i < sizeof(SINGLE_IN); i++) {
            if (buffer[i] != expected[i]) {
                printf("FAIL single byte key 0x42, byte %zu: in 0x%02X expected 0x%02X got 0x%02X\n", i, SINGLE_IN[i], expected[i], buffer[i]);
                failures++;
            }
        }
    }
    if (failures == 0)
        printf("PASS single-byte key 0x42 over 0x90 0x90 0xCC: %02X %02X %02X\n", buffer[0], buffer[1], buffer[2]);

    // Multi-byte key: encrypt then decrypt (double-XOR self-inverse) over 10 data bytes (longer than the key)
    {
        const unsigned char data[] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99};
        memcpy(buffer, data, sizeof(data));
        xor_key(buffer, sizeof(data), KEY_BYTES, sizeof(KEY_BYTES));
        printf("encrypted: %02X %02X ... %02X\n", buffer[0], buffer[1], buffer[8]);
        xor_key(buffer, sizeof(data), KEY_BYTES, sizeof(KEY_BYTES)); // Decrypt: XOR core self-inverse
        for (size_t i = 0; i < sizeof(data); i++) {
            if (buffer[i] != data[i]) {
                printf("FAIL double-XOR at %zu: expected 0x%02X got 0x%02X\n", i, data[i], buffer[i]);
                failures++;
            }
        }
    }
    if (failures == 0)
        printf("PASS multi-byte key wrap-around (len %zu) double-XOR self-inverse\n", sizeof(KEY_BYTES));

    // % wrap: known vectors computed with python: data[i] ^ key[i % len(key)]
    {
        const unsigned char data[] = {0x90, 0x90, 0xCC, 0xFF, 0x00, 0xAA, 0x55, 0xDE, 0xAD, 0xBE};
        const unsigned char expected[] = {0x91,0x92,0xCF,0xFE,0x02,0xA9,0x54,0xDC,0xAE,0xBF};
        memcpy(buffer, data, sizeof(data));
        xor_key(buffer, sizeof(data), KEY_BYTES, sizeof(KEY_BYTES));
        for (size_t i = 0; i < sizeof(data); i++) {
            if (buffer[i] != expected[i]) {
                printf("FAIL wrap vector at %zu: expected 0x%02X got 0x%02X\n", i, expected[i], buffer[i]);
                failures++;
            }
        }
    }
    if (failures == 0)
        printf("PASS multi-byte key against Python reference vectors\n");

    // Multi-byte string key (as in loader.cpp's XOR_KEY): ASCII "deadbeefcafebabe", same modulo core
    {
        const unsigned char data[] = {0x90, 0x90, 0xCC};
        memcpy(buffer, data, sizeof(data));
        xor_key(buffer, sizeof(data), KEY, strlen((const char*)KEY));
        const unsigned char expected[] = {0x90 ^ 'd', 0x90 ^ 'e', 0xCC ^ 'a'}; // Python-referens: bytes(b ^ b"deadbeefcafebabe"[i % 16])
        for (size_t i = 0; i < sizeof(data); i++)
            if (buffer[i] != expected[i]) {
                printf("FAIL string key at %zu\n", i);
                failures++;
            }
    }
    if (failures == 0)
        printf("PASS ASCII string key (strlen), matches Python ref\n");

    printf(failures == 0 ? "ALL PASS\n" : "FAILURES: %d\n", failures);
    return failures == 0 ? 0 : 1;
}
