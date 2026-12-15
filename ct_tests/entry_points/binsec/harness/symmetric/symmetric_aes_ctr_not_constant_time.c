

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_output[40] = {0};

                    uint8_t sy_input[40] = {0};

                    uint8_t sy_key[32] = {0};

                    uint8_t sy_counter_block[16] = {0};


    int main(){
    	uint8_t ct_result = ctw_symmetric_aes_ctr_not_constant_time(sy_output, sy_input, sy_key, sy_counter_block);
    	exit(ct_result);
    }

