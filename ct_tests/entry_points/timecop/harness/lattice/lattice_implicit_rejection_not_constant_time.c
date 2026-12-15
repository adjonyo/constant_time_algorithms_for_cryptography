

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/lattice/lattice.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t shared_secret[32] = {0};

            uint8_t rejection_secret[32] = {0};

            uint8_t ciphertext[768] = {0};

            uint8_t reencrypted[768] = {0};

            uint16_t ciphertext_byte_size =  768 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 32 * sizeof(uint8_t) + 32 * sizeof(uint8_t) + 768 * sizeof(uint8_t) + 768 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 32 * sizeof(uint8_t) + 32 * sizeof(uint8_t) + 768 * sizeof(uint8_t) + 768 * sizeof(uint8_t));

                memcpy(shared_secret, ct_random_data_block + 0, 32 * sizeof(uint8_t));

                memcpy(rejection_secret, ct_random_data_block + 0 + 32 * sizeof(uint8_t), 32 * sizeof(uint8_t));

                memcpy(ciphertext, ct_random_data_block + 0 + 32 * sizeof(uint8_t) + 32 * sizeof(uint8_t), 768 * sizeof(uint8_t));

                memcpy(reencrypted, ct_random_data_block + 0 + 32 * sizeof(uint8_t) + 32 * sizeof(uint8_t) + 768 * sizeof(uint8_t), 768 * sizeof(uint8_t));



        poison(shared_secret, 32 * sizeof(uint8_t));
        poison(rejection_secret, 32 * sizeof(uint8_t));
        poison(reencrypted, 768 * sizeof(uint8_t));
	uint8_t ct_result = lattice_implicit_rejection_not_constant_time(shared_secret, rejection_secret, ciphertext, reencrypted, ciphertext_byte_size);

        unpoison(shared_secret, 32 * sizeof(uint8_t));
        unpoison(rejection_secret, 32 * sizeof(uint8_t));
        unpoison(reencrypted, 768 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

