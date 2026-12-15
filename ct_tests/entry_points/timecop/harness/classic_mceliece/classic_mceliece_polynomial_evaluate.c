

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/classic_mceliece/classic_mceliece.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint16_t f[65] = {0};

            uint16_t a = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 65 * sizeof(uint16_t) + 1 * sizeof(uint16_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 65 * sizeof(uint16_t) + 1 * sizeof(uint16_t));

                memcpy(f, ct_random_data_block + 0, 65 * sizeof(uint16_t));

                memcpy(&a, ct_random_data_block + 0 + 65 * sizeof(uint16_t), sizeof(uint16_t));



        poison(f, 65 * sizeof(uint16_t));
        poison(&a, 1 * sizeof(uint16_t));
	uint16_t ct_result = classic_mceliece_polynomial_evaluate(f, a);

        unpoison(f, 65 * sizeof(uint16_t));
        unpoison(&a, 1 * sizeof(uint16_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

