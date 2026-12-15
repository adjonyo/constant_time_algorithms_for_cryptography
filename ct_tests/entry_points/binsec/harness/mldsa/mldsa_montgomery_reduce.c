

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/mldsa/mldsa.h"
#include "ctw_mldsa.h"




                    int64_t va = 1;


    int main(){
    	int32_t ct_result = mldsa_montgomery_reduce(va);
    	exit(ct_result);
    }

