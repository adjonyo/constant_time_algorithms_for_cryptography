

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "ctw_binary_field.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint16_t c[2] = {0};

            uint16_t a[2] = {0};

            uint16_t b[2] = {0};

            uint8_t bit_position =  9 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 2 * sizeof(uint16_t) + 2 * sizeof(uint16_t) + 2 * sizeof(uint16_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 2 * sizeof(uint16_t) + 2 * sizeof(uint16_t) + 2 * sizeof(uint16_t));

                memcpy(c, ct_random_data_block + 0, 2 * sizeof(uint16_t));

                memcpy(a, ct_random_data_block + 0 + 2 * sizeof(uint16_t), 2 * sizeof(uint16_t));

                memcpy(b, ct_random_data_block + 0 + 2 * sizeof(uint16_t) + 2 * sizeof(uint16_t), 2 * sizeof(uint16_t));



        poison(c, 2 * sizeof(uint16_t));
        poison(a, 2 * sizeof(uint16_t));
        poison(b, 2 * sizeof(uint16_t));
	uint8_t ct_result = ctw_binary_field_conditional_assignment_not_constant_time(c, a, b, bit_position);

        unpoison(c, 2 * sizeof(uint16_t));
        unpoison(a, 2 * sizeof(uint16_t));
        unpoison(b, 2 * sizeof(uint16_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

