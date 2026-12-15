

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_tag[16] = {0};

                    uint8_t sy_message[64] = {0};

                    size_t sy_message_len =  64;

                    uint8_t sy_key[32] = {0};


    int main(){
    	uint8_t ct_result = symmetric_poly1305(sy_tag, sy_message, sy_message_len, sy_key);
    	exit(ct_result);
    }

