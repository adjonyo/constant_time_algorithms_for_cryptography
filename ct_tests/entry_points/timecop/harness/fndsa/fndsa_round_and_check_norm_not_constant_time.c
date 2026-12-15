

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

                int16_t s2[N] = {0};

                uint16_t hc[N] = {0};

                uint64_t v0[N] = {0};

                uint64_t v1[N] = {0};



    uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + N * sizeof(uint16_t) + N * sizeof(uint64_t) + N * sizeof(uint64_t), sizeof(uint8_t));
    ct_randombytes(ct_random_data_block, 0 + N * sizeof(uint16_t) + N * sizeof(uint64_t) + N * sizeof(uint64_t));

                    memcpy(hc, ct_random_data_block + 0, N * sizeof(uint16_t));

                    memcpy(v0, ct_random_data_block + 0 + N * sizeof(uint16_t), N * sizeof(uint64_t));

                    memcpy(v1, ct_random_data_block + 0 + N * sizeof(uint16_t) + N * sizeof(uint64_t), N * sizeof(uint64_t));



            poison(v0, N * sizeof(uint64_t));
            poison(v1, N * sizeof(uint64_t));
    	uint8_t ct_result = fndsa_round_and_check_norm_not_constant_time(s2, hc, v0, v1);

            unpoison(v0, N * sizeof(uint64_t));
            unpoison(v1, N * sizeof(uint64_t));
    	(void)ct_result;
    	free(ct_random_data_block);
    }
    	return 0;
    }

