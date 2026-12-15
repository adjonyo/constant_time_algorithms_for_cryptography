

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/sha3/sha3.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t digest[64] = {0};

            size_t dgst_size =  64 ;

            uint8_t message[64] = {0};

            size_t msg_size =  64 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 64 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 64 * sizeof(uint8_t));

                memcpy(message, ct_random_data_block + 0, 64 * sizeof(uint8_t));



        poison(message, 64 * sizeof(uint8_t));
	uint8_t ct_result = sha3_shake128(digest, dgst_size, message, msg_size);

        unpoison(message, 64 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

