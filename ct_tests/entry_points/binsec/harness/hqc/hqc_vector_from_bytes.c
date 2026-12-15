

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint64_t hq_a[277] = {0};

                    uint8_t hq_bytes[2209] = {0};


    int main(){
    	uint8_t ct_result = ctw_hqc_vector_from_bytes(hq_a, hq_bytes);
    	exit(ct_result);
    }

