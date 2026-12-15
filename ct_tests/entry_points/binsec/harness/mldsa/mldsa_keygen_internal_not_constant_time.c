

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/mldsa/mldsa.h"
#include "ctw_mldsa.h"

    #define PK_LEN 1952
#define SK_LEN 4032



                    uint8_t pk[PK_LEN] = {0};

                    uint8_t sk[SK_LEN] = {0};

                    uint8_t seed[32] = {0};


    int main(){
    	uint8_t ct_result = ctw_mldsa_keygen_internal_not_constant_time(pk, sk, seed);
    	exit(ct_result);
    }

