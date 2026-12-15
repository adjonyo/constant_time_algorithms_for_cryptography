

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/utils/utils.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t table[256] = {0};

            uint16_t table_len =  256 ;

            uint8_t idx = 1 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 256 * sizeof(uint8_t) + 1 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 256 * sizeof(uint8_t) + 1 * sizeof(uint8_t));

                memcpy(table, ct_random_data_block + 0, 256 * sizeof(uint8_t));

                memcpy(&idx, ct_random_data_block + 0 + 256 * sizeof(uint8_t), sizeof(uint8_t));



        poison(&idx, 1 * sizeof(uint8_t));
	uint8_t ct_result = utils_lookup_uint8_t_not_constant_time(table, table_len, idx);

        unpoison(&idx, 1 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

