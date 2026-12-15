

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint8_t hq_sigma[16] = {0};

                    uint8_t hq_syndromes[30] = {0};


    int main(){
    	uint8_t ct_result = hqc_reed_solomon_error_locator_not_constant_time(hq_sigma, hq_syndromes);
    	exit(ct_result);
    }

