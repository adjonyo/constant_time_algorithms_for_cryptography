

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_z[16] = {0};

                    uint8_t sy_x[16] = {0};

                    uint8_t sy_y[16] = {0};


    int main(){
    	uint8_t ct_result = symmetric_gf128_multiply_not_constant_time(sy_z, sy_x, sy_y);
    	exit(ct_result);
    }

