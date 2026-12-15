

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"




                    uint64_t x = 1;

                    uint64_t y = 1;


    int main(){
    	uint8_t ct_result = fndsa_fpr_is_less_than_not_constant_time(x, y);
    	exit(ct_result);
    }

