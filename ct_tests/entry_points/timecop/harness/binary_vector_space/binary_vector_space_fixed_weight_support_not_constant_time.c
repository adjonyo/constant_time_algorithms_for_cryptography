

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

            uint32_t support[8] = {0};

            uint16_t weight =  8 ;

            uint32_t length =  64 ;

            uint32_t random_words[8] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 8 * sizeof(uint32_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 8 * sizeof(uint32_t));

                memcpy(random_words, ct_random_data_block + 0, 8 * sizeof(uint32_t));



        poison(random_words, 8 * sizeof(uint32_t));
	int16_t ct_result = binary_vector_space_fixed_weight_support_not_constant_time(support, weight, length, random_words);

        unpoison(random_words, 8 * sizeof(uint32_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

