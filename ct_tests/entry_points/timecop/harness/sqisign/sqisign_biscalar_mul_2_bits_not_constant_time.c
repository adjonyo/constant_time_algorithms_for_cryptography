

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "ctw_sqisign.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint32_t sq_r[44] = {0};

            uint32_t sq_m[11] = {0};

            uint32_t sq_n[11] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 11 * sizeof(uint32_t) + 11 * sizeof(uint32_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 11 * sizeof(uint32_t) + 11 * sizeof(uint32_t));

                memcpy(sq_m, ct_random_data_block + 0, 11 * sizeof(uint32_t));

                memcpy(sq_n, ct_random_data_block + 0 + 11 * sizeof(uint32_t), 11 * sizeof(uint32_t));



        poison(sq_m, 11 * sizeof(uint32_t));
        poison(sq_n, 11 * sizeof(uint32_t));
	uint8_t ct_result = ctw_sqisign_biscalar_mul_2_bits_not_constant_time(sq_r, sq_m, sq_n);

        unpoison(sq_m, 11 * sizeof(uint32_t));
        unpoison(sq_n, 11 * sizeof(uint32_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

