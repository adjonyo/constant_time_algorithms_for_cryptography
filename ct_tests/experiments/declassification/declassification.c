// Experiment for the section "Can Timecop be made complete?" of the book.
// A rejection sampler of secret values is run under Valgrind with its input marked secret (poisoned),
// in several variants selected at compile time:
//
//   VARIANT 0  no declassification: the branch on the accept bit is reported (false alarm);
//   VARIANT 1  the accept bit is declassified: nothing is reported;
//   VARIANT 2  as 1, with a real leak added (a branch on an accepted value): the leak is still reported;
//   VARIANT 3  the candidate is declassified instead of the accept bit (one line too early):
//              the real leak of variant 2 is no longer reported (missed leak);
//   VARIANT 4  a value which does not depend on the secret, but which the taint tracking considers secret:
//              reported (false alarm of the approximation);
//   VARIANT 5  as 4, with the value declassified: nothing is reported.
//
// Build and run: see run.sh. The marking uses the two client requests of Valgrind which Timecop wraps
// in its macros poison() and unpoison().
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <valgrind/memcheck.h>

#define poison(address, length) VALGRIND_MAKE_MEM_UNDEFINED(address, length)
#define unpoison(address, length) VALGRIND_MAKE_MEM_DEFINED(address, length)

#ifndef VARIANT
#define VARIANT 0
#endif

#define COUNT 8u

// 1 if a < b, 0 otherwise, without branch (a, b < 2^31)
static uint32_t is_less_than(uint32_t a, uint32_t b) {
    return (a - b) >> 31;
}

// Fills output with COUNT values uniform in [0, 5), taken from the half bytes of a secret stream:
// a half byte is kept if it is smaller than 15, and it is then reduced modulo 5 without division.
// The values are secret. The fact that a half byte is rejected is public: a rejected half byte is thrown away.
// Returns the number of half bytes which were read.
static uint32_t sample(uint8_t output[COUNT], const uint8_t *stream, uint32_t stream_length) {
    uint32_t produced = 0, read = 0;
    while (produced < COUNT && read < 2 * stream_length) {
        uint32_t candidate = (stream[read / 2] >> (4 * (read % 2))) & 0xFu;
        read++;
#if VARIANT == 3
        unpoison(&candidate, sizeof(candidate));    // WRONG: the candidate is secret, only the accept bit is public
#endif
        uint32_t accept = is_less_than(candidate, 15);
#if VARIANT == 1 || VARIANT == 2
        unpoison(&accept, sizeof(accept));          // the accept bit is public by design
#endif
        if (accept) {
            // candidate mod 5 for candidate < 15: floor(candidate * 205 / 1024) = floor(candidate / 5)
            uint32_t value = candidate - 5 * ((candidate * 205u) >> 10);
            output[produced++] = (uint8_t) value;
        }
    }
    return read;
}

int main(void) {
    uint8_t stream[16], output[COUNT] = {0};
    for (uint32_t i = 0; i < sizeof(stream); i++) {
        stream[i] = (uint8_t) (0x3Du * (i + 1) + 0xF1u);    // contains half bytes equal to 15
    }
    poison(stream, sizeof(stream));

    uint32_t read = 0;
    volatile uint32_t sink = 0;
#if VARIANT <= 3
    read = sample(output, stream, sizeof(stream));
#if VARIANT == 2 || VARIANT == 3
    if (output[0] == 3) {                           // a real leak: a branch on a secret value
        sink = 1;
    }
#endif
#else
    // The product of a secret by an even number has a low bit equal to 0, whatever the secret:
    // parity does not depend on the secret. The taint tracking does not know it.
    volatile uint32_t even = 2;
    uint32_t parity = ((uint32_t) stream[0] * even) & 1u;
#if VARIANT == 5
    unpoison(&parity, sizeof(parity));              // justified by the argument above, not by the tool
#endif
    if (parity) {
        sink = 1;
    }
#endif
    unpoison(output, sizeof(output));
    unpoison(&read, sizeof(read));
    printf("variant %d: %u half bytes read, sink %u\n", VARIANT, read, sink);
    return 0;
}
