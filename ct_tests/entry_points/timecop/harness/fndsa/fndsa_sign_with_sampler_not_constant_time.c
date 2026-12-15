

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

    #define N 512
#define SK_LEN 1281
#define SIG_LEN 666
#define PK_LEN 897
#define SEED_LEN 32


    #ifndef TIMECOP_ITERATIONS
    #define TIMECOP_ITERATIONS 1
    #endif


    int main(){
    // The target is run TIMECOP_ITERATIONS times, with new random inputs each time
    for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

                uint8_t sig[SIG_LEN] = {0};

                uint8_t keymask[SK_LEN] = {0};

                uint8_t seed[SEED_LEN] = {0};



    uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + SK_LEN * sizeof(uint8_t) + SEED_LEN * sizeof(uint8_t), sizeof(uint8_t));
    ct_randombytes(ct_random_data_block, 0 + SK_LEN * sizeof(uint8_t) + SEED_LEN * sizeof(uint8_t));

                    memcpy(keymask, ct_random_data_block + 0, SK_LEN * sizeof(uint8_t));

                    memcpy(seed, ct_random_data_block + 0 + SK_LEN * sizeof(uint8_t), SEED_LEN * sizeof(uint8_t));



            poison(keymask, SK_LEN * sizeof(uint8_t));
            poison(seed, SEED_LEN * sizeof(uint8_t));
    	uint8_t ct_result = ctw_fndsa_sign_with_sampler_not_constant_time(sig, keymask, seed);

            unpoison(keymask, SK_LEN * sizeof(uint8_t));
            unpoison(seed, SEED_LEN * sizeof(uint8_t));
    	(void)ct_result;
    	free(ct_random_data_block);
    }
    	return 0;
    }

