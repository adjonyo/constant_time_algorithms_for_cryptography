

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



                    int16_t s2[N] = {0};

                    uint16_t hc[N] = {0};

                    uint64_t v0[N] = {0};

                    uint64_t v1[N] = {0};


    int main(){
    	uint8_t ct_result = fndsa_round_and_check_norm_not_constant_time(s2, hc, v0, v1);
    	exit(ct_result);
    }

