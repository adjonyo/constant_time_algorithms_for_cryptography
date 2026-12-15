

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint8_t hq_public_key[2241] = {0};

                    uint8_t hq_secret_key[32] = {0};

                    uint8_t hq_seed[32] = {0};


    int main(){
    	uint8_t ct_result = hqc_pke_keygen_not_constant_time(hq_public_key, hq_secret_key, hq_seed);
    	exit(ct_result);
    }

