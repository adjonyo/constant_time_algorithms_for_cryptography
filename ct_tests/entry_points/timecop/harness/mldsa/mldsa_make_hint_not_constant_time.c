

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/mldsa/mldsa.h"

        #include "ctw_mldsa.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            int32_t va = 1 ;

            int32_t vb = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 1 * sizeof(int32_t) + 1 * sizeof(int32_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 1 * sizeof(int32_t) + 1 * sizeof(int32_t));

                memcpy(&va, ct_random_data_block + 0, sizeof(int32_t));

                memcpy(&vb, ct_random_data_block + 0 + 1 * sizeof(int32_t), sizeof(int32_t));



        poison(&va, 1 * sizeof(int32_t));
        poison(&vb, 1 * sizeof(int32_t));
	uint32_t ct_result = ctw_mldsa_make_hint_not_constant_time(va, vb);

        unpoison(&va, 1 * sizeof(int32_t));
        unpoison(&vb, 1 * sizeof(int32_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

