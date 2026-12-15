

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/mldsa/mldsa.h"
#include "ctw_mldsa.h"




                    int32_t pa[256] = {0};

                    int32_t bound =  524092;


    int main(){
    	uint32_t ct_result = ctw_mldsa_check_norm_not_constant_time(pa, bound);
    	exit(ct_result);
    }

