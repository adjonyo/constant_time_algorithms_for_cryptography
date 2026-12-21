#include <stdint.h>

// Data-independent timing on AArch64: the bit DIT of the processor state (bit 24 of the register DIT).
// On the other architectures the two functions do nothing and return 0.

// Returns 1 if the bit is set, 0 otherwise.
uint32_t ex_p08_dit_is_set(void) {
#if defined(__aarch64__)
    uint64_t dit;
    __asm__ volatile("mrs %0, dit" : "=r"(dit));
    return (uint32_t) ((dit >> 24) & 1);
#else
    return 0;
#endif
}

// Sets the bit, and returns 1 if it was already set, 0 otherwise.
// The processor must implement FEAT_DIT: on Linux, test the bit HWCAP_DIT of getauxval(AT_HWCAP) first.
uint32_t ex_p08_dit_enable(void) {
#if defined(__aarch64__)
    uint32_t was_set = ex_p08_dit_is_set();
    __asm__ volatile("msr dit, #1");
    return was_set;
#else
    return 0;
#endif
}
