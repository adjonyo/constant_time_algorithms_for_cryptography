

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/utils/utils.h"

#define LEN 32


#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t a[LEN] = {0};

            uint8_t b[LEN] = {0};

            uint16_t len =  LEN ;

            uint8_t bit = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + LEN * sizeof(uint8_t) + LEN * sizeof(uint8_t) + 1 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + LEN * sizeof(uint8_t) + LEN * sizeof(uint8_t) + 1 * sizeof(uint8_t));

                memcpy(a, ct_random_data_block + 0, LEN * sizeof(uint8_t));

                memcpy(b, ct_random_data_block + 0 + LEN * sizeof(uint8_t), LEN * sizeof(uint8_t));

                memcpy(&bit, ct_random_data_block + 0 + LEN * sizeof(uint8_t) + LEN * sizeof(uint8_t), sizeof(uint8_t));



        poison(a, LEN * sizeof(uint8_t));
        poison(b, LEN * sizeof(uint8_t));
        poison(&bit, 1 * sizeof(uint8_t));
	utils_conditional_copy_not_constant_time(a, b, len, bit);

        unpoison(a, LEN * sizeof(uint8_t));
        unpoison(b, LEN * sizeof(uint8_t));
        unpoison(&bit, 1 * sizeof(uint8_t));

	free(ct_random_data_block);
}
	return 0;
}

