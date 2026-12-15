

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint8_t hq_codeword[46] = {0};

                    uint8_t hq_message[16] = {0};


    int main(){
    	uint8_t ct_result = hqc_reed_solomon_encode_not_constant_time(hq_codeword, hq_message);
    	exit(ct_result);
    }

