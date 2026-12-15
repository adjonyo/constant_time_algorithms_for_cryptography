

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint64_t hq_a[277] = {0};

                    uint8_t hq_seed[32] = {0};


    int main(){
    	uint8_t ct_result = ctw_hqc_sample_fixed_weight_with_rejection_not_constant_time(hq_a, hq_seed);
    	exit(ct_result);
    }

