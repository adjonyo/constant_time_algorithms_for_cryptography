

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

    #define SIG_LEN 3309
#define MASK_LEN 4000
#define MSG_LEN 32
#define CTX_LEN 8


    #ifndef TIMECOP_ITERATIONS
    #define TIMECOP_ITERATIONS 1
    #endif


    int main(){
    // The target is run TIMECOP_ITERATIONS times, with new random inputs each time
    for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

                uint8_t sig[SIG_LEN] = {0};

                uint8_t sk_mask[MASK_LEN] = {0};

                uint8_t msg[MSG_LEN] = {0};

                uint8_t ctx[CTX_LEN] = {0};

                uint8_t rnd[32] = {0};



    uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 32 * sizeof(uint8_t), sizeof(uint8_t));
    ct_randombytes(ct_random_data_block, 0 + 32 * sizeof(uint8_t));

                    memcpy(rnd, ct_random_data_block + 0, 32 * sizeof(uint8_t));



            poison(sk_mask, MASK_LEN * sizeof(uint8_t));
            poison(rnd, 32 * sizeof(uint8_t));
    	uint8_t ct_result = ctw_mldsa_sign_not_constant_time(sig, sk_mask, msg, ctx, rnd);

            unpoison(sk_mask, MASK_LEN * sizeof(uint8_t));
            unpoison(rnd, 32 * sizeof(uint8_t));
    	(void)ct_result;
    	free(ct_random_data_block);
    }
    	return 0;
    }

