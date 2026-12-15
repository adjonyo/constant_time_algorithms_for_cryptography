

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_y[16] = {0};

                    uint8_t sy_h[16] = {0};

                    uint8_t sy_input[40] = {0};

                    size_t sy_input_len =  40;


    int main(){
    	uint8_t ct_result = symmetric_ghash_update_not_constant_time(sy_y, sy_h, sy_input, sy_input_len);
    	exit(ct_result);
    }

