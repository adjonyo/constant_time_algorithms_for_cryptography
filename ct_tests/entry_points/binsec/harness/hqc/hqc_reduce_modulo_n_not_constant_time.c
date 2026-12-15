

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint32_t hq_x = 1;


    int main(){
    	uint32_t ct_result = hqc_reduce_modulo_n_not_constant_time(hq_x);
    	exit(ct_result);
    }

