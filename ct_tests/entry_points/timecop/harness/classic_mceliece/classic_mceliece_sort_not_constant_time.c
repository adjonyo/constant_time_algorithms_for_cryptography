

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/classic_mceliece/classic_mceliece.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint64_t values[64] = {0};

            uint16_t len =  64 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 64 * sizeof(uint64_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 64 * sizeof(uint64_t));

                memcpy(values, ct_random_data_block + 0, 64 * sizeof(uint64_t));



        poison(values, 64 * sizeof(uint64_t));
	uint8_t ct_result = classic_mceliece_sort_not_constant_time(values, len);

        unpoison(values, 64 * sizeof(uint64_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

