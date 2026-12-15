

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

                uint8_t sk[SK_LEN] = {0};

                int8_t kf[N] = {0};

                int8_t kg[N] = {0};

                int8_t kF[N] = {0};



    uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + N * sizeof(int8_t) + N * sizeof(int8_t) + N * sizeof(int8_t), sizeof(uint8_t));
    ct_randombytes(ct_random_data_block, 0 + N * sizeof(int8_t) + N * sizeof(int8_t) + N * sizeof(int8_t));

                    memcpy(kf, ct_random_data_block + 0, N * sizeof(int8_t));

                    memcpy(kg, ct_random_data_block + 0 + N * sizeof(int8_t), N * sizeof(int8_t));

                    memcpy(kF, ct_random_data_block + 0 + N * sizeof(int8_t) + N * sizeof(int8_t), N * sizeof(int8_t));



            poison(kf, N * sizeof(int8_t));
            poison(kg, N * sizeof(int8_t));
            poison(kF, N * sizeof(int8_t));
    	uint8_t ct_result = fndsa_encode_secret_key_not_constant_time(sk, kf, kg, kF);

            unpoison(kf, N * sizeof(int8_t));
            unpoison(kg, N * sizeof(int8_t));
            unpoison(kF, N * sizeof(int8_t));
    	(void)ct_result;
    	free(ct_random_data_block);
    }
    	return 0;
    }

