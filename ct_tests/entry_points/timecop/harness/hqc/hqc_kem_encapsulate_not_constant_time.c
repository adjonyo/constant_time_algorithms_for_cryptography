

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VALGRIND_ENABLE_TIMECOP_MODE
#include <poison.h>
#include "toolchain_randombytes.h"


        #include "src/hqc/hqc.h"

        #include "ctw_hqc.h"



#ifndef TIMECOP_ITERATIONS
#define TIMECOP_ITERATIONS 1
#endif


int main(){
// The target is run TIMECOP_ITERATIONS times, with new random inputs each time
for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

            uint8_t hq_shared_secret[32] = {0};

            uint8_t hq_ciphertext[4433] = {0};

            uint8_t hq_message[16] = {0};

            uint8_t hq_salt[16] = {0};



uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 16 * sizeof(uint8_t) + 16 * sizeof(uint8_t), sizeof(uint8_t));
ct_randombytes(ct_random_data_block, 0 + 16 * sizeof(uint8_t) + 16 * sizeof(uint8_t));

                memcpy(hq_message, ct_random_data_block + 0, 16 * sizeof(uint8_t));

                memcpy(hq_salt, ct_random_data_block + 0 + 16 * sizeof(uint8_t), 16 * sizeof(uint8_t));



        poison(hq_message, 16 * sizeof(uint8_t));
        poison(hq_salt, 16 * sizeof(uint8_t));
	uint8_t ct_result = ctw_hqc_kem_encapsulate_not_constant_time(hq_shared_secret, hq_ciphertext, hq_message, hq_salt);

        unpoison(hq_message, 16 * sizeof(uint8_t));
        unpoison(hq_salt, 16 * sizeof(uint8_t));
	(void)ct_result;
	free(ct_random_data_block);
}
	return 0;
}

