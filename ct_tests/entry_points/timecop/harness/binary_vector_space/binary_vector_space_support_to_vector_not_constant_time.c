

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

            uint8_t vector[8] = {0};

            uint32_t random_words[8] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 8 * sizeof(uint32_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 8 * sizeof(uint32_t));

                memcpy(random_words, ct_random_data_block + 0, 8 * sizeof(uint32_t));



        poison(random_words, 8 * sizeof(uint32_t));
	int16_t ct_result = ctw_binary_vector_space_support_to_vector_not_constant_time(vector, random_words);

        unpoison(random_words, 8 * sizeof(uint32_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

