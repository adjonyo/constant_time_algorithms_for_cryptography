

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

                uint16_t digits[33] = {0};

                uint8_t secret_in[25] = {0};

                uint8_t b =  6 ;

                uint16_t digits_len =  33 ;



    uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + 25 * sizeof(uint8_t), sizeof(uint8_t));
    ct_randombytes(ct_random_data_block, 0 + 25 * sizeof(uint8_t));

                    memcpy(secret_in, ct_random_data_block + 0, 25 * sizeof(uint8_t));



            poison(secret_in, 25 * sizeof(uint8_t));
    	uint8_t ct_result = slhdsa_base_2b_reference(digits, secret_in, b, digits_len);

            unpoison(secret_in, 25 * sizeof(uint8_t));
    	(void)ct_result;
    	free(ct_random_data_block);
    }
    	return 0;
    }

