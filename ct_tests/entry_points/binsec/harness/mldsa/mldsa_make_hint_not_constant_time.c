

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/mldsa/mldsa.h"
#include "ctw_mldsa.h"




                    int32_t va = 1;

                    int32_t vb = 1;


    int main(){
    	uint32_t ct_result = ctw_mldsa_make_hint_not_constant_time(va, vb);
    	exit(ct_result);
    }

