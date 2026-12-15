

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "ctw_slhdsa.h"

    #define N 16
#define WOTS 560
#define XMSS 608
#define HT 13376
#define FORS 3696
#define SIG 17088



                    uint8_t pk[32] = {0};

                    uint8_t sk[64] = {0};

                    uint8_t sk_seed[N] = {0};

                    uint8_t sk_prf[N] = {0};


    int main(){
    	uint8_t ct_result = ctw_slhdsa_keygen_internal(pk, sk, sk_seed, sk_prf);
    	exit(ct_result);
    }

