

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint64_t hq_result[2] = {0};

                    uint64_t hq_a = 1;

                    uint64_t hq_b = 1;


    int main(){
    	uint8_t ct_result = hqc_carryless_multiply_word_not_constant_time(hq_result, hq_a, hq_b);
    	exit(ct_result);
    }

