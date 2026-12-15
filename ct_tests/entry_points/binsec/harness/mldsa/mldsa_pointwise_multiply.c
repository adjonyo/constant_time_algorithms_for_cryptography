

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/mldsa/mldsa.h"
#include "ctw_mldsa.h"




                    int32_t pc[256] = {0};

                    int32_t pa[256] = {0};

                    int32_t pb[256] = {0};


    int main(){
    	uint8_t ct_result = ctw_mldsa_pointwise_multiply(pc, pa, pb);
    	exit(ct_result);
    }

