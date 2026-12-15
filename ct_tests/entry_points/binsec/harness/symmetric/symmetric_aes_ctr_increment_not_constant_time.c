

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_counter[16] = {0};

                    uint8_t sy_counter_len =  16;


    int main(){
    	uint8_t ct_result = symmetric_aes_ctr_increment_not_constant_time(sy_counter, sy_counter_len);
    	exit(ct_result);
    }

