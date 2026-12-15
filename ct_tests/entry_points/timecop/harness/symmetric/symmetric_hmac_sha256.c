

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/symmetric/symmetric.h"

        #include "ctw_symmetric.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t sy_digest[32] = {0};

            uint8_t sy_key[32] = {0};

            size_t sy_key_len =  32 ;

            uint8_t sy_message[64] = {0};

            size_t sy_message_len =  64 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 32 * sizeof(uint8_t) + 64 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 32 * sizeof(uint8_t) + 64 * sizeof(uint8_t));

                memcpy(sy_key, ct_random_data_block + 0, 32 * sizeof(uint8_t));

                memcpy(sy_message, ct_random_data_block + 0 + 32 * sizeof(uint8_t), 64 * sizeof(uint8_t));



        poison(sy_key, 32 * sizeof(uint8_t));
        poison(sy_message, 64 * sizeof(uint8_t));
	uint8_t ct_result = symmetric_hmac_sha256(sy_digest, sy_key, sy_key_len, sy_message, sy_message_len);

        unpoison(sy_key, 32 * sizeof(uint8_t));
        unpoison(sy_message, 64 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

