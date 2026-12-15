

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

            uint16_t values[4096] = {0};

            uint8_t cbits[5888] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 4096 * sizeof(uint16_t) + 5888 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 4096 * sizeof(uint16_t) + 5888 * sizeof(uint8_t));

                memcpy(values, ct_random_data_block + 0, 4096 * sizeof(uint16_t));

                memcpy(cbits, ct_random_data_block + 0 + 4096 * sizeof(uint16_t), 5888 * sizeof(uint8_t));



        poison(values, 4096 * sizeof(uint16_t));
        poison(cbits, 5888 * sizeof(uint8_t));
	uint8_t ct_result = classic_mceliece_apply_control_bits_not_constant_time(values, cbits);

        unpoison(values, 4096 * sizeof(uint16_t));
        unpoison(cbits, 5888 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

