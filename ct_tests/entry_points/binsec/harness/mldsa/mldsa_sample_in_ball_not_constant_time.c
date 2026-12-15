

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/mldsa/mldsa.h"
#include "ctw_mldsa.h"




                    int32_t pc[256] = {0};

                    uint8_t chash[48] = {0};


    int main(){
    	uint8_t ct_result = ctw_mldsa_sample_in_ball_not_constant_time(pc, chash);
    	exit(ct_result);
    }

