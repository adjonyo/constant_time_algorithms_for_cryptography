

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_digest[32] = {0};

                    uint8_t sy_message[64] = {0};

                    size_t sy_message_len =  64;


    int main(){
    	uint8_t ct_result = symmetric_sha256(sy_digest, sy_message, sy_message_len);
    	exit(ct_result);
    }

