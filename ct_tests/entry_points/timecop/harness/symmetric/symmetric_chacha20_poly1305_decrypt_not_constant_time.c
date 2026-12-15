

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

            uint8_t sy_output[40] = {0};

            uint8_t sy_key[32] = {0};

            uint8_t sy_nonce[12] = {0};

            uint8_t sy_associated_data[20] = {0};

            size_t sy_associated_data_len =  20 ;

            uint8_t sy_input[40] = {0};

            size_t sy_input_len =  40 ;

            uint8_t sy_tag[16] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 32 * sizeof(uint8_t) + 12 * sizeof(uint8_t) + 20 * sizeof(uint8_t) + 40 * sizeof(uint8_t) + 16 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 32 * sizeof(uint8_t) + 12 * sizeof(uint8_t) + 20 * sizeof(uint8_t) + 40 * sizeof(uint8_t) + 16 * sizeof(uint8_t));

                memcpy(sy_key, ct_random_data_block + 0, 32 * sizeof(uint8_t));

                memcpy(sy_nonce, ct_random_data_block + 0 + 32 * sizeof(uint8_t), 12 * sizeof(uint8_t));

                memcpy(sy_associated_data, ct_random_data_block + 0 + 32 * sizeof(uint8_t) + 12 * sizeof(uint8_t), 20 * sizeof(uint8_t));

                memcpy(sy_input, ct_random_data_block + 0 + 32 * sizeof(uint8_t) + 12 * sizeof(uint8_t) + 20 * sizeof(uint8_t), 40 * sizeof(uint8_t));

                memcpy(sy_tag, ct_random_data_block + 0 + 32 * sizeof(uint8_t) + 12 * sizeof(uint8_t) + 20 * sizeof(uint8_t) + 40 * sizeof(uint8_t), 16 * sizeof(uint8_t));



        poison(sy_key, 32 * sizeof(uint8_t));
	uint8_t ct_result = symmetric_chacha20_poly1305_decrypt_not_constant_time(sy_output, sy_key, sy_nonce, sy_associated_data, sy_associated_data_len, sy_input, sy_input_len, sy_tag);

        unpoison(sy_key, 32 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

