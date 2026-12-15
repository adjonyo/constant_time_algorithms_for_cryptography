

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "ctw_lattice.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            int16_t a[256] = {0};

            uint8_t random_bytes[192] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 192 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 192 * sizeof(uint8_t));

                memcpy(random_bytes, ct_random_data_block + 0, 192 * sizeof(uint8_t));



        poison(random_bytes, 192 * sizeof(uint8_t));
	uint8_t ct_result = ctw_lattice_sample_centered_binomial_eta3_not_constant_time(a, random_bytes);

        unpoison(random_bytes, 192 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

