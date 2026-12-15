

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/mldsa/mldsa.h"
#include "ctw_mldsa.h"




                    uint32_t vb = 1;


    int main(){
    	uint32_t ct_result = mldsa_mod_5_not_constant_time(vb);
    	exit(ct_result);
    }

