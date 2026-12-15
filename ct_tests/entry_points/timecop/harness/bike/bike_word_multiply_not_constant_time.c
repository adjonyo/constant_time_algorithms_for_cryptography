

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

                uint64_t wproduct[2] = {0};

                uint64_t wa = 1 ;

                uint64_t wb = 1 ;



    uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 1 * sizeof(uint64_t) + 1 * sizeof(uint64_t), sizeof(uint8_t));
    ct_randombytes(ct_random_data_block, 0 + 1 * sizeof(uint64_t) + 1 * sizeof(uint64_t));

                    memcpy(&wa, ct_random_data_block + 0, sizeof(uint64_t));

                    memcpy(&wb, ct_random_data_block + 0 + 1 * sizeof(uint64_t), sizeof(uint64_t));



            poison(&wa, 1 * sizeof(uint64_t));
            poison(&wb, 1 * sizeof(uint64_t));
    	uint8_t ct_result = bike_word_multiply_not_constant_time(wproduct, wa, wb);

            unpoison(&wa, 1 * sizeof(uint64_t));
            unpoison(&wb, 1 * sizeof(uint64_t));
    	(void)ct_result;
    	free(ct_random_data_block);
    }
    	return 0;
    }

