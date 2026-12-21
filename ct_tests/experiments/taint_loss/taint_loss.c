// Experiment for the section "Can Timecop be made sound?" of the book.
// Small functions are run under Valgrind with their secret input poisoned, in variants selected at compile time:
//
//   VARIANT 0  a table lookup at a secret index, then a branch on the value which was read:
//              the lookup is reported, the branch is not (the taint is lost by the lookup);
//   VARIANT 1  the lookup is replaced by a scan of the whole table with a mask, the branch is kept:
//              the branch is now reported;
//   VARIANT 2  the lookup and the branch are both replaced: nothing is reported;
//   VARIANT 3  a branch on a secret, in the direction which is almost never taken: reported all the same;
//   VARIANT 4  a branch on a secret in a part of the code which is reached for a public length above 16 only,
//              run with a length of 16: nothing is reported;
//   VARIANT 5  as 4, run with a length of 17: the branch is reported;
//   VARIANT 6  a division of a secret by a secret: nothing is reported (third rule);
//   VARIANT 7  as 0, with the value read from the table poisoned again: the lookup and the branch are reported.
//
// Build and run: see run.sh.
#include <stdint.h>
#include <stdio.h>
#include <valgrind/memcheck.h>

#define poison(address, length) VALGRIND_MAKE_MEM_UNDEFINED(address, length)
#define unpoison(address, length) VALGRIND_MAKE_MEM_DEFINED(address, length)

#ifndef VARIANT
#define VARIANT 0
#endif

static const uint8_t TABLE[16] = {0xC, 0x5, 0x6, 0xB, 0x9, 0x0, 0xA, 0xD, 0x3, 0xE, 0xF, 0x8, 0x4, 0x7, 0x1, 0x2};

// Stands for a piece of work which is done on one side of a branch only: the call forces the compiler
// to keep a conditional jump (a simple assignment would be compiled without one).
static volatile uint32_t work_counter;
__attribute__((noinline)) static void extra_work(void) {
    work_counter++;
}

// all ones if a == b, 0 otherwise, without branch (a, b < 2^31)
static uint32_t mask_if_equal(uint32_t a, uint32_t b) {
    return 0u - (((a ^ b) - 1u) >> 31);
}

// The value of the table at a secret index.
__attribute__((noinline)) static uint8_t substitute(uint8_t secret_index) {
#if VARIANT == 0 || VARIANT == 7
    return TABLE[secret_index & 0xFu];              // a load at a secret address
#else
    uint32_t value = 0;
    for (uint32_t i = 0; i < 16; i++) {             // every entry is read, the right one is kept with a mask
        value |= TABLE[i] & mask_if_equal(i, secret_index & 0xFu);
    }
    return (uint8_t) value;
#endif
}

// Returns 1 if the substituted value is at least 8.
__attribute__((noinline)) static uint32_t lookup_then_branch(uint8_t secret_index) {
    uint8_t value = substitute(secret_index);
#if VARIANT == 7
    poison(&value, sizeof(value));                  // the lookup lost the taint: the value is marked secret again
#endif
#if VARIANT == 2
    return (uint32_t) (value >> 3) & 1u;
#else
    if (value >= 8) {                               // a branch on a secret value
        extra_work();
        return 1;
    }
    return 0;
#endif
}

// A branch on a secret whose condition is true for one value out of 2^32.
__attribute__((noinline)) static uint32_t rare_direction(uint32_t secret) {
    if (secret == 0xDEADBEEFu) {
        extra_work();
        return 1;
    }
    return 0;
}

// XORs the bytes of a secret message of public length; the bytes after the 16th are handled by other code,
// which branches on them.
__attribute__((noinline)) static uint32_t checksum(const uint8_t *secret, uint32_t public_length) {
    uint32_t sum = 0;
    for (uint32_t i = 0; i < public_length && i < 16; i++) {
        sum ^= secret[i];
    }
    for (uint32_t i = 16; i < public_length; i++) {
        if (secret[i] & 1u) {                       // a branch on a secret, reached for a length above 16 only
            extra_work();
        }
    }
    return sum;
}

// A division of a secret by a secret.
__attribute__((noinline)) static uint32_t divide(uint32_t secret_a, uint32_t secret_b) {
    return secret_a / (secret_b | 1u);
}

int main(void) {
    uint8_t secret[32];
    for (uint32_t i = 0; i < sizeof(secret); i++) {
        secret[i] = (uint8_t) (0x3Du * (i + 1) + 0xF1u);
    }
    uint32_t words[2] = {0x12345678u, 0x00000BEEu};
    poison(secret, sizeof(secret));
    poison(words, sizeof(words));

    volatile uint32_t result = 0;
#if VARIANT <= 2 || VARIANT == 7
    result = lookup_then_branch(secret[0]);
#elif VARIANT == 3
    result = rare_direction(words[0]);
#elif VARIANT == 4
    result = checksum(secret, 16);
#elif VARIANT == 5
    result = checksum(secret, 17);
#else
    result = divide(words[0], words[1]);
#endif
    uint32_t output = result;
    unpoison(&output, sizeof(output));
    printf("variant %d: result %u\n", VARIANT, output);
    return 0;
}
