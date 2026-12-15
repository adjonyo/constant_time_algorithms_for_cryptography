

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

                uint64_t pc[WORDS] = {0};

                uint64_t pa[WORDS] = {0};

                uint32_t sidx[D] = {0};

                uint32_t sthreshold = 1 ;



    uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + WORDS * sizeof(uint64_t) + D * sizeof(uint32_t) + 1 * sizeof(uint32_t), sizeof(uint8_t));
    ct_randombytes(ct_random_data_block, 0 + WORDS * sizeof(uint64_t) + D * sizeof(uint32_t) + 1 * sizeof(uint32_t));

                    memcpy(pa, ct_random_data_block + 0, WORDS * sizeof(uint64_t));

                    memcpy(sidx, ct_random_data_block + 0 + WORDS * sizeof(uint64_t), D * sizeof(uint32_t));

                    memcpy(&sthreshold, ct_random_data_block + 0 + WORDS * sizeof(uint64_t) + D * sizeof(uint32_t), sizeof(uint32_t));



            poison(pa, WORDS * sizeof(uint64_t));
            poison(sidx, D * sizeof(uint32_t));
            poison(&sthreshold, 1 * sizeof(uint32_t));
    	uint8_t ct_result = ctw_bike_decoder_counters_at_least_not_constant_time(pc, pa, sidx, sthreshold);

            unpoison(pa, WORDS * sizeof(uint64_t));
            unpoison(sidx, D * sizeof(uint32_t));
            unpoison(&sthreshold, 1 * sizeof(uint32_t));
    	(void)ct_result;
    	free(ct_random_data_block);
    }
    	return 0;
    }

