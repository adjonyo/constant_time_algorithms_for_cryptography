

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_x = 1;


    int main(){
    	uint8_t ct_result = symmetric_aes_sbox_not_constant_time(sy_x);
    	exit(ct_result);
    }

