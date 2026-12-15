

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/prime_field/prime_field.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t output[32] = {0};

            uint8_t scalar[32] = {0};

            uint8_t point[32] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 32 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 32 * sizeof(uint8_t));

                memcpy(scalar, ct_random_data_block + 0, 32 * sizeof(uint8_t));



        poison(scalar, 32 * sizeof(uint8_t));
	uint8_t ct_result = prime_field_x25519_not_constant_time(output, scalar, point);

        unpoison(scalar, 32 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

