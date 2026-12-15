

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/fndsa/fndsa.h"

        #include "src/fndsa/fndsa_fft.h"

        #include "ctw_fndsa.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint16_t a = 1 ;

            uint16_t b = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 1 * sizeof(uint16_t) + 1 * sizeof(uint16_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 1 * sizeof(uint16_t) + 1 * sizeof(uint16_t));

                memcpy(&a, ct_random_data_block + 0, sizeof(uint16_t));

                memcpy(&b, ct_random_data_block + 0 + 1 * sizeof(uint16_t), sizeof(uint16_t));



        poison(&a, 1 * sizeof(uint16_t));
        poison(&b, 1 * sizeof(uint16_t));
	uint16_t ct_result = ctw_fndsa_mod_q_mul_not_constant_time(a, b);

        unpoison(&a, 1 * sizeof(uint16_t));
        unpoison(&b, 1 * sizeof(uint16_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

