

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

            uint64_t x = 1 ;

            uint32_t n = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 1 * sizeof(uint64_t) + 1 * sizeof(uint32_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 1 * sizeof(uint64_t) + 1 * sizeof(uint32_t));

                memcpy(&x, ct_random_data_block + 0, sizeof(uint64_t));

                memcpy(&n, ct_random_data_block + 0 + 1 * sizeof(uint64_t), sizeof(uint32_t));



        poison(&x, 1 * sizeof(uint64_t));
        poison(&n, 1 * sizeof(uint32_t));
	uint64_t ct_result = ctw_fndsa_fpr_shift_right_sticky_not_constant_time(x, n);

        unpoison(&x, 1 * sizeof(uint64_t));
        unpoison(&n, 1 * sizeof(uint32_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

