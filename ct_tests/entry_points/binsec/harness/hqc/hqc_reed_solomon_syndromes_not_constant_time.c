

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint8_t hq_syndromes[30] = {0};

                    uint8_t hq_received[46] = {0};


    int main(){
    	uint8_t ct_result = hqc_reed_solomon_syndromes_not_constant_time(hq_syndromes, hq_received);
    	exit(ct_result);
    }

