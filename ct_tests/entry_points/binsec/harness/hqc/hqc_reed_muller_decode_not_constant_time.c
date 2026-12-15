

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint8_t hq_message[46] = {0};

                    uint64_t hq_received[277] = {0};


    int main(){
    	uint8_t ct_result = ctw_hqc_reed_muller_decode_not_constant_time(hq_message, hq_received);
    	exit(ct_result);
    }

