

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/classic_mceliece/classic_mceliece.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint16_t out[64] = {0};

            uint16_t a[64] = {0};

            uint16_t b[64] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 64 * sizeof(uint16_t) + 64 * sizeof(uint16_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 64 * sizeof(uint16_t) + 64 * sizeof(uint16_t));

                memcpy(a, ct_random_data_block + 0, 64 * sizeof(uint16_t));

                memcpy(b, ct_random_data_block + 0 + 64 * sizeof(uint16_t), 64 * sizeof(uint16_t));



        poison(a, 64 * sizeof(uint16_t));
        poison(b, 64 * sizeof(uint16_t));
	uint8_t ct_result = classic_mceliece_extension_multiply(out, a, b);

        unpoison(a, 64 * sizeof(uint16_t));
        unpoison(b, 64 * sizeof(uint16_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

