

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

            uint64_t p = 1 ;

            uint64_t q = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 1 * sizeof(uint64_t) + 1 * sizeof(uint64_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 1 * sizeof(uint64_t) + 1 * sizeof(uint64_t));

                memcpy(&p, ct_random_data_block + 0, sizeof(uint64_t));

                memcpy(&q, ct_random_data_block + 0 + 1 * sizeof(uint64_t), sizeof(uint64_t));



        poison(&p, 1 * sizeof(uint64_t));
        poison(&q, 1 * sizeof(uint64_t));
	uint64_t ct_result = ctw_polynomial_ring_cyclic_mul_not_constant_time(p, q);

        unpoison(&p, 1 * sizeof(uint64_t));
        unpoison(&q, 1 * sizeof(uint64_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

