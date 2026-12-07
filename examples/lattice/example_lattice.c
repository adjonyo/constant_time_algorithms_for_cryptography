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
