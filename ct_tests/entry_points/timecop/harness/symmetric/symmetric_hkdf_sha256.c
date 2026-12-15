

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

            uint8_t sy_output[64] = {0};

            size_t sy_output_len =  64 ;

            uint8_t sy_key[32] = {0};

            size_t sy_key_len =  32 ;

            uint8_t sy_salt[16] = {0};

            size_t sy_salt_len =  16 ;

            uint8_t sy_info[8] = {0};

            size_t sy_info_len =  8 ;



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 32 * sizeof(uint8_t) + 16 * sizeof(uint8_t) + 8 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 32 * sizeof(uint8_t) + 16 * sizeof(uint8_t) + 8 * sizeof(uint8_t));

                memcpy(sy_key, ct_random_data_block + 0, 32 * sizeof(uint8_t));

                memcpy(sy_salt, ct_random_data_block + 0 + 32 * sizeof(uint8_t), 16 * sizeof(uint8_t));

                memcpy(sy_info, ct_random_data_block + 0 + 32 * sizeof(uint8_t) + 16 * sizeof(uint8_t), 8 * sizeof(uint8_t));



        poison(sy_key, 32 * sizeof(uint8_t));
	uint8_t ct_result = symmetric_hkdf_sha256(sy_output, sy_output_len, sy_key, sy_key_len, sy_salt, sy_salt_len, sy_info, sy_info_len);

        unpoison(sy_key, 32 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

