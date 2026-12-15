

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_block[64] = {0};

                    uint8_t sy_key[32] = {0};

                    uint32_t sy_block_counter =  1;

                    uint8_t sy_nonce[12] = {0};


    int main(){
    	uint8_t ct_result = symmetric_chacha20_block(sy_block, sy_key, sy_block_counter, sy_nonce);
    	exit(ct_result);
    }

