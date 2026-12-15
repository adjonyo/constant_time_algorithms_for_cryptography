

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"




                    uint8_t rb[CTW_FNDSA_SAMPLER_BYTES] = {0};


    int main(){
    	uint8_t ct_result = ctw_fndsa_sampler_init_with_random_bytes(rb);
    	exit(ct_result);
    }

