

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_ciphertext[16] = {0};

                    uint8_t sy_plaintext[16] = {0};

                    uint8_t sy_key[32] = {0};


    int main(){
    	uint8_t ct_result = ctw_symmetric_aes_encrypt_block_not_constant_time(sy_ciphertext, sy_plaintext, sy_key);
    	exit(ct_result);
    }

