

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"




                    uint8_t rb[8] = {0};

                    uint16_t xfp = 1;

                    uint8_t ccsoff = 1;


    int main(){
    	uint8_t ct_result = ctw_fndsa_sampler_bernoulli_exp_not_constant_time(rb, xfp, ccsoff);
    	exit(ct_result);
    }

