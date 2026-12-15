

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"

    #define N 512
#define SK_LEN 1281
#define SIG_LEN 666
#define PK_LEN 897
#define SEED_LEN 32



                    uint8_t pk[PK_LEN] = {0};

                    uint8_t sk[SK_LEN] = {0};

                    uint8_t seed[SEED_LEN] = {0};

                    uint64_t seedlen =  SEED_LEN;


    int main(){
    	uint8_t ct_result = fndsa_keygen_not_constant_time(pk, sk, seed, seedlen);
    	exit(ct_result);
    }

