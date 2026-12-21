#include "toolchain.h"
#include "../common/toy.h"
#include "src/utils/utils.h"

// A toy signature with aborts. The secret key s has small coefficients; each attempt draws a fresh mask y
// from the seed and from the number of the attempt, and computes z = y + challenge * s. The attempt is rejected
// when a coefficient of z is too large, in absolute value, to hide s.
// Returns the number of attempts (0 if 255 attempts were rejected). The seed is secret and used for one signature.
uint8_t ex_sign_with_aborts(int32_t z[EX_SIGN_N], const int8_t s[EX_SIGN_N], const uint8_t seed[16], int32_t challenge) {
    uint8_t input[17], digest[16], stream[2 * EX_SIGN_N];
    for (int i = 0; i < 16; i++) {
        input[i] = seed[i];
    }
    for (uint8_t attempt = 1; attempt != 0; attempt++) {
        input[16] = attempt;
        ex_toy_hash(digest, input, 17);
        ex_toy_stream(stream, sizeof(stream), digest);
        uint32_t rejected = 0;
        for (int i = 0; i < EX_SIGN_N; i++) {
            // y uniform in [-1024, 1024)
            int32_t y = (int32_t) ((stream[2 * i] | (stream[2 * i + 1] << 8)) & 0x07FF) - 1024;
            z[i] = y + challenge * s[i];
            uint32_t value = (uint32_t) z[i];
            uint32_t sign = utils_mask_uint32_t(value >> 31);
            uint32_t absolute = (value ^ sign) - sign;
            rejected |= ((uint32_t) EX_SIGN_BOUND - 1u - absolute) >> 31;      // 1 if |z[i]| >= bound
        }
        if (!rejected) {
            return attempt;
        }
    }
    for (int i = 0; i < EX_SIGN_N; i++) {
        z[i] = 0;
    }
    return 0;
}
