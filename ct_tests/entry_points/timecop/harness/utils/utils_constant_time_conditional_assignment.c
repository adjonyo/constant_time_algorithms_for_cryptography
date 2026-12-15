

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/utils/utils.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t a = 1 ;

            uint8_t b = 1 ;

            uint8_t c = 1 ;

            uint8_t j =  3 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 1 * sizeof(uint8_t) + 1 * sizeof(uint8_t) + 1 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 1 * sizeof(uint8_t) + 1 * sizeof(uint8_t) + 1 * sizeof(uint8_t));

                memcpy(&a, ct_random_data_block + 0, sizeof(uint8_t));

                memcpy(&b, ct_random_data_block + 0 + 1 * sizeof(uint8_t), sizeof(uint8_t));

                memcpy(&c, ct_random_data_block + 0 + 1 * sizeof(uint8_t) + 1 * sizeof(uint8_t), sizeof(uint8_t));



        poison(&a, 1 * sizeof(uint8_t));
        poison(&b, 1 * sizeof(uint8_t));
        poison(&c, 1 * sizeof(uint8_t));
	int8_t ct_result = utils_constant_time_conditional_assignment(a, b, c, j);

        unpoison(&a, 1 * sizeof(uint8_t));
        unpoison(&b, 1 * sizeof(uint8_t));
        unpoison(&c, 1 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

