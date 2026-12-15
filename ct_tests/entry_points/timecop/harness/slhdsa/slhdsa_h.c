

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #define VALGRIND_ENABLE_TIMECOP_MODE
    #include <poison.h>
    #include "toolchain_randombytes.h"


            #include "ctw_slhdsa.h"

    #define N 16
#define WOTS 560
#define XMSS 608
#define HT 13376
#define FORS 3696
#define SIG 17088


    #ifndef TIMECOP_ITERATIONS
    #define TIMECOP_ITERATIONS 1
    #endif


    int main(){
    // The target is run TIMECOP_ITERATIONS times, with new random inputs each time
    for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

                uint8_t out[N] = {0};

                uint8_t left[N] = {0};

                uint8_t right[N] = {0};



    uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + N * sizeof(uint8_t) + N * sizeof(uint8_t), sizeof(uint8_t));
    ct_randombytes(ct_random_data_block, 0 + N * sizeof(uint8_t) + N * sizeof(uint8_t));

                    memcpy(left, ct_random_data_block + 0, N * sizeof(uint8_t));

                    memcpy(right, ct_random_data_block + 0 + N * sizeof(uint8_t), N * sizeof(uint8_t));



            poison(left, N * sizeof(uint8_t));
            poison(right, N * sizeof(uint8_t));
    	uint8_t ct_result = ctw_slhdsa_h(out, left, right);

            unpoison(left, N * sizeof(uint8_t));
            unpoison(right, N * sizeof(uint8_t));
    	(void)ct_result;
    	free(ct_random_data_block);
    }
    	return 0;
    }

