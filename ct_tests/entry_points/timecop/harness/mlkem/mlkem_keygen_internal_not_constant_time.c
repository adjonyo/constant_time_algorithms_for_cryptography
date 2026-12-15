

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "ctw_mlkem.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t d[32] = {0};

            uint8_t z[32] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 32 * sizeof(uint8_t) + 32 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 32 * sizeof(uint8_t) + 32 * sizeof(uint8_t));

                memcpy(d, ct_random_data_block + 0, 32 * sizeof(uint8_t));

                memcpy(z, ct_random_data_block + 0 + 32 * sizeof(uint8_t), 32 * sizeof(uint8_t));



        poison(d, 32 * sizeof(uint8_t));
        poison(z, 32 * sizeof(uint8_t));
	uint8_t ct_result = ctw_mlkem_keygen_internal_not_constant_time(d, z);

        unpoison(d, 32 * sizeof(uint8_t));
        unpoison(z, 32 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

