

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_output[48] = {0};

                    uint8_t sy_entropy[48] = {0};


    int main(){
    	uint8_t ct_result = ctw_symmetric_ctr_drbg_not_constant_time(sy_output, sy_entropy);
    	exit(ct_result);
    }

