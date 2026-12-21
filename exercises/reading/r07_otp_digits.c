#include "reading.h"

// The six decimal digits of a one-time password (RFC 4226), from the four bytes
// which the dynamic truncation takes out of an HMAC value.
void ex_otp_digits(uint8_t digits[6], const uint8_t truncated[4]) {
    uint32_t code = ((uint32_t) (truncated[0] & 0x7F) << 24) | ((uint32_t) truncated[1] << 16)
                  | ((uint32_t) truncated[2] << 8) | (uint32_t) truncated[3];
    code = code % 1000000u;
    for (int i = 5; i >= 0; i--) {
        digits[i] = (uint8_t) ('0' + code % 10u);
        code = code / 10u;
    }
}
