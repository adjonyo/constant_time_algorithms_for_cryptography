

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

            uint32_t sq_r[44] = {0};

            uint32_t sq_s[44] = {0};

            uint32_t sq_p[44] = {0};

            uint32_t sq_q[44] = {0};

            uint32_t sq_d[44] = {0};

            uint32_t sq_curve[44] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 44 * sizeof(uint32_t) + 44 * sizeof(uint32_t) + 44 * sizeof(uint32_t) + 44 * sizeof(uint32_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 44 * sizeof(uint32_t) + 44 * sizeof(uint32_t) + 44 * sizeof(uint32_t) + 44 * sizeof(uint32_t));

                memcpy(sq_p, ct_random_data_block + 0, 44 * sizeof(uint32_t));

                memcpy(sq_q, ct_random_data_block + 0 + 44 * sizeof(uint32_t), 44 * sizeof(uint32_t));

                memcpy(sq_d, ct_random_data_block + 0 + 44 * sizeof(uint32_t) + 44 * sizeof(uint32_t), 44 * sizeof(uint32_t));

                memcpy(sq_curve, ct_random_data_block + 0 + 44 * sizeof(uint32_t) + 44 * sizeof(uint32_t) + 44 * sizeof(uint32_t), 44 * sizeof(uint32_t));



        poison(sq_p, 44 * sizeof(uint32_t));
        poison(sq_q, 44 * sizeof(uint32_t));
        poison(sq_d, 44 * sizeof(uint32_t));
        poison(sq_curve, 44 * sizeof(uint32_t));
	uint8_t ct_result = ctw_sqisign_xdbladd(sq_r, sq_s, sq_p, sq_q, sq_d, sq_curve);

        unpoison(sq_p, 44 * sizeof(uint32_t));
        unpoison(sq_q, 44 * sizeof(uint32_t));
        unpoison(sq_d, 44 * sizeof(uint32_t));
        unpoison(sq_curve, 44 * sizeof(uint32_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

