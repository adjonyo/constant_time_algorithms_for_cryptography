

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

            uint8_t chash[48] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 48 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 48 * sizeof(uint8_t));

                memcpy(chash, ct_random_data_block + 0, 48 * sizeof(uint8_t));



        poison(chash, 48 * sizeof(uint8_t));
	uint8_t ct_result = ctw_mldsa_sample_in_ball_not_constant_time(pc, chash);

        unpoison(chash, 48 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

