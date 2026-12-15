

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint8_t hq_message[16] = {0};

                    uint8_t hq_received[46] = {0};


    int main(){
    	uint8_t ct_result = hqc_reed_solomon_decode_not_constant_time(hq_message, hq_received);
    	exit(ct_result);
    }

