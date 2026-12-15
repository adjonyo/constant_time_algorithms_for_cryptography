

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint64_t hq_c[277] = {0};

                    uint64_t hq_a[277] = {0};

                    uint64_t hq_b[277] = {0};


    int main(){
    	uint8_t ct_result = ctw_hqc_vector_multiply_not_constant_time(hq_c, hq_a, hq_b);
    	exit(ct_result);
    }

