

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/fndsa/fndsa.h"

        #include "src/fndsa/fndsa_fft.h"

        #include "ctw_fndsa.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t rb[8] = {0};

            uint16_t xfp = 1 ;

            uint8_t ccsoff = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 8 * sizeof(uint8_t) + 1 * sizeof(uint16_t) + 1 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 8 * sizeof(uint8_t) + 1 * sizeof(uint16_t) + 1 * sizeof(uint8_t));

                memcpy(rb, ct_random_data_block + 0, 8 * sizeof(uint8_t));

                memcpy(&xfp, ct_random_data_block + 0 + 8 * sizeof(uint8_t), sizeof(uint16_t));

                memcpy(&ccsoff, ct_random_data_block + 0 + 8 * sizeof(uint8_t) + 1 * sizeof(uint16_t), sizeof(uint8_t));



        poison(rb, 8 * sizeof(uint8_t));
        poison(&xfp, 1 * sizeof(uint16_t));
        poison(&ccsoff, 1 * sizeof(uint8_t));
	uint8_t ct_result = ctw_fndsa_sampler_bernoulli_exp_not_constant_time(rb, xfp, ccsoff);

        unpoison(rb, 8 * sizeof(uint8_t));
        unpoison(&xfp, 1 * sizeof(uint16_t));
        unpoison(&ccsoff, 1 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

