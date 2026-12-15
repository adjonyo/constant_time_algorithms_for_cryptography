

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_output[100] = {0};

                    uint8_t sy_input[100] = {0};

                    size_t sy_input_len =  100;

                    uint8_t sy_key[32] = {0};

                    uint32_t sy_block_counter =  1;

                    uint8_t sy_nonce[12] = {0};


    int main(){
    	uint8_t ct_result = symmetric_chacha20(sy_output, sy_input, sy_input_len, sy_key, sy_block_counter, sy_nonce);
    	exit(ct_result);
    }

