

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

    #define FFT_N 16
#define FFT_HN 8
#define FFT_LOGN 4


    #ifndef TIMECOP_ITERATIONS
    #define TIMECOP_ITERATIONS 1
    #endif


    int main(){
    // The target is run TIMECOP_ITERATIONS times, with new random inputs each time
    for (size_t timecop_iteration = 0; timecop_iteration < TIMECOP_ITERATIONS; timecop_iteration++) {

                uint64_t fa[FFT_N] = {0};

                uint64_t fh0[FFT_HN] = {0};

                uint64_t fh1[FFT_HN] = {0};

                uint8_t logn =  FFT_LOGN ;



    uint8_t *ct_random_data_block = (uint8_t *)calloc(0 + FFT_HN * sizeof(uint64_t) + FFT_HN * sizeof(uint64_t), sizeof(uint8_t));
    ct_randombytes(ct_random_data_block, 0 + FFT_HN * sizeof(uint64_t) + FFT_HN * sizeof(uint64_t));

                    memcpy(fh0, ct_random_data_block + 0, FFT_HN * sizeof(uint64_t));

                    memcpy(fh1, ct_random_data_block + 0 + FFT_HN * sizeof(uint64_t), FFT_HN * sizeof(uint64_t));



            poison(fh0, FFT_HN * sizeof(uint64_t));
            poison(fh1, FFT_HN * sizeof(uint64_t));
    	uint8_t ct_result = fndsa_fft_merge(fa, fh0, fh1, logn);

            unpoison(fh0, FFT_HN * sizeof(uint64_t));
            unpoison(fh1, FFT_HN * sizeof(uint64_t));
    	(void)ct_result;
    	free(ct_random_data_block);
    }
    	return 0;
    }

