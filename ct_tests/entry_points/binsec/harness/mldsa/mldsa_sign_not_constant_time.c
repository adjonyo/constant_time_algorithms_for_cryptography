

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/mldsa/mldsa.h"
#include "ctw_mldsa.h"

    #define SIG_LEN 3309
#define MASK_LEN 4000
#define MSG_LEN 32
#define CTX_LEN 8



                    uint8_t sig[SIG_LEN] = {0};

                    uint8_t sk_mask[MASK_LEN] = {0};

                    uint8_t msg[MSG_LEN] = {0};

                    uint8_t ctx[CTX_LEN] = {0};

                    uint8_t rnd[32] = {0};


    int main(){
    	uint8_t ct_result = ctw_mldsa_sign_not_constant_time(sig, sk_mask, msg, ctx, rnd);
    	exit(ct_result);
    }

