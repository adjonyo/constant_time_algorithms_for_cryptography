

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "ctw_sqisign.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint32_t sq_curve[44] = {0};

            uint32_t sq_a[22] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 44 * sizeof(uint32_t) + 22 * sizeof(uint32_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 44 * sizeof(uint32_t) + 22 * sizeof(uint32_t));

                memcpy(sq_curve, ct_random_data_block + 0, 44 * sizeof(uint32_t));

                memcpy(sq_a, ct_random_data_block + 0 + 44 * sizeof(uint32_t), 22 * sizeof(uint32_t));



        poison(sq_curve, 44 * sizeof(uint32_t));
        poison(sq_a, 22 * sizeof(uint32_t));
	uint8_t ct_result = ctw_sqisign_curve_has_point_with_x(sq_curve, sq_a);

        unpoison(sq_curve, 44 * sizeof(uint32_t));
        unpoison(sq_a, 22 * sizeof(uint32_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

