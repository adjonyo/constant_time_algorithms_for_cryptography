

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/symmetric/symmetric.h"

        #include "ctw_symmetric.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t sy_a = 1 ;

            uint8_t sy_b = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 1 * sizeof(uint8_t) + 1 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 1 * sizeof(uint8_t) + 1 * sizeof(uint8_t));

                memcpy(&sy_a, ct_random_data_block + 0, sizeof(uint8_t));

                memcpy(&sy_b, ct_random_data_block + 0 + 1 * sizeof(uint8_t), sizeof(uint8_t));



        poison(&sy_a, 1 * sizeof(uint8_t));
        poison(&sy_b, 1 * sizeof(uint8_t));
	uint8_t ct_result = symmetric_aes_gf256_multiply_not_constant_time(sy_a, sy_b);

        unpoison(&sy_a, 1 * sizeof(uint8_t));
        unpoison(&sy_b, 1 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

