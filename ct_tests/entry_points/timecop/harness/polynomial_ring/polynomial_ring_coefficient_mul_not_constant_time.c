

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/polynomial_ring/polynomial_ring.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            int16_t y = 1 ;

            int16_t z = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 1 * sizeof(int16_t) + 1 * sizeof(int16_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 1 * sizeof(int16_t) + 1 * sizeof(int16_t));

                memcpy(&y, ct_random_data_block + 0, sizeof(int16_t));

                memcpy(&z, ct_random_data_block + 0 + 1 * sizeof(int16_t), sizeof(int16_t));



        poison(&y, 1 * sizeof(int16_t));
        poison(&z, 1 * sizeof(int16_t));
	int16_t ct_result = polynomial_ring_coefficient_mul_not_constant_time(y, z);

        unpoison(&y, 1 * sizeof(int16_t));
        unpoison(&z, 1 * sizeof(int16_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

