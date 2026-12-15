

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

            uint8_t rb[CTW_FNDSA_SAMPLER_BYTES] = {0};

            int16_t mufp = 1 ;

            uint8_t sigoff = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t) + 1 * sizeof(int16_t) + 1 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t) + 1 * sizeof(int16_t) + 1 * sizeof(uint8_t));

                memcpy(rb, ct_random_data_block + 0, CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t));

                memcpy(&mufp, ct_random_data_block + 0 + CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t), sizeof(int16_t));

                memcpy(&sigoff, ct_random_data_block + 0 + CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t) + 1 * sizeof(int16_t), sizeof(uint8_t));



        poison(rb, CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t));
        poison(&mufp, 1 * sizeof(int16_t));
        poison(&sigoff, 1 * sizeof(uint8_t));
	int32_t ct_result = ctw_fndsa_sampler_z_not_constant_time(rb, mufp, sigoff);

        unpoison(rb, CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t));
        unpoison(&mufp, 1 * sizeof(int16_t));
        unpoison(&sigoff, 1 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

