

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint64_t hq_codeword[277] = {0};

                    uint8_t hq_message[46] = {0};


    int main(){
    	uint8_t ct_result = ctw_hqc_reed_muller_encode_not_constant_time(hq_codeword, hq_message);
    	exit(ct_result);
    }

