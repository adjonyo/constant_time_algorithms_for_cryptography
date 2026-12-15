

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #define VALGRIND_ENABLE_TIMECOP_MODE
    #include <poison.h>
    #include "toolchain_randombytes.h"


            #include "src/bike/bike.h"

            #include "ctw_bike.h"

    #define WORDS 193
#define BLOCK_BYTES 1541
#define D 71
#define T 134
#define PK_BYTES 1541
#define SK_BYTES 5223
#define CT_BYTES 1573


    #ifndef TIMECOP_ITERATIONS
    #define TIMECOP_ITERATIONS 1
    #endif


    int main(){
    // The target is run TIMECOP_ITERATIONS times, with new random inputs each time
    for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

                uint64_t pa[WORDS] = {0};

                uint64_t pb[WORDS] = {0};

                uint8_t kseed[32] = {0};

                uint8_t ksigma[32] = {0};

                uint8_t kmsg[32] = {0};



    uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 32 * sizeof(uint8_t) + 32 * sizeof(uint8_t) + 32 * sizeof(uint8_t), sizeof(uint8_t));
    ct_randombytes(ct_random_data_block, 0 + 32 * sizeof(uint8_t) + 32 * sizeof(uint8_t) + 32 * sizeof(uint8_t));

                    memcpy(kseed, ct_random_data_block + 0, 32 * sizeof(uint8_t));

                    memcpy(ksigma, ct_random_data_block + 0 + 32 * sizeof(uint8_t), 32 * sizeof(uint8_t));

                    memcpy(kmsg, ct_random_data_block + 0 + 32 * sizeof(uint8_t) + 32 * sizeof(uint8_t), 32 * sizeof(uint8_t));



            poison(kseed, 32 * sizeof(uint8_t));
            poison(ksigma, 32 * sizeof(uint8_t));
            poison(kmsg, 32 * sizeof(uint8_t));
    	uint8_t ct_result = ctw_bike_decode_not_constant_time(pa, pb, kseed, ksigma, kmsg);

            unpoison(kseed, 32 * sizeof(uint8_t));
            unpoison(ksigma, 32 * sizeof(uint8_t));
            unpoison(kmsg, 32 * sizeof(uint8_t));
    	(void)ct_result;
    	free(ct_random_data_block);
    }
    	return 0;
    }

