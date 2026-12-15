

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "ctw_binary_vector_space.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint16_t matrix[12] = {0};

            uint16_t a[12] = {0};

            uint16_t b[12] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 12 * sizeof(uint16_t) + 12 * sizeof(uint16_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 12 * sizeof(uint16_t) + 12 * sizeof(uint16_t));

                memcpy(a, ct_random_data_block + 0, 12 * sizeof(uint16_t));

                memcpy(b, ct_random_data_block + 0 + 12 * sizeof(uint16_t), 12 * sizeof(uint16_t));



        poison(a, 12 * sizeof(uint16_t));
        poison(b, 12 * sizeof(uint16_t));
	int16_t ct_result = ctw_binary_vector_space_matrix_mul_not_constant_time(matrix, a, b);

        unpoison(a, 12 * sizeof(uint16_t));
        unpoison(b, 12 * sizeof(uint16_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

