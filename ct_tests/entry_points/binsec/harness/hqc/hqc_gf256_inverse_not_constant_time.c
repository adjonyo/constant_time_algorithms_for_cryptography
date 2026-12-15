

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint8_t hq_a = 1;


    int main(){
    	uint8_t ct_result = hqc_gf256_inverse_not_constant_time(hq_a);
    	exit(ct_result);
    }

