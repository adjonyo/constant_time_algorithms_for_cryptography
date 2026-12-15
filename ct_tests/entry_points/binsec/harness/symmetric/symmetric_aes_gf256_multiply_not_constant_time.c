

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_a = 1;

                    uint8_t sy_b = 1;


    int main(){
    	uint8_t ct_result = symmetric_aes_gf256_multiply_not_constant_time(sy_a, sy_b);
    	exit(ct_result);
    }

