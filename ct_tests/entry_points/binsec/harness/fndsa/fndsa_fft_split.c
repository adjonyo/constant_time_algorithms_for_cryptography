

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"

    #define FFT_N 16
#define FFT_HN 8
#define FFT_LOGN 4



                    uint64_t fh0[FFT_HN] = {0};

                    uint64_t fh1[FFT_HN] = {0};

                    uint64_t fa[FFT_N] = {0};

                    uint8_t logn =  FFT_LOGN;


    int main(){
    	uint8_t ct_result = fndsa_fft_split(fh0, fh1, fa, logn);
    	exit(ct_result);
    }

