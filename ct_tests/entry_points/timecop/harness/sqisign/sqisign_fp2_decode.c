

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "ctw_sqisign.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint32_t sq_a[22] = {0};

            uint8_t sq_bytes[82] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 82 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 82 * sizeof(uint8_t));

                memcpy(sq_bytes, ct_random_data_block + 0, 82 * sizeof(uint8_t));



        poison(sq_bytes, 82 * sizeof(uint8_t));
	uint8_t ct_result = ctw_sqisign_fp2_decode(sq_a, sq_bytes);

        unpoison(sq_bytes, 82 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

