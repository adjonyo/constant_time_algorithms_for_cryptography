

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/mldsa/mldsa.h"

        #include "ctw_mldsa.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            int32_t pc[256] = {0};

            int32_t pa[256] = {0};

            int32_t pb[256] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 256 * sizeof(int32_t) + 256 * sizeof(int32_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 256 * sizeof(int32_t) + 256 * sizeof(int32_t));

                memcpy(pa, ct_random_data_block + 0, 256 * sizeof(int32_t));

                memcpy(pb, ct_random_data_block + 0 + 256 * sizeof(int32_t), 256 * sizeof(int32_t));



        poison(pa, 256 * sizeof(int32_t));
        poison(pb, 256 * sizeof(int32_t));
	uint8_t ct_result = ctw_mldsa_pointwise_multiply(pc, pa, pb);

        unpoison(pa, 256 * sizeof(int32_t));
        unpoison(pb, 256 * sizeof(int32_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

