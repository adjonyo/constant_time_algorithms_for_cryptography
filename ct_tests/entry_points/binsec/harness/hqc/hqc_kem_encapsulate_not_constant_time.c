

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/hqc/hqc.h"
#include "ctw_hqc.h"




                    uint8_t hq_shared_secret[32] = {0};

                    uint8_t hq_ciphertext[4433] = {0};

                    uint8_t hq_message[16] = {0};

                    uint8_t hq_salt[16] = {0};


    int main(){
    	uint8_t ct_result = ctw_hqc_kem_encapsulate_not_constant_time(hq_shared_secret, hq_ciphertext, hq_message, hq_salt);
    	exit(ct_result);
    }

