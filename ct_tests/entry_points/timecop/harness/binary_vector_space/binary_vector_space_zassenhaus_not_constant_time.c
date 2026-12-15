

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

            uint16_t u[3] = {0};

            uint16_t w[3] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 3 * sizeof(uint16_t) + 3 * sizeof(uint16_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 3 * sizeof(uint16_t) + 3 * sizeof(uint16_t));

                memcpy(u, ct_random_data_block + 0, 3 * sizeof(uint16_t));

                memcpy(w, ct_random_data_block + 0 + 3 * sizeof(uint16_t), 3 * sizeof(uint16_t));



        poison(u, 3 * sizeof(uint16_t));
        poison(w, 3 * sizeof(uint16_t));
	int16_t ct_result = ctw_binary_vector_space_zassenhaus_not_constant_time(u, w);

        unpoison(u, 3 * sizeof(uint16_t));
        unpoison(w, 3 * sizeof(uint16_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

