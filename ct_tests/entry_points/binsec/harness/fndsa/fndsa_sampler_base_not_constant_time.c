

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"




                    uint8_t rb[9] = {0};


    int main(){
    	int32_t ct_result = ctw_fndsa_sampler_base_not_constant_time(rb);
    	exit(ct_result);
    }

