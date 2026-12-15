

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"




                    int64_t x = 1;

                    int32_t scale =  -8;


    int main(){
    	uint64_t ct_result = fndsa_fpr_scaled_not_constant_time(x, scale);
    	exit(ct_result);
    }

