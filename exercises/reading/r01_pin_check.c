#include "reading.h"

// Returns 1 if the PIN typed by the user is the one stored in the device, 0 otherwise.
uint8_t ex_pin_check(const uint8_t *stored_pin, const uint8_t *typed_pin, uint16_t digits) {
    for (uint16_t i = 0; i < digits; i++) {
        if (stored_pin[i] != typed_pin[i]) {
            return 0;
        }
    }
    return 1;
}
