#include <stdio.h>
#include "../../main/constants.h"
#include "example_lattice.h"

int8_t example_lattice_compress() {
    const uint16_t x = 1000;

    printf("\n");
    printf("x = %d, q = %d\n", x, POLYNOMIAL_RING_MODULUS);
    for (uint8_t d = 1; d <= 11; ++d) {
        uint16_t y = lattice_compress(x, d);
        printf("d = %2d: compress(x) = %4d, decompress(compress(x)) = %4d\n", d, y, lattice_decompress(y, d));
    }
    return EXAMPLE_SUCCESS;
}

// histogram of the discrete Gaussian sampler, over all its 2^16 inputs
int8_t example_lattice_sample_gaussian() {
    uint32_t count[2 * LATTICE_GAUSSIAN_TABLE_SIZE + 1] = {0};

    for (uint32_t random_bits = 0; random_bits < 65536; ++random_bits)
        count[lattice_sample_gaussian((uint16_t) random_bits) + (int16_t) LATTICE_GAUSSIAN_TABLE_SIZE]++;
    printf("\n");
    for (int16_t k = -8; k <= 8; ++k) {
        printf("%3d: ", k);
        for (uint32_t i = 0; i < count[k + (int16_t) LATTICE_GAUSSIAN_TABLE_SIZE] / 256; ++i)
            printf("*");
        printf("\n");
    }
    return EXAMPLE_SUCCESS;
}

int8_t example_lattice_sample_centered_binomial() {
    uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_RANDOM_BYTE_SIZE];
    polynomial_ring_element_t a;

    for (uint16_t i = 0; i < LATTICE_CENTERED_BINOMIAL_RANDOM_BYTE_SIZE; ++i)
        random_bytes[i] = (uint8_t) (37u * i + 11u);
    lattice_sample_centered_binomial(&a, random_bytes);
    printf("\nfirst 32 coefficients sampled from the centered binomial distribution with eta = 2:\n");
    for (uint8_t i = 0; i < 32; ++i)
        printf("%2d ", a.coefficients[i]);
    printf("\n");

    return EXAMPLE_SUCCESS;
}

int8_t example_lattice_message_encoding() {
    uint8_t message[LATTICE_MESSAGE_BYTE_SIZE] = {0xA5}, decoded[LATTICE_MESSAGE_BYTE_SIZE];
    polynomial_ring_element_t a;

    lattice_message_to_polynomial(&a, message);
    printf("\nfirst byte of the message  = 0x%02x\n", message[0]);
    printf("first 8 coefficients       = ");
    for (uint8_t i = 0; i < 8; ++i)
        printf("%4d ", a.coefficients[i]);
    // add a noise of 500 to each coefficient: the message is still recovered
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        a.coefficients[i] = (int16_t) (a.coefficients[i] + 500);
    printf("\nwith a noise of 500        = ");
    for (uint8_t i = 0; i < 8; ++i)
        printf("%4d ", a.coefficients[i]);
    lattice_polynomial_to_message(decoded, &a);
    printf("\ndecoded first byte         = 0x%02x\n", decoded[0]);

    if (decoded[0] == message[0])
        return EXAMPLE_SUCCESS;
    else
        return EXAMPLE_FAILURE;
}

int8_t example_lattice_implicit_rejection() {
    uint8_t ciphertext[16], tampered[16];
    uint8_t shared_secret[LATTICE_SHARED_SECRET_BYTE_SIZE], rejection_secret[LATTICE_SHARED_SECRET_BYTE_SIZE];

    for (uint8_t i = 0; i < 16; ++i)
        ciphertext[i] = tampered[i] = (uint8_t) (i * 7u);
    tampered[15] ^= 0x01u;

    for (uint8_t round = 0; round < 2; ++round) {
        for (uint8_t i = 0; i < LATTICE_SHARED_SECRET_BYTE_SIZE; ++i) {
            shared_secret[i] = 0x11;
            rejection_secret[i] = 0xEE;
        }
        lattice_implicit_rejection(shared_secret, rejection_secret, ciphertext, round == 0 ? ciphertext : tampered, 16);
        printf("\n%s ciphertext: first bytes of the key = %02x %02x %02x %02x",
               round == 0 ? "valid   " : "tampered", shared_secret[0], shared_secret[1], shared_secret[2], shared_secret[3]);
    }
    printf("\n");

    return EXAMPLE_SUCCESS;
}

// the Gaussian sampler which stops as soon as possible reads a number of table entries equal to the absolute value
// of its (secret) output; the constant-time one always reads the whole table
int8_t example_lattice_pairs() {
    const uint16_t random_bits[4] = {0x0000, 0x4000, 0xC001, 0xFFF0};

    printf("\nGaussian sampler: table entries read\n");
    printf("random bits    sample    variable time    constant time\n");
    for (uint8_t i = 0; i < 4; ++i) {
        int16_t sample = lattice_sample_gaussian_not_constant_time(random_bits[i]);
        int16_t magnitude = (int16_t) (sample < 0 ? -sample : sample);
        // the search reads one entry more than the value, unless the table is exhausted
        printf("0x%04x         %3d       %2d               %2d\n", random_bits[i], sample,
               magnitude + 1 > (int16_t) LATTICE_GAUSSIAN_TABLE_SIZE ? (int16_t) LATTICE_GAUSSIAN_TABLE_SIZE : magnitude + 1,
               LATTICE_GAUSSIAN_TABLE_SIZE);
        if (sample != lattice_sample_gaussian(random_bits[i]))
            return EXAMPLE_FAILURE;
    }

    printf("\ncompression of x = 1000 to 4 bits: with a division = %d, without = %d\n",
           lattice_compress_not_constant_time(1000, 4), lattice_compress(1000, 4));

    return EXAMPLE_SUCCESS;
}
