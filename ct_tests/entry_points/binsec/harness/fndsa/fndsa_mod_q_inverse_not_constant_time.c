

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"




                    uint16_t a = 1;


    int main(){
    	uint16_t ct_result = ctw_fndsa_mod_q_inverse_not_constant_time(a);
    	exit(ct_result);
    }

