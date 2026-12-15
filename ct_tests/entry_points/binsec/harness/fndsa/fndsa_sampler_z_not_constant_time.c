

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"




                    uint8_t rb[CTW_FNDSA_SAMPLER_BYTES] = {0};

                    int16_t mufp = 1;

                    uint8_t sigoff = 1;


    int main(){
    	int32_t ct_result = ctw_fndsa_sampler_z_not_constant_time(rb, mufp, sigoff);
    	exit(ct_result);
    }

