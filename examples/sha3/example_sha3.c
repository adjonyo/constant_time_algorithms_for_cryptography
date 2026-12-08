#include <stdio.h>
#include "../../main/constants.h"
#include "example_sha3.h"

int8_t example_sha3_256() {
    const uint8_t message[3] = {'a', 'b', 'c'};
    uint8_t digest[32];

    sha3_256(digest, message, 3);
    printf("\nSHA3-256(\"abc\") = ");
    for (uint8_t i = 0; i < 32; ++i)
        printf("%02x", digest[i]);
    printf("\n");

    return EXAMPLE_SUCCESS;
}

// an extendable output function produces as many bytes as requested, a few at a time
int8_t example_sha3_shake128_incremental() {
    const uint8_t seed[4] = {1, 2, 3, 4};
    sha3_context_t context;
    uint8_t block[8];

    sha3_init(&context, SHA3_SHAKE128_RATE);
    sha3_absorb(&context, seed, 4);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    printf("\nSHAKE128(01020304), 8 bytes at a time:\n");
    for (uint8_t i = 0; i < 4; ++i) {
        sha3_squeeze(&context, block, 8);
        for (uint8_t j = 0; j < 8; ++j)
            printf("%02x", block[j]);
        printf("\n");
    }

    return EXAMPLE_SUCCESS;
}
