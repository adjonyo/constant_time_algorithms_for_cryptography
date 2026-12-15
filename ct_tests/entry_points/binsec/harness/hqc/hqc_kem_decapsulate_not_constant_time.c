

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint8_t hq_shared_secret[32] = {0};

                    uint8_t hq_rejected[32] = {0};

                    uint8_t hq_seed[32] = {0};


    int main(){
    	uint8_t ct_result = ctw_hqc_kem_decapsulate_not_constant_time(hq_shared_secret, hq_rejected, hq_seed);
    	exit(ct_result);
    }

