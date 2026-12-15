

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "ctw_lattice.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint16_t x = 1 ;

            uint8_t d =  4 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 1 * sizeof(uint16_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 1 * sizeof(uint16_t));

                memcpy(&x, ct_random_data_block + 0, sizeof(uint16_t));



        poison(&x, 1 * sizeof(uint16_t));
	uint16_t ct_result = ctw_lattice_compress_not_constant_time(x, d);

        unpoison(&x, 1 * sizeof(uint16_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

