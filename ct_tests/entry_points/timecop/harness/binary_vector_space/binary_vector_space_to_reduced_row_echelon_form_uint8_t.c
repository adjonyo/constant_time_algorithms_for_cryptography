

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/binary_vector_space/binary_vector_space.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t matrix8[6] = {0};

            uint8_t number_of_rows =  6 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 6 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 6 * sizeof(uint8_t));

                memcpy(matrix8, ct_random_data_block + 0, 6 * sizeof(uint8_t));



        poison(matrix8, 6 * sizeof(uint8_t));
	int16_t ct_result = binary_vector_space_to_reduced_row_echelon_form_uint8_t(matrix8, number_of_rows);

        unpoison(matrix8, 6 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

