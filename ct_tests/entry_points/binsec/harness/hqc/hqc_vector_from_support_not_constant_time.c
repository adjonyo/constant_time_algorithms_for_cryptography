

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint64_t hq_a[277] = {0};

                    uint32_t hq_positions[76] = {0};


    int main(){
    	uint8_t ct_result = ctw_hqc_vector_from_support_not_constant_time(hq_a, hq_positions);
    	exit(ct_result);
    }

