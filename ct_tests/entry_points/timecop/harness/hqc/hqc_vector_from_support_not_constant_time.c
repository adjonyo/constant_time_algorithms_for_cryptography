

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/hqc/hqc.h"

        #include "ctw_hqc.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint64_t hq_a[277] = {0};

            uint32_t hq_positions[76] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 76 * sizeof(uint32_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 76 * sizeof(uint32_t));

                memcpy(hq_positions, ct_random_data_block + 0, 76 * sizeof(uint32_t));



        poison(hq_positions, 76 * sizeof(uint32_t));
	uint8_t ct_result = ctw_hqc_vector_from_support_not_constant_time(hq_a, hq_positions);

        unpoison(hq_positions, 76 * sizeof(uint32_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

