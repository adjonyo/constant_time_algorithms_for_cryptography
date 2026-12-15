

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "ctw_polynomial_ring.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            int16_t c[256] = {0};

            int16_t a[256] = {0};

            int16_t b[256] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 256 * sizeof(int16_t) + 256 * sizeof(int16_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 256 * sizeof(int16_t) + 256 * sizeof(int16_t));

                memcpy(a, ct_random_data_block + 0, 256 * sizeof(int16_t));

                memcpy(b, ct_random_data_block + 0 + 256 * sizeof(int16_t), 256 * sizeof(int16_t));



        poison(a, 256 * sizeof(int16_t));
        poison(b, 256 * sizeof(int16_t));
	uint8_t ct_result = ctw_polynomial_ring_mul_schoolbook_not_constant_time(c, a, b);

        unpoison(a, 256 * sizeof(int16_t));
        unpoison(b, 256 * sizeof(int16_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

