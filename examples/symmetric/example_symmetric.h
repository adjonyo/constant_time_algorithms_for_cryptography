#ifndef CT_ALGO_EXAMPLE_SYMMETRIC_H
#define CT_ALGO_EXAMPLE_SYMMETRIC_H

#include "../../src/symmetric/symmetric.h"

int8_t example_symmetric_aes_sbox_two_ways();
int8_t example_symmetric_ctr_drbg_seeds_a_key_generation();
int8_t example_symmetric_mlkem_then_aes_gcm();
int8_t example_symmetric_mlkem_then_chacha20_poly1305();
int8_t example_symmetric_tag_comparison_leak();

#endif //CT_ALGO_EXAMPLE_SYMMETRIC_H
