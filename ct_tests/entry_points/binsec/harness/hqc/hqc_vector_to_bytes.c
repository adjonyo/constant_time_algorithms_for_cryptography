

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint8_t hq_bytes[2209] = {0};

                    uint64_t hq_a[277] = {0};


    int main(){
    	uint8_t ct_result = ctw_hqc_vector_to_bytes(hq_bytes, hq_a);
    	exit(ct_result);
    }

