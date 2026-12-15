

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "ctw_prime_field.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint32_t a[8] = {0};

            uint32_t b[8] = {0};

            uint32_t bit = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 8 * sizeof(uint32_t) + 8 * sizeof(uint32_t) + 1 * sizeof(uint32_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 8 * sizeof(uint32_t) + 8 * sizeof(uint32_t) + 1 * sizeof(uint32_t));

                memcpy(a, ct_random_data_block + 0, 8 * sizeof(uint32_t));

                memcpy(b, ct_random_data_block + 0 + 8 * sizeof(uint32_t), 8 * sizeof(uint32_t));

                memcpy(&bit, ct_random_data_block + 0 + 8 * sizeof(uint32_t) + 8 * sizeof(uint32_t), sizeof(uint32_t));



        poison(a, 8 * sizeof(uint32_t));
        poison(b, 8 * sizeof(uint32_t));
        poison(&bit, 1 * sizeof(uint32_t));
	uint8_t ct_result = ctw_prime_field_conditional_copy_not_constant_time(a, b, bit);

        unpoison(a, 8 * sizeof(uint32_t));
        unpoison(b, 8 * sizeof(uint32_t));
        unpoison(&bit, 1 * sizeof(uint32_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

