

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint64_t hq_u[277] = {0};

                    uint64_t hq_v[277] = {0};

                    uint8_t hq_message[16] = {0};

                    uint8_t hq_theta[32] = {0};


    int main(){
    	uint8_t ct_result = ctw_hqc_pke_encrypt_not_constant_time(hq_u, hq_v, hq_message, hq_theta);
    	exit(ct_result);
    }

