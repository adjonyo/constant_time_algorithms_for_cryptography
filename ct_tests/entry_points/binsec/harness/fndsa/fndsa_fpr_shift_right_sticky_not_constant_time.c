

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"




                    uint64_t x = 1;

                    uint32_t n = 1;


    int main(){
    	uint64_t ct_result = ctw_fndsa_fpr_shift_right_sticky_not_constant_time(x, n);
    	exit(ct_result);
    }

