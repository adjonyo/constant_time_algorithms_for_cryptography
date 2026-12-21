#ifndef CT_ALGO_EXERCISES_TOY_H
#define CT_ALGO_EXERCISES_TOY_H

#include <stdint.h>

// Toy primitives used by the exercises in place of a hash function, a stream cipher and a message
// authentication code. They are NOT cryptographic. They are constant time with respect to the content of their
// inputs (additions, rotations by constants and XORs only); the lengths are public.

// out = H(in), 16 bytes
void ex_toy_hash(uint8_t out[16], const uint8_t *in, uint16_t len);
// out = len bytes of a keystream derived from the seed
void ex_toy_stream(uint8_t *out, uint16_t len, const uint8_t seed[16]);
// tag = MAC(key, msg), 16 bytes
void ex_toy_mac(uint8_t tag[16], const uint8_t key[16], const uint8_t *msg, uint16_t len);

#endif
