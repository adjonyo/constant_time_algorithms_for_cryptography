

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"




                    uint64_t x = 1;


    int main(){
    	int64_t ct_result = fndsa_fpr_floor_not_constant_time(x);
    	exit(ct_result);
    }

