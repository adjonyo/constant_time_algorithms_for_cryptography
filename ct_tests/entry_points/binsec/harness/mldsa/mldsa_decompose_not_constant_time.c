

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/mldsa/mldsa.h"
#include "ctw_mldsa.h"




                    int32_t low[2] = {0};

                    int32_t va = 1;


    int main(){
    	int32_t ct_result = ctw_mldsa_decompose_not_constant_time(low, va);
    	exit(ct_result);
    }

