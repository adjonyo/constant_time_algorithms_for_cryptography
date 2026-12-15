

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_output[40] = {0};

                    uint8_t sy_key[32] = {0};

                    uint8_t sy_nonce[12] = {0};

                    uint8_t sy_associated_data[20] = {0};

                    uint8_t sy_input[40] = {0};


    int main(){
    	uint8_t ct_result = ctw_symmetric_chacha20_poly1305_round_trip_not_constant_time(sy_output, sy_key, sy_nonce, sy_associated_data, sy_input);
    	exit(ct_result);
    }

