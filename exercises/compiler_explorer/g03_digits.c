#include <stdint.h>

// The six decimal digits of a one-time password, from the 31 secret bits which the HMAC produced.
uint32_t ex_g03_otp(uint32_t secret_code) {
    return secret_code % 1000000;
}

// The same reduction when the modulus is an argument of the function.
uint32_t ex_g03_mod(uint32_t secret_code, uint32_t modulus) {
    return secret_code % modulus;
}
