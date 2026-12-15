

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



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t));

                memcpy(rb, ct_random_data_block + 0, CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t));



        poison(rb, CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t));
	uint8_t ct_result = ctw_fndsa_sampler_init_with_random_bytes(rb);

        unpoison(rb, CTW_FNDSA_SAMPLER_BYTES * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

